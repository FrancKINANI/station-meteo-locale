# Audit matériel — conception de la station météo

**Date :** 2026-12-17 · **État :** audit documentaire, aucun câblage effectué

## Inventaire déclaré

ESP32 (variante à confirmer), Raspberry Pi 5, breadboard, DHT11, module MH-RD
(plaque et comparateur avec AO/DO), LDR et capteur de gaz de référence inconnue.
Aucun capteur de pression n'a été identifié. L'inventaire ne confirme ni les
références précises des modules/carte, ni leurs tensions réelles de sortie.

## Écarts entre conception antérieure et matériel

| Sujet | Conception antérieure | Matériel identifié | Décision documentaire |
|---|---|---|---|
| Température/humidité | DHT22 | DHT11 | MOD-1 décrit DHT11, précision/résolution/fréquence ; exigences métrologiques restent des cibles à valider |
| Pression | BMP280, pression absolue + MSL | aucun baromètre | `pressure_hpa` et `pressure_msl_hpa` restent nulles/absentes pour le réel ; aucune pression API ne devient une observation |
| Luminosité | LDR présentée comme lux approximatifs | LDR seule | pont diviseur ; code ADC brut ou indice relatif après calibration locale ; `lux` uniquement après calibration photométrique |
| Pluie | pluie DO/AO, AO parfois qualifié d'intensité | MH-RD plaque + comparateur AO/DO | AO = signal analogique d'état de plaque ; DO = binaire au seuil réglable ; jamais des mm |
| Gaz | généralement supposé disponible/à brancher | modèle non connu | driver et câblage suspendus ; aucune unité/concentration/interprétation |
| Calculateur local | poste ou Pi générique | Raspberry Pi 5 disponible | Pi 5 retenu pour Mosquitto, ingestion, SQLite, FastAPI, frontend natif et futurs services ; firmware reste sur ESP32 |
| Contrat télémétrie | `lux`, pression, pluie en schéma permissif | nouvelles grandeurs partielles | ajouts optionnels compatibles v1 avec unités/sémantique explicites ; détails ADR-0015 |

## État des mesures et provenances

| Mesure | Avec matériel actuel en réel | Simulation |
|---|---|---|
| Température, humidité | DHT11 ; qualité limitée, valeur lue selon driver | valeurs synthétiques, `src=sim` |
| Pression atmosphérique | indisponible ; null/absente | possibilité de séries synthétiques `src=sim`, jamais fusionnées avec real |
| Luminosité | ADC brut après contrôle électrique ; indice relatif seulement après calibration locale | indice synthétique `src=sim`, sans prétendre à une calibration physique |
| Lux | indisponibles tant qu'une calibration photométrique n'existe pas | aucune série de lux calibrés n'est générée par défaut |
| Eau sur plaque | MH-RD via DO/AO après contrôle de polarité, seuil et tensions | scénario synthétique `src=sim` |
| Pluie en mm | indisponible ; le MH-RD ne mesure pas un cumul | générable pour tester le pipeline, toujours `sim` et clairement séparé |
| Gaz | indisponible avant identification et qualification | aucun canal générique de gaz n'est simulé avant que modèle, unité et sémantique soient connus |

Les services Open-Meteo, prévision locale, alertes, interface et exploitation
restent dans l'architecture cible. En réel, fonctions nécessitant une pression
locale sont neutralisées jusqu'à installation d'un baromètre. L'absence de
données d'une grandeur n'est jamais compensée par une autre provenance.

## Raccordement candidat

Le tableau complet, le diagramme Mermaid, la formule/calibration LDR et les
protections figurent dans [MOD-1](06-module-specs/M1-firmware-acquisition.md).
Résumé hypothétique ESP32 classique : DHT11 DATA→GPIO4, LDR→ADC1 GPIO34,
MH-RD AO→ADC1 GPIO35, DO→GPIO27. Ce brochage est **proposé, pas vérifié** et
dépend de la variante ESP32. Tout signal filaire partage GND avec l'ESP32.
Entrées ESP32 limitées à 3,3 V : vérifier au multimètre les maxima de AO/DO/DATA
avant raccordement ; ajouter un adaptateur calculé et revérifié si un niveau
excède la limite. Ne pas alimenter le Pi depuis l'ESP32 ni supposer qu'une
carte « 3,3–5 V » protège automatiquement ses sorties.

Le capteur gaz est laissé sans broche. Il faut relever référence/fabricant,
datasheet, brochage, alimentation, consommation/chauffage, type et tension de
sortie, plage, gaz cible, unité et besoin d'étalonnage. Une évolution
incompatible du contrat nécessitera telemetry-v2 et ADR avant migration.

## Références de conception

- [MOD-1 — Firmware et électronique](06-module-specs/M1-firmware-acquisition.md)
- [ADR-0012 — pression locale conditionnelle](05-adrs/ADR-0012-pression-absolue-et-msl.md)
- [ADR-0015 — matériel et évolution v1](05-adrs/ADR-0015-materiel-reel-et-telemetrie.md)
- [Fiche technique DHT11 consultée](https://moodle.upm.es/en-abierto/pluginfile.php/47163/mod_page/content/10/DHT11.PDF)
- [Datasheet ESP32 Espressif](https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf)
- [Guide MH-RD](https://handsontec.com/dataspecs/sensor/Raindrop%20sensor.pdf) — variantes commerciales possibles, ce guide ne valide pas l'exemplaire physique.
