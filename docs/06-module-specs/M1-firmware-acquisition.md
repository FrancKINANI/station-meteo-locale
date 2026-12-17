# MOD-1 — Firmware acquisition & publication

**Capacités :** CAP-01, CAP-02, CAP-10 · **Incrément :** I2 · **ADR :** 0001,
0007, 0008, 0009, 0011, 0012, 0015

## But et responsabilités

Le firmware tourne exclusivement sur l'ESP32. Il lit les capteurs réellement
identifiés, valide et horodate les mesures, donne une identité stable à chaque
message, publie MQTT QoS 1 et tamponne les messages pendant une coupure réseau.
Le Raspberry Pi 5 héberge Mosquitto, l'ingestion, SQLite, l'API FastAPI et le
frontend HTML/CSS/JavaScript natif, ainsi que les futurs services Open-Meteo,
ML et alertes. Le Pi ne remplace pas l'ESP32 comme contrôleur de capteurs.

## Inventaire et disponibilité des grandeurs

Matériel constaté : ESP32 (variante/carte exacte à confirmer), Raspberry Pi 5,
breadboard, DHT11, module de pluie MH-RD avec plaque et comparateur AO/DO, LDR,
capteur de gaz dont la référence exacte est inconnue. Aucun BMP280 ou autre
capteur de pression n'est identifié.

