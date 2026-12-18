# Station météo locale intelligente et prévision à court terme

Prototype de chaîne IoT : ESP32 + capteurs → MQTT → stockage → interface web →
prévision à court terme (1–3 h) et alerte pluie.

**Module :** IoT — EFM · **École IA & ML 2026-2027** · **Durée :** 3 semaines

> **État : architecture cible documentée, réalisation progressive.**
> Le socle I0 est fait (T-001 bootstrap, T-002 configuration + base SQLite,
> T-003 broker authentifié + ACL, vérifié sur broker réel). La chaîne simulée
> I1 reste à faire ; les fonctionnalités décrites ci-dessous restent
> **conçues et spécifiées**, pas opérationnelles. Le bilan d'état tenu dans
> `docs/04-architecture-roadmap.md` §4.6 dit ce qui est réellement implémenté,
> testé et validé.

## Livrables d'architecture (terminés)

| # | Livrable | État | Fichier |
|---|---|---|---|
| 1 | System Vision | ✅ | `docs/01-system-vision.md` |
| 2 | System Scope & Capabilities | ✅ | `docs/02-system-scope-capabilities.md` |
| 3 | System Architecture | ✅ | `docs/03-system-architecture.md` |
| 4 | Architecture Roadmap | ✅ | `docs/04-architecture-roadmap.md` |
| 5 | ADRs niveau système (15) | ✅ | `docs/05-adrs/` |
| 6 | Module Specifications (9) | ✅ | `docs/06-module-specs/` |
| 7 | Implementation Tasks (34) | ✅ | `docs/07-implementation-tasks.md` |

Implémentation : socle I0 terminé (T-001 à T-003), prochaine tâche `T-004` (générateur de séries simulées).

## Le problème

Les prévisions publiques sont régionales ; le microclimat d'un site (exposition,
bâti, végétation) s'en écarte. Une station locale à faible coût apporte une
observation continue et permet de tester si des modèles simples, entraînés
dessus, apportent une information utile à 1–3 h — et de mesurer l'écart avec la
prévision officielle.

## Architecture

```
ESP32 (Wokwi ou réel) ──MQTT──► Mosquitto ► Ingestion ► SQLite
                                                          │
                                    Open-Meteo (HTTP) ──► FastAPI ◄── SQLite
                                                          │
                                              Frontend web HTML/CSS/JS
                                              (navigateur, HTTP/JSON)
```

Le frontend est servi par FastAPI sur `/` (même origine, pas de CORS) et ne
parle qu'à l'API : aucun accès direct à SQLite, aucun identifiant MQTT.

### Matériel actuellement disponible

Firmware sur ESP32 ; services locaux sur Raspberry Pi 5. L'inventaire confirmé
comprend breadboard, DHT11, LDR, module de pluie MH-RD (AO/DO) et capteur de gaz
à identifier. Aucun capteur de pression n'est recensé. La pression locale, les
lux calibrés et la mesure interprétée de gaz restent indisponibles. Le MH-RD
indique de l'eau sur sa plaque et ne mesure pas des mm. Les broches et niveaux
électriques décrits dans [MOD-1](docs/06-module-specs/M1-firmware-acquisition.md)
sont des propositions non validées ; aucun câblage n'est déclaré prêt. Voir
l'[audit matériel](docs/08-hardware-audit.md) pour l'écart complet et les
incertitudes restantes.

La cible conserve Open-Meteo, ML, alertes, frontend et exploitation. Ces
incréments ne transforment jamais une prévision externe ou une donnée simulée
en mesure physique : toute donnée porte sa provenance `real` ou `sim`.

Détail, contrats et modes de défaillance : `docs/03-system-architecture.md`.

## Stack (choix et justifications)

| Couche | Choix | ADR |
|---|---|---|
| Firmware | ESP32, Arduino/PlatformIO, Wokwi + matériel réel | ADR-0007 |
| Transport | MQTT QoS 1 (Mosquitto) + endpoint HTTP local de secours | ADR-0001 |
| Stockage | SQLite (WAL), schéma portable Postgres | ADR-0002 |
| Services | Python : worker d'ingestion + API FastAPI | ADR-0003 |
| Interface | HTML + CSS + JavaScript natifs (modules ES, sans build, sans framework) | ADR-0013 |
| Échange UI/API | HTTP/JSON, uniquement via l'API ; aucun accès base côté navigateur | ADR-0013 |
| Prévisions externes | Open-Meteo (gratuit, sans clé) | ADR-0005 |
| ML | persistance → Ridge → HistGradientBoosting si justifié | ADR-0006 |
| Alertes | machine à états + hystérésis + Telegram | ADR-0010 |
| Identité des mesures | `(station_id, boot_id, seq)` | ADR-0014 |

## Démarrage (socle I0)

```bash
make setup                      # uv sync + .env
make passwd                     # comptes MQTT station + platform (une fois, saisie masquée)
make up                         # broker Mosquitto
make db                         # schéma SQLite
# I1 à venir : make sim, make api
```

Mode « interface seule » (pendant le développement du frontend) :

```bash
make frontend-dev               # http://localhost:8080 — exige CORS_ORIGINS
```

## Structure

```
contracts/        schéma JSON du message de télémétrie (source de vérité)
frontend/         interface web native (index.html, src/js, src/css, test)
firmware/         croquis ESP32 (src/) + projet Wokwi (wokwi/)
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
`platform` en lecture seule hors commandes) et n'est pas exposé sur Internet.
L'API est en lecture (seul l'acquittement d'alerte écrit) et CORS est une liste
blanche, vide par défaut.
