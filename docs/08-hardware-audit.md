# Audit matériel — conception de la station météo

**Date :** 2026-12-22 · **État :** audit documentaire et affectations de travail ;
test capteurs individuels T-036 effectué et accepté (relevés bruts ci-dessous) ;
câblage définitif, diviseur TP3 et conflit LED restent à consolider

## Inventaire actuel

- **ESP32** (variante/carte exacte à confirmer) ;
- **poste portable Linux (Omarchy / Arch)** servant de serveur local (broker
  MQTT, ingestion, SQLite, FastAPI, frontend, analytique/alertes/ML) ;
- **breadboard et fils de liaison** ;
- **DHT11** ;
- **module de gaz MQ-135** identifié dans la documentation TP3 — référence
  physique exacte, alimentation, préchauffage et sortie AO restent à vérifier ;
- **module capteur de pluie** (type plaque + comparateur, famille MH-RD) avec
  sortie DO ; présence/utilisation de AO à confirmer ;
- **LDR**.

Aucun capteur de pression (BMP280 ou autre baromètre) n'est identifié. Le
Raspberry Pi 5 n'est **plus** la plateforme locale active : il est retiré de
l'implémentation actuelle et conservé comme cible future optionnelle différée
(ADR-0016). L'inventaire ne confirme ni les tensions réelles d'alimentation, ni
les niveaux maximaux des sorties, ni les valeurs du diviseur TP3.

## Affectation GPIO de travail (à vérifier avant raccordement)