| Grandeur/signal | Matériel actuel | Contrat et sémantique |
|---|---|---|
| Température | DHT11 | `temperature_c`; résolution 1 °C, précision publiée typique ±2 °C, plage nominale 0–50 °C ; mesure d'ambiance non abritée = biais possible |
| Humidité relative | DHT11 | `humidity_pct`; résolution 1 %RH, précision publiée typique ±4 %RH à 25 °C (jusqu'à ±5 %RH selon la fiche consultée) ; plage nominale 20–90 %RH, dépendante de la température |
| Pression atmosphérique | Aucun capteur identifié | `pressure_hpa: null` ou absent ; ne pas dériver une observation depuis Open-Meteo. `pressure_msl_hpa` ne sera pas calculée sans mesure absolue et altitude fiable |
| Lumière | LDR + pont diviseur | `light_adc_raw` (code ADC sans unité) et éventuellement `light_relative` après procédure de calibration locale ; `lux: null`/absent jusqu'à calibration photométrique |
| Eau sur la plaque | MH-RD, DO et AO | `rain_detected` est la présence d'eau selon seuil réglable ; `rain_plate_adc` est le code brut AO ; ni l'un ni l'autre n'est une quantité de pluie. `rain_mm` absent/null |
| Gaz | Référence inconnue | aucune mesure publiée/interprétée. Le canal est `pending_identification`; connexion électrique interdite avant vérifications ci-dessous |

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
  config/pins.h             affectation proposée et options ENABLE_*
  config/settings.h         intervalle, station_id, SIM_MODE
  drivers/dht11.*           température/humidité, contrôle cadence et checksum
  drivers/mh_rd.*           DO binaire + AO brut, polarité documentée après vérification
  drivers/ldr.*             ADC brut, normalisation relative calibrée
  drivers/gas.*             absent tant que le modèle et les interfaces ne sont pas identifiés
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

## Interfaces et configuration

| Sens | Élément | Détail |
|---|---|---|
| Entrée | Capteurs | DHT11, LDR, MH-RD après contrôle électrique ; gaz désactivé/en attente |
| Entrée | Configuration compilée | Wi-Fi/MQTT via fichiers locaux ignorés par Git, `STATION_ID`, `SAMPLE_INTERVAL_S`, `SIM_MODE`, activation par capteur |
| Sortie | `meteo/{station_id}/measurements` | QoS 1, schéma `telemetry-v1`, identité `(station_id, boot_id, seq)` |
| Sortie | `meteo/{station_id}/status` | statut retenu, en ligne/hors ligne, `boot_id`, compteurs de perte |
| Entrée | `meteo/{station_id}/cmd` | paramètres limités et validés ; pas de commande d'actionneur |
| Sortie | Série | logs structurés sans secrets |

La cible matérielle du Pi est Raspberry Pi 5. Le Pi et l'ESP32 partagent le
raccordement à la masse uniquement lorsqu'un signal filaire les relie ; dans la
configuration proposée ici, les capteurs sont sur l'ESP32 et la communication
Pi↔ESP32 est Wi-Fi/MQTT, donc aucune masse électrique Pi↔ESP32 n'est requise.

## Broches proposées — à vérifier avant raccordement

Hypothèse de travail : carte ESP32 classique fondée sur ESP32-WROOM-32. La
référence de carte n'étant pas confirmée, les noms GPIO et fonctions doivent
être comparés à sa sérigraphie et sa fiche avant câblage.

| Signal | Broche candidate | Justification | Statut |
|---|---|---|---|
| DHT11 DATA | GPIO4 | entrée/sortie numérique disponible sur ESP32 classique ; séparée des ADC | proposition, non vérifiée |
| LDR point milieu du pont | GPIO34 / ADC1_CH6 | entrée seule adaptée à l'analogique ; ADC1 utilisable avec Wi-Fi | proposition, non vérifiée |
| MH-RD AO | GPIO35 / ADC1_CH7 | entrée seule adaptée à l'analogique ; ADC1 utilisable avec Wi-Fi | proposition, non vérifiée |
| MH-RD DO | GPIO27 | entrée numérique candidate ; éviter GPIO de strapping et utiliser niveau logique sûr | proposition, non vérifiée |
| Gaz | aucune | modèle, alimentation et sorties non connus | en attente d'identification |

GPIO34–39 sont entrée seule et sans pull-up/pull-down interne sur ESP32
classique. ADC2 est à éviter pour les conversions pendant l'usage Wi-Fi ; les
deux signaux analogiques sont donc proposés sur ADC1. Les caractéristiques ADC
et l'affectation doivent être revérifiées si la carte est une autre famille
(ESP32-S2/S3/C3, etc.). Le choix de GPIO4/27 reste une proposition de brochage,
pas une validation électrique. Référence : [datasheet ESP32](https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf).

## Schéma électronique de principe

```mermaid
flowchart LR
  subgraph ESP[ESP32 — firmware et acquisition]
    G4[GPIO4 DATA] --- DHT[DHT11]
    A34[GPIO34 ADC1] --- MID[Point milieu LDR]
    A35[GPIO35 ADC1] --- AO[AO MH-RD]
    G27[GPIO27 entrée] --- DO[DO MH-RD]
    V3[3V3 régulée] --- PULL[Pull-up DATA si nécessaire]
    V3 --- LDR[LDR]
    LDR --- MID
    MID --- R[Résistance vers GND]
    GND((GND commun capteurs)) --- DHT
    GND --- MH[Comparateur MH-RD]
    GND --- ESPG[ESP32]
    V3 --- DHT
    V3 --- MH
    PL[Plaque MH-RD] --- MH
  end
  ESP <-->|Wi-Fi / MQTT QoS 1| PI[Raspberry Pi 5 : Mosquitto, ingestion, SQLite, FastAPI, frontend natif]
  GAS[Capteur gaz : référence inconnue] -. pas de connexion .-> ESP
```

Ce diagramme montre une architecture proposée, pas un câblage validé. Les
connexions VCC 3,3 V du DHT11 et MH-RD sont à confirmer sur les modules exacts.

## Raccordement proposé et protections

| Élément | Broche/module | Raccordement envisagé | Protection/contrôle préalable | Validation |
|---|---|---|---|---|
| DHT11 | VCC, GND, DATA | VCC 3,3 V si la variante le permet ; DATA GPIO4 ; pull-up DATA vers 3,3 V (4,7–10 kΩ) si absent du module | vérifier variante 3/4 broches, pull-up déjà monté et niveau haut DATA ; jamais pull-up vers 5 V | non vérifié |
| LDR | deux pattes | 3,3 V → LDR → point milieu GPIO34 → résistance fixe proposée 10 kΩ → GND | résistance fixe définit courant/plage ; résistance et topologie à ajuster par mesure ; masse commune | non vérifié |
| MH-RD plaque/comparateur | VCC, GND, AO, DO | plaque reliée au comparateur ; AO→GPIO35 ; DO→GPIO27 ; alimentation 3,3 V envisagée seulement si module fonctionne correctement ainsi | identifier marquage et circuit ; mesurer AO/DO max à l'alimentation choisie ; si sortie >3,3 V, ne pas connecter directement : diviseur/calcul ou level shifter puis vérification au multimètre | non vérifié |
| Capteur de gaz | modèle non lu | aucun fil vers ESP32 tant que l'identification est absente | voir liste obligatoire ci-dessous | bloqué |
| ESP32 | 3V3, GND, GPIO | alimentation par USB de la carte pour prototype ; capteurs alimentés selon courant disponible | ne jamais injecter 5 V sur GPIO/ADC ; vérifier capacité du régulateur et courant de démarrage Wi-Fi | dépend de la carte |
| Raspberry Pi 5 | USB-C et réseau | alimentation officielle/adaptée ; services locaux, lien ESP32 en Wi-Fi | alimentation Pi séparée ; aucun GPIO Pi nécessaire à cette architecture | plateforme retenue |

**Protection 3,3 V impérative.** Toutes les entrées ESP32 doivent rester dans
les limites électriques de la puce. Ne pas se fier au nom « TTL », aux LED du
module, ni à une mention commerciale 3,3–5 V : les variantes MH-RD diffèrent.
Avant branchement, alimenter le module sans ESP32 et mesurer AO et DO dans
tous les états ; tout niveau qui peut dépasser 3,3 V exige une adaptation de
niveau conçue pour l'impédance d'entrée et la plage analogique, puis vérifiée.
Une résistance série seule ne garantit pas une limitation de tension. Vérifier
également l'absence de tension négative et les transitoires.

**Masse et alimentation.** ESP32, DHT11, LDR et comparateur MH-RD doivent avoir
une référence GND commune pour les signaux filaires. Ne pas relier une sortie
alimentée séparément à une entrée ESP32 sans masse de référence et contrôle de
niveau. Éviter d'alimenter la plaque ou le Pi depuis une broche GPIO. Breadboard
et fils longs augmentent le bruit et les faux contacts ; les mesures analogiques
peuvent nécessiter fils courts, découplage local (100 nF près du module, selon
module) et moyenne/filtrage numérique documentés.

### Vérifications obligatoires du capteur de gaz

Avant de le connecter ou d'ajouter un driver, relever une photo lisible,
référence imprimée, fabricant, datasheet, nombre de broches, tension et courant
d'alimentation, temps de préchauffage, type de sortie (résistive, AO, DO,
UART/I²C), tension maximale au repos et en condition haute, polarité, masse,
plage de mesure, gaz cibles, unité, courbe de sensibilité et besoin de
résistance de charge/calibration. Vérifier si le module contient un chauffage
et sa consommation. Comparer toutes les tensions aux limites ESP32 et concevoir
une adaptation protégée avant raccordement. Tant que ces points manquent : pas
de connexion, pas de champ de concentration, pas d'unité ni d'interprétation.

