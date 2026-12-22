# Station météo locale intelligente et prévision à court terme

Prototype de chaîne IoT : ESP32 + capteurs → MQTT → stockage → interface web →
prévision à court terme (1–3 h) et alerte pluie.

**Module :** IoT — EFM · **École IA & ML 2026-2027** · **Durée :** 3 semaines

> **État : architecture cible documentée, réalisation progressive.**
> Le socle I0 est fait (T-001 bootstrap, T-002 configuration + base SQLite,
> T-003 broker authentifié + ACL, vérifié sur broker réel), les tests capteurs
> individuels T-036 sont acceptés (relevés bruts dans
> `docs/08-hardware-audit.md`) et l'architecture firmware modulaire T-013 est
> en place (`SIM_MODE`, contrat `telemetry-v1` validé sur hôte, défaillances
> capteurs diagnostiquées). La suite suit l'ordre matériel-first :
> consolidation matérielle (T-035), drivers réels et NTP (T-014), puis réseau
> local, broker local, ingestion,
> SQLite, API FastAPI, dashboard, puis analytique/prévision. Les
> fonctionnalités décrites ci-dessous restent **conçues et spécifiées**, pas
> opérationnelles. Le bilan d'état tenu dans
> `docs/04-architecture-roadmap.md` §4.6 dit ce qui est réellement implémenté,
> testé et validé.

## Livrables d'architecture (terminés)

| # | Livrable | État | Fichier |
|---|---|---|---|
| 1 | System Vision | ✅ | `docs/01-system-vision.md` |
| 2 | System Scope & Capabilities | ✅ | `docs/02-system-scope-capabilities.md` |
| 3 | System Architecture | ✅ | `docs/03-system-architecture.md` |
| 4 | Architecture Roadmap | ✅ | `docs/04-architecture-roadmap.md` |
| 5 | ADRs niveau système (17) | ✅ | `docs/05-adrs/` |
| 6 | Module Specifications (9) | ✅ | `docs/06-module-specs/` |
| 7 | Implementation Tasks (39) | ✅ | `docs/07-implementation-tasks.md` |

Implémentation : socle I0 terminé (T-001 à T-003), tests capteurs individuels
T-036 acceptés (relevés bruts dans `docs/08-hardware-audit.md`) et architecture
firmware modulaire T-013 en place (mode `SIM_MODE`, messages `telemetry-v1`
simulés validés, diagnostic des défaillances capteurs). Prochaines étapes :
`T-035` (mesures électriques, diviseur TP3, conflit LED), puis `T-014`
(drivers réels, NTP, relevés `real` de 30 min).

## Le problème

Les prévisions publiques sont régionales ; le microclimat d'un site (exposition,
bâti, végétation) s'en écarte. Une station locale à faible coût apporte une
observation continue et permet de tester si des modèles simples, entraînés
dessus, apportent une information utile à 1–3 h — et de mesurer l'écart avec la
prévision officielle.

## Architecture

```
ESP32 (capteurs) ──Wi-Fi──► Mosquitto local (poste portable Linux) ► Ingestion Python ► SQLite
                                                                                         │
                                              FastAPI ◄── SQLite                          │
                                                  │                                      │
                                      Frontend web HTML/CSS/JS natif                     │
                                                                                         │
Analytique, alertes, entraînement/inférence ML (côté Python, sur le poste local) ────────┘

Open-Meteo (HTTP) et Telegram : intégrations optionnelles dépendantes d'Internet
```

Le frontend est servi par FastAPI sur `/` (même origine, pas de CORS) et ne
parle qu'à l'API : aucun accès direct à SQLite, aucun identifiant MQTT.

Le **cœur fonctionne sans Internet** : acquisition ESP32 → Wi-Fi local →
broker MQTT du poste → ingestion → SQLite → FastAPI → dashboard. Deux scénarios
réseau locaux sont supportés : (1) ESP32 et poste portable sur le même routeur
Wi-Fi ; (2) poste portable en hotspot Wi-Fi avec l'ESP32 connecté dessus. Le
broker reste local, authentifié et jamais exposé publiquement (ADR-0016).

### Matériel actuellement disponible

Firmware sur ESP32 ; services locaux sur un **poste portable Linux (Omarchy /
Arch)**. Le Raspberry Pi 5 n'est plus la cible active : il reste une cible
future optionnelle différée (ADR-0016). L'inventaire actuel comprend
breadboard et fils, DHT11, LDR, module capteur de pluie (DO sur GPIO27) et
module de gaz **MQ-135** identifié dans la documentation TP3 (référence
physique, alimentation et sortie AO à vérifier). Aucun capteur de pression
n'est recensé. La pression locale, les lux calibrés, les concentrations de gaz
et la pluie en mm restent indisponibles ; le MQ-135 ne peut exposer qu'un code
ADC brut (`gas_adc_raw`) après vérification électrique, et le module de pluie
ne mesure pas des mm.