| Signal | Composant | GPIO | État |
|---|---|---|---|
| DATA | DHT11 | GPIO4 | affectation de travail ; variante, alimentation et pull-up à vérifier |
| AO | Module gaz MQ-135 | GPIO34 via diviseur de tension TP3 | affectation de travail ; diviseur obligatoire, identité et tension AO à vérifier |
| DO | Module capteur de pluie | GPIO27 | affectation de travail ; polarité eau/sèche à vérifier |
| Point milieu | LDR + résistance fixe | GPIO32 (entrée analogique) | affectation de travail ; pont diviseur et limites ADC à vérifier |
| LED témoin | — | **conflit** : GPIO26 (table TP3) ou GPIO2 (`LED_PIN 2` dans l'exemple firmware) | non tranché ; vérification physique requise |

Aucune connection n'est déclarée validée. Le tableau complet, le diagramme,
la formule du pont LDR et les protections figurent dans
[MOD-1](06-module-specs/M1-firmware-acquisition.md).

## Relevés du test capteurs (T-036 — 2026-12-22)

Test réalisé avec `tests/test_capteurs.cpp` sur ESP32-D0WDQ6-V3
(`/dev/ttyUSB0`, CP2102) ; logs horodatés dans `data/logs/`. Valeurs brutes
uniquement, aucune calibration ni conversion d'unité.

| Capteur | Relevé observé | Statut |
|---|---|---|
| DHT11 GPIO4 | 18,2–18,3 °C et 75 % HR sur 8 cycles consécutifs ; lectures intermittentes ensuite lors de réouvertures du moniteur | accepté pour T-036 ; contact/pull-up à surveiller |
| MQ-135 GPIO34 (via diviseur TP3) | ADC brut 179–388, tension 288–530 mV ; pas de conversion gaz | accepté pour T-036 ; identité/préchauffage/diviseur à consigner |
| Pluie DO GPIO27 | `DO=1` à sec (`PAS DE DETECTION`) | accepté pour T-036 ; test humide et polarité réelle non consignés |
| LDR GPIO32 | ADC 0, 142 mV sous luminosité constante | accepté pour T-036 ; plage sombre/éclairé à relever, aucune valeur lux |

Ce comportement fait partie des attendus IoT/edge : le firmware
T-013 rejette la lecture DHT (`sensor_health.dht11=error`, champ omis) tout en
publiant les autres canaux avec `sensor_status=partial`, sans redémarrage ni
valeur inventée.

Aucun reboot ni crash n'a été observé pendant les captures ; le crash
`Interrupt wdt timeout` constaté antérieurement n'a pas été reproduit. Le test
capteurs individuels (T-036) est considéré OK au 2026-12-22 ; il ne vaut pas
validation du firmware intégré ni des grandeurs calibrées.

## Contraintes électriques impératives

- Les entrées/GPIO/ADC de l'ESP32 sont **3,3 V uniquement et non tolérantes au
  5 V**. Ne jamais appliquer 5 V sur un GPIO même si un module est alimenté en
  5 V.
- Le module MQ-135 peut nécessiter une alimentation supérieure à 3,3 V selon
  sa carte ; dans ce cas sa sortie AO peut dépasser 3,3 V et **doit passer par
  le diviseur de tension TP3** avant GPIO34. Mesurer AO au multimètre dans les
  conditions réelles avant raccordement et vérifier que le niveau reste dans
  les limites de l'ADC et de la broche.
- La LDR doit être montée avec une **résistance fixe en pont diviseur** ; la
  tension du point milieu sur GPIO32 doit rester dans les limites ADC de la
  carte. Documenter la valeur mesurée de la résistance et la plage observée.
- Vérifier la **polarité du DO** du capteur de pluie (état sec vs humide) et
  son niveau haut avant de l'interpréter dans le firmware.
- Vérifier la variante du DHT11 (alimentation et pull-up DATA vers 3,3 V si
  nécessaire ; jamais de pull-up vers 5 V).
- Tous les signaux filaires des capteurs partagent une masse (GND) commune
  avec l'ESP32. Le poste portable et l'ESP32 communiquent par Wi-Fi/MQTT : aucun
  lien de masse poste↔ESP32 n'est requis dans cette topologie.
- Ne pas alimenter de module depuis une broche GPIO de l'ESP32 ; vérifier la
  capacité du régulateur et les pics de courant Wi-Fi.

## Écarts entre conception antérieure et matériel

| Sujet | Conception antérieure | Matériel identifié | Décision documentaire |
|---|---|---|---|
| Température/humidité | DHT22 | DHT11 | MOD-1 décrit DHT11, précision/résolution/fréquence ; exigences métrologiques restent des cibles à valider |
| Pression | BMP280, pression absolue + MSL | aucun baromètre | `pressure_hpa` et `pressure_msl_hpa` restent nulles/absentes pour le réel ; aucune pression API ne devient une observation |
| Luminosité | LDR présentée comme lux approximatifs | LDR seule sur GPIO32 | pont diviseur avec résistance fixe ; code ADC brut ou indice relatif après calibration locale ; `lux` uniquement après calibration photométrique |
| Pluie | pluie DO/AO, AO parfois qualifié d'intensité | module de pluie type MH-RD, DO sur GPIO27 | DO = binaire au seuil réglable après vérification de polarité ; AO éventuel = code brut d'état de plaque ; jamais des mm |
| Gaz | généralement supposé disponible/à brancher | module MQ-135 identifié dans TP3, détails physiques à vérifier | GPIO34 via diviseur TP3 ; seul `gas_adc_raw` (code ADC brut) est défini ; aucune concentration/ppm |
| Calculateur local | poste ou Pi générique | poste portable Linux (Omarchy / Arch) | poste portable retenu pour Mosquitto, ingestion, SQLite, FastAPI, frontend natif et futurs services ; Pi 5 différé optionnel (ADR-0016) |
| LED | table TP3 GPIO26 / exemple firmware GPIO2 | contradiction non résolue | les deux pins sont documentés ; aucune sélection silencieuse ; vérification physique requise |
| Contrat télémétrie | `lux`, pression, pluie en schéma permissif | nouvelles grandeurs partielles + gaz brut | ajouts optionnels compatibles v1 avec unités/sémantique explicites ; `gas_adc_raw` ajouté par ADR-0017 ; détails ADR-0015 et ADR-0017 |

## État des mesures et provenances

| Mesure | Avec matériel actuel en réel | Simulation |
|---|---|---|
| Température, humidité | DHT11 ; qualité limitée, valeur lue selon driver | valeurs synthétiques, `src=sim` |
| Pression atmosphérique | indisponible ; null/absente | possibilité de séries synthétiques `src=sim`, jamais fusionnées avec real |
| Luminosité | `light_adc_raw` sur GPIO32 après contrôle électrique ; `light_relative` seulement après calibration locale | indice synthétique `src=sim`, sans prétendre à une calibration physique |
| Lux | indisponibles tant qu'une calibration photométrique n'existe pas | aucune série de lux calibrés n'est générée par défaut |
| Eau sur plaque | module de pluie via DO sur GPIO27 après contrôle de polarité et de niveau ; AO éventuel seulement si vérifié | scénario synthétique `src=sim` |
| Pluie en mm | indisponible ; le module de pluie ne mesure pas un cumul | générable pour tester le pipeline, toujours `sim` et clairement séparé |
| Gaz | `gas_adc_raw` brut possible sur GPIO34 après vérification identité/alimentation/diviseur TP3 ; aucune concentration | pas de concentration simulée ; toute valeur brute éventuelle resterait `sim` et sans unité |

Les services Open-Meteo, prévision locale, alertes, interface et exploitation
restent dans l'architecture cible. En réel, les fonctions nécessitant une
pression locale sont neutralisées jusqu'à installation d'un baromètre.
Open-Meteo et Telegram sont des intégrations optionnelles dépendantes
d'Internet ; le cœur de la chaîne fonctionne en réseau local sans Internet
(ADR-0016). L'absence de données d'une grandeur n'est jamais compensée par une
autre provenance.

## Incertitudes matérielles restantes

1. Variante exacte de la carte ESP32 et de ses ADC (`GPIO32`/`GPIO34` ADC1 sur
   ESP32 classique, à confirmer sur la carte).
2. Référence physique du module MQ-135, tension/courant d'alimentation,
   préchauffage, sortie AO min/max, impédance de sortie et valeurs réelles du
   diviseur TP3.
3. Polarité et niveau haut du DO du module de pluie ; intérêt et câblage
   éventuel de son AO.
4. Valeur de la résistance fixe du pont LDR et plage de tension sur GPIO32.
5. Variante du DHT11 (brochage, alimentation, pull-up intégré ou non).
6. Conflit LED GPIO26 vs GPIO2 : à trancher par observation de la carte et du
   firmware d'exemple.
7. Aucune mesure métrologique comparative (température, humidité, luminosité,
   gaz) n'a été réalisée ; aucune validation matérielle n'est revendiquée.

Le module de gaz est désormais raccordable uniquement après ces vérifications
et via le diviseur TP3 ; il ne publie qu'un code ADC brut. Une éventuelle
conversion en concentration nécessitera une calibration documentée et un
contrat/ADR dédié. Toute évolution incompatible du contrat nécessitera
`telemetry-v2` et un ADR avant migration.

## Outillage de test capteurs

Le sketch [`tests/test_capteurs.cpp`](../tests/test_capteurs.cpp) est compilé
et téléversé sans Arduino IDE via le projet PlatformIO
[`firmware/test-capteurs/platformio.ini`](../firmware/test-capteurs/platformio.ini)
(cible `esp32dev`, moniteur 115200) :

```bash
make sensors-build                   # compile seulement
make sensors-upload                  # compile + téléverse
make sensors-monitor                 # moniteur série + log
make sensors-run                     # téléverse puis moniteur
make sensors-run PORT=/dev/ttyUSB0   # port explicite si besoin
```

La sortie du moniteur est enregistrée dans un nouveau fichier
`data/logs/esp32-<horodatage>.log` à chaque exécution (dossier ignoré par
Git). Ces commandes servent à recueillir les mesures de T-036 ; elles ne
remplacent ni T-035 (vérification électrique) ni la consignation des résultats
dans cet audit.

## Références de conception

- [MOD-1 — Firmware et électronique](06-module-specs/M1-firmware-acquisition.md)
- [ADR-0012 — pression locale conditionnelle](05-adrs/ADR-0012-pression-absolue-et-msl.md)
- [ADR-0015 — matériel et évolution v1](05-adrs/ADR-0015-materiel-reel-et-telemetrie.md)
- [ADR-0016 — poste portable local et Pi 5 différé](05-adrs/ADR-0016-poste-local-et-pi5-differe.md)
- [ADR-0017 — brochage ESP32 et gaz MQ-135 brut](05-adrs/ADR-0017-brochage-et-gaz-brut.md)
- [Fiche technique DHT11 consultée](https://moodle.upm.es/en-abierto/pluginfile.php/47163/mod_page/content/10/DHT11.PDF)
- [Datasheet ESP32 Espressif](https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf)
- [Guide MH-RD](https://handsontec.com/dataspecs/sensor/Raindrop%20sensor.pdf) — variantes commerciales possibles, ce guide ne valide pas l'exemplaire physique.