## Limites physiques et métrologiques

- **DHT11** : résolution entière de 1 °C et 1 %RH, précision typique limitée,
  plage de température 0–50 °C selon la fiche citée, réponse lente de plusieurs
  secondes. Sensible à l'emplacement, au soleil, à l'auto-échauffement et à
  l'absence d'abri ventilé. Pas adapté à des variations rapides ni à une
  comparaison de précision au seuil de ±1,5 °C/5 %RH sans validation séparée.
- **LDR** : résistance non linéaire, dépendante du spectre, température,
  géométrie et exemplaire. Le pont produit une tension dépendant de la
  résistance de référence ; aucun lux ne se déduit universellement de l'ADC.
- **MH-RD** : la plaque conductrice détecte humidité/eau de surface, salissure,
  rosée et corrosion ; le comparateur DO donne un état selon seuil réglé, avec
  rebonds possibles. AO varie avec l'état électrique de la plaque mais ne
  mesure ni hauteur ni intensité de précipitation en mm.
- **Gaz inconnu** : performances et dangers électriques non évaluables avant
  identification. Aucune mesure de gaz n'est disponible dans la version
  actuelle.
- **Pression** : indisponible sans baromètre adapté ; pression API externe n'est
  pas une observation locale et ne remplit pas `pressure_hpa`.

## LDR : formule et calibration

Pour le pont proposé (3,3 V → LDR → `Vout` → `Rfixe` → GND) :

```text
Vout = 3.3 × Rfixe / (R_LDR + Rfixe)
R_LDR = Rfixe × (3.3 / Vout − 1)
```

Le code ADC ne donne `Vout` qu'après caractérisation de l'ADC et de son
atténuation ; la valeur ADC brute reste la donnée la plus traçable. Cette
orientation produit un ADC croissant lorsque l'éclairement fait baisser la
résistance LDR ; un câblage inversé inverse le sens. Documenter la résistance
mesurée, le modèle d'ESP32, configuration ADC, valeurs sombre/éclairée,
géométrie et date. Un `light_relative` peut être calculé entre références
locales sombre `ADC_dark` et éclairée `ADC_bright` :

```text
light_relative = clamp((ADC − ADC_dark) / (ADC_bright − ADC_dark), 0, 1)
```

Cette normalisation est un indice relatif sans unité, non comparable entre
stations sans protocole commun. `lux` reste null/absent tant qu'une calibration
avec référence photométrique n'a pas été faite et documentée.

## Acquisition, horodatage et publication

1. Au boot, charger la configuration, tirer `boot_id`, connecter Wi-Fi, tenter
   NTP et établir MQTT/LWT.
2. À chaque cycle (60 s par défaut), lire chaque driver une fois ; valider
   bornes/plausibilité, remplir `sensor_health` et incrémenter les erreurs.
3. Publier les valeurs non disponibles comme `null` ou les omettre selon le
   contrat ; ne jamais substituer 0, Open-Meteo, ni une simulation en mode réel.
4. `pressure_hpa`, `rain_mm`, `lux` et toute valeur gaz restent null/absents
   tant qu'un équipement et une méthode de mesure adaptés ne les fournissent.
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
- En réel, DHT11/MH-RD/LDR sont diagnostiqués indépendamment et tout canal en
  attente demeure null/absent ; le contrat ne contient ni pression inventée,
  ni pluie en mm, ni lux issus d'une conversion arbitraire.
- AO/DO et DATA n'atteignent le GPIO qu'après revue de leur niveau électrique.
- Une coupure Wi-Fi de 5 min est suivie de la reprise et de la déduplication
  par `(station_id, boot_id, seq)`.
- Test manuel de câblage, protections et limites documenté avant qu'un statut
  `validé sur matériel` puisse être annoncé.