Affectation de travail des GPIO (à vérifier électriquement avant raccordement,
voir [MOD-1](docs/06-module-specs/M1-firmware-acquisition.md) et
l'[audit matériel](docs/08-hardware-audit.md)) : DHT11 DATA→GPIO4, MQ-135
AO→GPIO34 **via le diviseur de tension TP3**, module de pluie DO→GPIO27, LDR
point milieu→GPIO32 (pont diviseur à résistance fixe). La LED témoin présente
un conflit documenté : GPIO26 dans la table de câblage TP3 et `LED_PIN 2`
(GPIO2) dans l'exemple de firmware — à trancher physiquement, sans choix
silencieux. Les entrées ESP32 sont 3,3 V uniquement et non tolérantes au 5 V ;
aucun câblage n'est déclaré validé à ce stade.

La cible conserve Open-Meteo, ML, alertes, frontend et exploitation. Ces
incréments ne transforment jamais une prévision externe ou une donnée simulée
en mesure physique : toute donnée porte sa provenance `real` ou `sim`.

Détail, contrats et modes de défaillance : `docs/03-system-architecture.md`.

## Stack (choix et justifications)

| Couche | Choix | ADR |
|---|---|---|
| Firmware | ESP32, Arduino/PlatformIO, Wokwi + matériel réel | ADR-0007 |
| Serveur local | Poste portable Linux (Omarchy / Arch) ; Pi 5 différé optionnel | ADR-0016 |
| Réseau local | Wi-Fi routeur partagé ou hotspot du poste ; cœur hors ligne | ADR-0016 |
| Capteurs et contrat | DHT11, LDR, pluie DO, MQ-135 AO via diviseur TP3 ; gaz brut optionnel | ADR-0015, ADR-0017 |
| Transport | MQTT QoS 1 (Mosquitto) + endpoint HTTP local de secours | ADR-0001 |
| Stockage | SQLite (WAL), schéma portable Postgres | ADR-0002 |
| Services | Python : worker d'ingestion + API FastAPI | ADR-0003 |
| Interface | HTML + CSS + JavaScript natifs (modules ES, sans build, sans framework) | ADR-0013 |
| Échange UI/API | HTTP/JSON, uniquement via l'API ; aucun accès base côté navigateur | ADR-0013 |
| Prévisions externes | Open-Meteo (gratuit, sans clé) — intégration optionnelle Internet | ADR-0005, ADR-0016 |
| ML | persistance → Ridge → HistGradientBoosting si justifié | ADR-0006 |
| Alertes | machine à états + hystérésis + Telegram optionnel | ADR-0010, ADR-0016 |
| Identité des mesures | `(station_id, boot_id, seq)` | ADR-0014 |

## Démarrage (socle I0)

```bash
make setup                      # crée .venv (uv sync --extra dev) + .env
make passwd                     # comptes MQTT station + platform (une fois, saisie masquée)
make up                         # broker Mosquitto local (poste portable Linux)
make db                         # schéma SQLite
# étapes suivantes : T-035 vérification matérielle, T-014 drivers réels/NTP,
# puis Wi-Fi local, ingestion, API, dashboard, analytique/prévision
```

Toutes les dépendances Python (FastAPI, paho-mqtt, pandas, scikit-learn, pytest,
ruff…) sont installées dans `.venv` par `uv sync` et verrouillées par
`uv.lock` ; aucune n'est installée globalement. PlatformIO est exécuté via
`uv tool run` (cache uv, installations ESP32 dans `~/.platformio`), sans
installation système supplémentaire.

Le test hôte C++ du firmware (`tests/test_firmware_contract.py`, exécuté par
`make test`) compile avec **`g++`**, fourni par le paquet Arch **`gcc`** :

```bash
omarchy pkg add gcc             # ou sudo pacman -S --needed gcc
g++ --version                   # vérifie le compilateur C++
```

## Téléverser le test capteurs sur l'ESP32

Le test matériel actuel est [`tests/test_capteurs.cpp`](tests/test_capteurs.cpp).
PlatformIO est lancé via `uv tool run` et son projet est configuré dans
[`firmware/test-capteurs/platformio.ini`](firmware/test-capteurs/platformio.ini) :
il pointe directement sur ce sketch, sans copie temporaire. Depuis la racine
du dépôt :

```bash
make sensors-build              # compile seulement
make sensors-upload             # compile + téléverse (port auto-détecté)
make sensors-monitor            # moniteur 115200 + un nouveau log data/logs/esp32-<horodatage>.log
make sensors-run                # téléverse puis ouvre le moniteur
```

Si plusieurs ports sont branchés ou si la détection échoue, préciser le port
(`/dev/ttyUSB0` ou `/dev/ttyACM0`, ou un nom stable de `ls /dev/serial/by-id/`) :

```bash
make sensors-run PORT=/dev/ttyUSB0
```

Si l'accès au port est refusé, accorder temporairement les droits à l'utilisateur
(remplacer le port si nécessaire), puis relancer la commande :

```bash
sudo setfacl -m u:"$USER":rw /dev/ttyUSB0
```

`Ctrl+C` arrête le moniteur. Chaque exécution crée un nouveau fichier
`data/logs/esp32-<AAAA-MM-JJ-HHMMSS>.log` (dossier ignoré par Git ; le chemin
est affiché au démarrage). Le premier lancement télécharge
PlatformIO, la plateforme ESP32 et la bibliothèque DHT dans `~/.platformio` et
le cache uv. Vérifier le câblage et les limites électriques 3,3 V avant de
connecter les capteurs ; ce test affiche les valeurs ADC brutes, pas des
mesures calibrées de gaz ou de luminosité.

## Firmware intégré (T-013)

Le firmware modulaire est dans [`firmware/src/`](firmware/src) et son projet
PlatformIO dans [`firmware/platformio.ini`](firmware/platformio.ini). Deux
environnements de compilation sont définis :

- `esp32dev` : mode réel (`SIM_MODE=0`, station `st-meteo-01`) ;
- `wokwi` : simulation (`SIM_MODE=1`, station `sim-01`, cycle 5 s), qui force
  `src=sim` et produit des messages valides contre `telemetry-v1`.

```bash
make firmware-build             # compile le mode réel
make firmware-build-sim         # compile le mode simulation
uv run pytest tests/test_firmware_contract.py -v
```

À ce stade (T-013), la publication `mqtt_publisher` écrit le topic et le JSON
sur la sortie série ; le transport Wi-Fi/MQTT, le tampon NVS, la reconnexion et
le LWT seront branchés en T-015/T-038. NTP et la validation électrique des
drivers réels (T-035) restent à faire avant T-014.

Les défaillances capteurs sont traitées comme des états normaux : une valeur
`NaN`/hors plage est rejetée et omise (jamais remplacée par 0), le compteur
`read_errors` et `sensor_health` sont renseignés, les autres capteurs continuent
et `sensor_status` passe à `partial` ou `error`. Un redémarrage tire un nouveau
`boot_id`, remet `seq` à 0 et journalise `# reset_reason=...`. Détail dans
[MOD-1](docs/06-module-specs/M1-firmware-acquisition.md) et
[§3.9](docs/03-system-architecture.md).

Mode « interface seule » (pendant le développement du frontend) :

```bash
make frontend-dev               # http://localhost:8080 — exige CORS_ORIGINS
```

## Structure

```
contracts/        schéma JSON du message de télémétrie (source de vérité)
frontend/         interface web native (index.html, src/js, src/css, test)
firmware/         firmware intégré modulaire (src/, platformio.ini), projet PlatformIO du test capteurs, Wokwi (wokwi/)
services/         common (config, DB, unités) · ingest (MQTT→DB) · api (REST + statique)
ml/               features, entraînement, artefacts versionnés
sim/              générateur et rejeu de données simulées
deploy/           configuration du broker
tests/            tests Python unitaires et d'intégration
docs/             les 7 livrables d'architecture
```

## Règle de provenance (non négociable)

Toute donnée porte `src = real | sim`. Une mesure Wokwi ou générée est
**toujours** `sim`. L'interface affiche la provenance, et les métriques ML sont
calculées et présentées par provenance. Un modèle entraîné sur des données
simulées n'est jamais servi pour des mesures réelles.

## Sécurité

Aucun secret dans le dépôt : `.env`, `deploy/mosquitto/passwd` et
`firmware/include/secrets.h` sont ignorés par Git. Le broker est authentifié
avec ACL (un compte `station` limité aux topics de sa station, un compte
`platform` en lecture seule hors commandes), écoute uniquement sur le réseau
local (routeur ou hotspot du poste) et n'est jamais exposé sur Internet.
L'API est en lecture (seul l'acquittement d'alerte écrit) et CORS est une liste
blanche, vide par défaut. Le cœur fonctionne hors ligne ; Open-Meteo et
Telegram restent optionnels et dépendants d'Internet.
