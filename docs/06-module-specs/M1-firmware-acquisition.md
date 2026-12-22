# MOD-1 — Firmware acquisition & publication

**Capacités :** CAP-01, CAP-02, CAP-10 · **Incrément :** I2 (phase P2 de
l'ordre révisé) · **ADR :** 0001, 0007, 0008, 0009, 0011, 0012, 0015, 0016,
0017

## But et responsabilités

Le firmware tourne exclusivement sur l'ESP32. Il lit les capteurs réellement
identifiés, valide et horodate les mesures, donne une identité stable à chaque
message, publie MQTT QoS 1 et tamponne les messages pendant une coupure réseau.
Le **poste portable Linux (Omarchy / Arch)** héberge Mosquitto, l'ingestion,
SQLite, l'API FastAPI et le frontend HTML/CSS/JavaScript natif, ainsi que les
futurs services Open-Meteo, ML et alertes (ADR-0016). Le Raspberry Pi 5 est une
cible future optionnelle différée ; il n'est pas requis par l'implémentation
actuelle. Le poste local ne remplace pas l'ESP32 comme contrôleur de capteurs.

Le réseau local peut être un routeur Wi-Fi partagé (ESP32 + poste sur le même
routeur) ou un hotspot créé par le poste avec l'ESP32 connecté dessus. Le cœur
de la chaîne fonctionne sans Internet ; seules les intégrations Open-Meteo et
Telegram en dépendent.

## Inventaire et disponibilité des grandeurs

Matériel actuel : ESP32 (variante/carte exacte à confirmer), poste portable
Linux comme serveur local, breadboard et fils, DHT11, module de gaz **MQ-135**
(identifié dans la documentation TP3 ; référence physique, alimentation et
sortie AO à vérifier), module de pluie avec plaque et comparateur DO (famille
MH-RD ; AO éventuel à confirmer), LDR. Aucun BMP280 ou autre capteur de
pression n'est identifié.

| Grandeur/signal | Matériel actuel | Contrat et sémantique |
|---|---|---|
| Température | DHT11 sur GPIO4 | `temperature_c`; résolution 1 °C, précision publiée typique ±2 °C, plage nominale 0–50 °C ; mesure d'ambiance non abritée = biais possible |
| Humidité relative | DHT11 sur GPIO4 | `humidity_pct`; résolution 1 %RH, précision publiée typique ±4 %RH à 25 °C (jusqu'à ±5 %RH selon la fiche consultée) ; plage nominale 20–90 %RH, dépendante de la température |
| Pression atmosphérique | Aucun capteur identifié | `pressure_hpa: null` ou absent ; ne pas dériver une observation depuis Open-Meteo. `pressure_msl_hpa` ne sera pas calculée sans mesure absolue et altitude fiable |
| Lumière | LDR + résistance fixe en pont diviseur sur GPIO32 | `light_adc_raw` (code ADC sans unité) et éventuellement `light_relative` après procédure de calibration locale ; `lux: null`/absent jusqu'à calibration photométrique |
| Eau sur plaque | Module de pluie, DO sur GPIO27 ; AO éventuel si vérifié | `rain_detected` est la présence d'eau selon seuil réglable après vérification de polarité ; `rain_plate_adc` est le code brut AO s'il est câblé et validé ; ni l'un ni l'autre n'est une quantité de pluie. `rain_mm` absent/null |
| Gaz | Module MQ-135, AO sur GPIO34 via diviseur TP3 | seul `gas_adc_raw` (code ADC brut 0–4095, sans unité) est défini ; aucune concentration, ppm ou interprétation. Publication possible seulement après vérification identité/alimentation/tension AO/diviseur. `sensor_health.gas` reste `pending_identification`/`disabled` avant vérification |

Les performances DHT11 ci-dessus décrivent les composants selon fiches
techniques consultées, pas un exemplaire mesuré. La résolution numérique ne
signifie pas une précision équivalente. Respecter un intervalle de lecture d'au
moins 1 s ; conserver 60 s comme intervalle nominal du système. Sources :
[fiche DHT11](https://moodle.upm.es/en-abierto/pluginfile.php/47163/mod_page/content/10/DHT11.PDF),
[fiche ESP32 Espressif](https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf).

## Architecture logicielle du firmware

Le code doit être organisé avant d'écrire les drivers :

```text
firmware/src/
  model.h                   types partagés (mesures optionnelles, qualité, diagnostic)
  config/pins.h             affectation de travail (GPIO4/27/32/34 ; LED à trancher) et options ENABLE_*
  config/settings.h         intervalle, station_id, SIM_MODE
  drivers/dht11.*           température/humidité, contrôle cadence et checksum
  drivers/rain.*            DO binaire (polarité documentée après vérification) + AO brut éventuel
  drivers/ldr.*             ADC brut sur GPIO32, normalisation relative calibrée
  drivers/mq135.*           ADC brut sur GPIO34 via diviseur TP3, aucun calcul de concentration
  acquisition.*             collecte indépendante par capteur
  validation.*              plausibilité, valeurs nulles, compteurs d'erreur
  aggregation.*             construction d'un instantané, pas de fausse moyenne
  clock.*                   NTP, UTC, statut synced/unsynced/holdover
  identity.*                station_id + boot_id + seq
  mqtt_publisher.*          publication, reconnexion, tampon NVS et LWT
  diagnostics.*             état par capteur, RSSI, événements et qualité
  main.cpp                  orchestration uniquement
```

Chaque driver renvoie une valeur optionnelle et un statut. L'acquisition ne
bloque pas la publication si un capteur échoue. `boot_id` aléatoire distinct
par démarrage et `seq` croissant identifient `(station_id, boot_id, seq)`.
Les messages en tampon sont conservés entièrement sérialisés, avec leur
identité, `ts_utc`, `src` et diagnostic d'origine. `src=real` s'applique aux
lectures physiques (même partielles) ; tout générateur/Wokwi porte `src=sim`.

## Défaillances capteurs, valeurs aberrantes et redémarrages

En IoT/edge, un capteur débranché, un contact intermittent, une lecture `NaN`,
une valeur hors plage ou un redémarrage sont des états attendus à diagnostiquer,
pas des exceptions à masquer. Le firmware les traite comme suit :

- **Isolation par capteur.** Chaque driver est lu et validé indépendamment ; un
  échec n'empêche ni la lecture des autres capteurs ni la publication du cycle.
  Aucune boucle de retry bloquante : le cycle suivant retente naturellement.
- **Rejet strict, jamais de valeur inventée.** `NaN`, infini, température hors
  `[-40, 60] °C`, humidité hors `[0, 100] %` ou code ADC hors `[0, 4095]` sont
  rejetés. Le champ correspondant est **omis** du message ; il n'est jamais
  remplacé par `0`, par une valeur clampée ou par la dernière mesure connue.
  Chaque échec incrémente `quality.read_errors` et passe le capteur à `error`.
- **Dégradation explicite.** Si au moins un canal actif reste valide,
  `quality.sensor_status=partial` ; si tous les capteurs actifs échouent, il
  vaut `error`. Un capteur désactivé vaut `disabled` ; le gaz non vérifié reste
  `pending_identification` ou `disabled` et `gas_adc_raw` reste absent.
- **Bruit et rebonds.** Les ADC sont moyennés sur 8 lectures et le DO pluie est
  confirmé par majorité sur 5 lectures espacées, sans transformer ces valeurs
  en mesures calibrées. Un code ADC collé à `0` ou `4095` reste un code brut
  valide : sans référence ou calibration, le firmware ne peut pas le déclarer
  fautif (une saturation ou un capteur muet pourra être signalé par
  l'analytique). Une panne électrique (court-circuit, 5 V sur GPIO) relève de la
  vérification matérielle, pas du firmware.
- **Intermittence DHT11.** Une lecture ratée omet température et humidité pour
  ce cycle et sera retentée au cycle suivant ; la cadence minimale du driver est
  de 2 s et le cycle nominal de 60 s. Le test T-036 a montré ce cas sur le
  matériel réel : il produit un message partiel, pas un arrêt.
- **Redémarrage ou crash.** Chaque boot tire un nouveau `boot_id` et remet
  `seq` à 0 ; l'identité serveur `(station_id, boot_id, seq)` distingue les
  deux démarrages. Le motif de reset (`poweron`, `brownout`, `task_wdt`,
  `panic`, etc.) est journalisé au boot sur la sortie série
  (`# reset_reason=...`). Le tampon NVS et la reprise réseau sont traités en
  T-015.
- **Simulation.** `SIM_MODE=1` garde le même pipeline de sérialisation et force
  `src=sim` ; les messages simulés sont validés contre `telemetry-v1` par un
  test hôte qui compile les modules purs du firmware.

## Interfaces et configuration

| Sens | Élément | Détail |
|---|---|---|
| Entrée | Capteurs | DHT11 (GPIO4), LDR (GPIO32), module de pluie (DO GPIO27), MQ-135 (AO GPIO34 via diviseur TP3) après contrôle électrique ; LED à trancher |
| Entrée | Configuration compilée | Wi-Fi/MQTT via fichiers locaux ignorés par Git, `STATION_ID`, `SAMPLE_INTERVAL_S`, `SIM_MODE`, activation par capteur |
| Sortie | `meteo/{station_id}/measurements` | QoS 1, schéma `telemetry-v1`, identité `(station_id, boot_id, seq)` |
| Sortie | `meteo/{station_id}/status` | statut retenu, en ligne/hors ligne, `boot_id`, compteurs de perte |
| Entrée | `meteo/{station_id}/cmd` | paramètres limités et validés ; pas de commande d'actionneur |
| Sortie | Série | logs structurés sans secrets |

La cible locale est le poste portable Linux. Le poste et l'ESP32 communiquent
uniquement par Wi-Fi/MQTT ; aucun GPIO du poste n'est utilisé par cette
architecture et aucune masse électrique poste↔ESP32 n'est requise. Le poste
peut être connecté au même routeur Wi-Fi que l'ESP32 ou servir de hotspot.

## Broches retenues — vérification électrique obligatoire avant raccordement

Hypothèse de travail : carte ESP32 classique fondée sur ESP32-WROOM-32. La
référence de carte n'étant pas confirmée, les noms GPIO et fonctions doivent
être comparés à sa sérigraphie et sa fiche avant câblage. L'affectation
ci-dessous est celle de la documentation TP3 ; elle reste une affectation de
travail tant que les mesures électriques ne sont pas consignées.

| Signal | Broche | Justification | Statut |
|---|---|---|---|
| DHT11 DATA | GPIO4 | entrée/sortie numérique disponible sur ESP32 classique ; séparée des ADC | affectation de travail, non vérifiée électriquement |
| LDR point milieu du pont | GPIO32 / ADC1 (ADC1_CH4 sur ESP32 classique) | entrée analogique ; ADC1 utilisable avec Wi-Fi ; pont diviseur à résistance fixe obligatoire | affectation de travail, non vérifiée électriquement |
| MQ-135 AO | GPIO34 / ADC1 (ADC1_CH6 sur ESP32 classique) via diviseur de tension TP3 | entrée analogique ; ADC1 utilisable avec Wi-Fi ; le diviseur TP3 est obligatoire pour ramener AO dans la limite 3,3 V | affectation de travail, diviseur et tension AO à vérifier |
| Module de pluie DO | GPIO27 | entrée numérique ; vérifier polarité eau/sèche et niveau logique | affectation de travail, non vérifiée électriquement |
| LED témoin | **conflit : GPIO26 (table TP3) ou GPIO2 (`LED_PIN 2` dans l'exemple firmware)** | les deux valeurs sont documentées ; ne pas choisir silencieusement | à trancher physiquement |

GPIO34 est entrée seule et sans pull-up/pull-down interne sur ESP32 classique.
ADC2 est à éviter pour les conversions pendant l'usage Wi-Fi ; les signaux
analogiques sont donc sur ADC1 (GPIO32, GPIO34). Les caractéristiques ADC et
l'affectation doivent être revérifiées si la carte est une autre famille
(ESP32-S2/S3/C3, etc.). Référence : [datasheet ESP32](https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf).

## Schéma électronique de principe

```mermaid
flowchart LR
  subgraph ESP[ESP32 — firmware et acquisition]
    G4[GPIO4 DATA] --- DHT[DHT11]
    A32[GPIO32 ADC1] --- MID[Point milieu LDR]
    A34[GPIO34 ADC1] --- DIV[Diviseur de tension TP3]
    DIV --- MQ[AO MQ-135]
    G27[GPIO27 entrée] --- DO[DO module pluie]
    G26[LED GPIO26 ou GPIO2 — conflit à vérifier] -.-> LED[LED témoin]
    V3[3V3 régulée] --- PULL[Pull-up DATA si nécessaire]
    V3 --- LDR[LDR]
    LDR --- MID
    MID --- R[Résistance fixe vers GND]
    GND((GND commun capteurs)) --- DHT
    GND --- MH[Comparateur module pluie]
    GND --- MQG[Module gaz MQ-135]
    GND --- ESPG[ESP32]
    V3 --- DHT
    V3 --- MH
    V3 --- MQG
    PL[Plaque module pluie] --- MH
  end
  ESP <-->|Wi-Fi / MQTT QoS 1| LAP[Poste portable Linux : Mosquitto, ingestion, SQLite, FastAPI, frontend natif]
  LAP -.->|Internet optionnel| EXT[Open-Meteo / Telegram]
```

Ce diagramme montre une architecture proposée, pas un câblage validé. Les
connexions d'alimentation du DHT11, du module de pluie et du MQ-135 sont à
confirmer sur les modules exacts ; le MQ-135 peut nécessiter une alimentation
propre (souvent 5 V selon la carte) et le diviseur TP3 doit être mesuré avant
GPIO34. La LED reste un conflit documenté GPIO26/GPIO2.

## Raccordement envisagé et protections

| Élément | Broche/module | Raccordement envisagé | Protection/contrôle préalable | Validation |
|---|---|---|---|---|
| DHT11 | VCC, GND, DATA | VCC 3,3 V si la variante le permet ; DATA GPIO4 ; pull-up DATA vers 3,3 V (4,7–10 kΩ) si absent du module | vérifier variante 3/4 broches, pull-up déjà monté et niveau haut DATA ; jamais pull-up vers 5 V | non vérifié |
| LDR | deux pattes + résistance fixe | 3,3 V → LDR → point milieu GPIO32 → résistance fixe (valeur à déterminer, 10 kΩ comme point de départ) → GND | résistance fixe définit courant/plage ; vérifier que la tension GPIO32 reste dans les limites ADC ; masse commune | non vérifié |
| Module de pluie (plaque + comparateur) | VCC, GND, DO, AO éventuel | plaque reliée au comparateur ; DO → GPIO27 ; AO éventuel seulement si identifié et ramené dans les limites 3,3 V | identifier marquage et circuit ; mesurer niveau DO et polarité à sec/humide ; vérifier tension AO max ; si sortie >3,3 V, diviseur/adaptation calculé et vérifié | non vérifié |
| Module gaz MQ-135 | VCC, GND, AO | AO → **diviseur de tension TP3** → GPIO34 ; alimentation selon la fiche exacte du module | vérifier référence/marquage du module, tension et courant d'alimentation, préchauffage, sortie AO min/max, valeurs du diviseur TP3 ; mesurer AO au multimètre avant raccordement ; ne jamais relier AO directement au GPIO | non vérifié |
| LED témoin | anode/cathode + résistance | GPIO26 **ou** GPIO2 selon vérification ; résistance de limitation adaptée | résoudre la contradiction table TP3 (`GPIO26`) vs exemple firmware (`LED_PIN 2` / `GPIO2`) ; vérifier LED intégrée ou externe | conflit à trancher |
| ESP32 | 3V3, GND, GPIO | alimentation par USB de la carte pour prototype ; capteurs alimentés selon courant disponible | ne jamais injecter 5 V sur GPIO/ADC ; vérifier capacité du régulateur et courant de démarrage Wi-Fi ; ADC1 pour signaux analogiques | dépend de la carte |
| Poste portable Linux | Wi-Fi/Ethernet, services locaux | serveur local Mosquitto + ingestion + SQLite + FastAPI + frontend ; lien ESP32 en Wi-Fi (routeur partagé ou hotspot du poste) | alimentation secteur ; pare-feu local ; aucun GPIO du poste nécessaire ; aucun port exposé à Internet | plateforme active |

**Protection 3,3 V impérative.** Toutes les entrées ESP32 doivent rester dans
les limites électriques de la puce : **3,3 V maximum, non tolérantes au 5 V**.
Ne pas se fier au nom « TTL », aux LED du module, ni à une mention commerciale
3,3–5 V : les variantes de modules diffèrent. Avant branchement, alimenter
chaque module sans ESP32 et mesurer ses sorties (DATA, AO, DO, point milieu
LDR) dans tous les états. Le MQ-135 doit passer par le diviseur TP3 ; tout
niveau qui peut dépasser 3,3 V exige une adaptation de niveau conçue pour
l'impédance d'entrée et la plage analogique, puis vérifiée au multimètre. Une
résistance série seule ne garantit pas une limitation de tension. Vérifier
également l'absence de tension négative et les transitoires.

**Masse et alimentation.** ESP32, DHT11, LDR, module de pluie et module gaz
MQ-135 doivent avoir une référence GND commune pour les signaux filaires. Ne
pas relier une sortie alimentée séparément à une entrée ESP32 sans masse de
référence et contrôle de niveau. Éviter d'alimenter un module depuis une
broche GPIO. Breadboard et fils longs augmentent le bruit et les faux
contacts ; les mesures analogiques peuvent nécessiter fils courts, découplage
local (100 nF près du module, selon module) et moyenne/filtrage numérique
documentés.

### Vérifications obligatoires du module MQ-135

Avant de le connecter ou d'activer `drivers/mq135.*`, relever une photo
lisible, la référence imprimée, le fabricant, la datasheet, le nombre de
broches, la tension et le courant d'alimentation, le temps de préchauffage, le
type de sortie (AO, DO, autre), la tension maximale au repos et en condition
haute, la polarité, la masse, la plage de mesure, les gaz cibles, l'unité
éventuelle, la courbe de sensibilité et le besoin de résistance de
charge/calibration. Vérifier si le module contient un chauffage et sa
consommation. Vérifier le schéma et les valeurs réelles du **diviseur de
tension TP3** entre AO et GPIO34, et mesurer la tension à GPIO34 dans tous les
états d'alimentation pour confirmer qu'elle reste dans les limites 3,3 V/ADC.
Tant que ces points manquent : pas de connexion, pas de publication de gaz,
pas de concentration ni d'unité. Après vérification, seul `gas_adc_raw` (code
ADC brut) peut être publié.

## Limites physiques et métrologiques

- **DHT11** : résolution entière de 1 °C et 1 %RH, précision typique limitée,
  plage de température 0–50 °C selon la fiche citée, réponse lente de plusieurs
  secondes. Sensible à l'emplacement, au soleil, à l'auto-échauffement et à
  l'absence d'abri ventilé. Pas adapté à des variations rapides ni à une
  comparaison de précision au seuil de ±1,5 °C/5 %RH sans validation séparée.
- **LDR** : résistance non linéaire, dépendante du spectre, température,
  géométrie et exemplaire. Le pont produit une tension dépendant de la
  résistance de référence ; aucun lux ne se déduit universellement de l'ADC.
- **Module de pluie** : la plaque conductrice détecte humidité/eau de surface,
  salissure, rosée et corrosion ; le comparateur DO donne un état selon seuil
  réglé, avec rebonds possibles et polarité à vérifier. AO éventuel varie avec
  l'état électrique de la plaque mais ne mesure ni hauteur ni intensité de
  précipitation en mm.
- **MQ-135** : réponse brute dépendante de l'alimentation, du préchauffage, de
  la température/humidité, de l'âge du capteur et du montage ; sans calibration
  et courbe de référence, `gas_adc_raw` n'est ni une concentration (ppm) ni un
  indice de qualité d'air. Ne pas en déduire de seuil d'alerte.
- **Pression** : indisponible sans baromètre adapté ; pression API externe n'est
  pas une observation locale et ne remplit pas `pressure_hpa`.

## LDR : formule et calibration

Pour le pont envisagé (3,3 V → LDR → `Vout` → `Rfixe` → GND) :

```text
Vout = 3.3 × Rfixe / (R_LDR + Rfixe)
R_LDR = Rfixe × (3.3 / Vout − 1)
```

Le point milieu est raccordé à **GPIO32** (ADC1) après vérification que la
tension reste dans les limites ADC/3,3 V. Le code ADC ne donne `Vout` qu'après
caractérisation de l'ADC et de son atténuation ; la valeur ADC brute reste la
donnée la plus traçable. Cette orientation produit un ADC croissant lorsque
l'éclairement fait baisser la résistance LDR ; un câblage inversé inverse le
sens. Documenter la résistance mesurée, le modèle d'ESP32, configuration ADC,
valeurs sombre/éclairée, géométrie et date. Un `light_relative` peut être
calculé entre références locales sombre `ADC_dark` et éclairée `ADC_bright` :

```text
light_relative = clamp((ADC − ADC_dark) / (ADC_bright − ADC_dark), 0, 1)
```

Cette normalisation est un indice relatif sans unité, non comparable entre
stations sans protocole commun. `lux` reste null/absent tant qu'une calibration
avec référence photométrique n'a pas été faite et documentée.

## Acquisition, horodatage et publication

1. Au boot, charger la configuration, tirer `boot_id`, connecter Wi-Fi (routeur
   partagé ou hotspot du poste), tenter NTP et établir MQTT/LWT. Le broker
   local est sur le poste portable ; Internet n'est pas requis pour publier.
2. À chaque cycle (60 s par défaut), lire chaque driver une fois ; valider
   bornes/plausibilité, remplir `sensor_health` et incrémenter les erreurs.
3. Publier les valeurs non disponibles comme `null` ou les omettre selon le
   contrat ; ne jamais substituer 0, Open-Meteo, ni une simulation en mode réel.
4. `pressure_hpa`, `rain_mm`, `lux` restent null/absents tant qu'un équipement
   et une méthode de mesure adaptés ne les fournissent. `gas_adc_raw` reste
   null/absent tant que le module MQ-135, son alimentation et le diviseur TP3
   ne sont pas vérifiés ; sa valeur est un code ADC brut, jamais une
   concentration.
5. Sur erreur capteur, publier le reste avec `sensor_status=partial` ; si tous
   les capteurs actifs échouent, `error`.
6. En perte réseau, tampon NVS borné de messages complets, vidage ordonné au
   retour, compteur `dropped` dans status.
7. `ts_utc` porte l'heure de mesure UTC ; `clock_status` la qualité NTP. Le
   serveur ajoute `received_at` ; les horodatages sans NTP ne sont pas annoncés
   comme synchronisés.
8. `SIM_MODE=1` remplace l'acquisition par le générateur, garde le même pipeline
   et force `src="sim"`.

## Critères d'acceptation

- Messages sim valident le JSON Schema v1 et gardent leur `src=sim`.
- En réel, DHT11, module de pluie, LDR et MQ-135 sont diagnostiqués
  indépendamment et tout canal en attente demeure null/absent ; le contrat ne
  contient ni pression inventée, ni pluie en mm, ni lux issus d'une conversion
  arbitraire, ni concentration/ppm de gaz.
- La LED reste documentée avec le conflit GPIO26/GPIO2 jusqu'à vérification
  physique ; aucun choix silencieux n'est introduit dans le firmware.
- `gas_adc_raw` n'est publié qu'après vérification identité/alimentation/
  diviseur TP3 et reste un entier brut 0–4095 sans interprétation.
- DATA, DO, AO, point milieu LDR et LED n'atteignent le GPIO qu'après revue de
  leur niveau électrique ; AO MQ-135 passe obligatoirement par le diviseur TP3.
- Une coupure Wi-Fi de 5 min est suivie de la reprise et de la déduplication
  par `(station_id, boot_id, seq)`.
- Test manuel de câblage, protections et limites documenté avant qu'un statut
  `validé sur matériel` puisse être annoncé.
