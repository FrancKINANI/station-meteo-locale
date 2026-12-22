# ADR-0015 — Conception matérielle disponible et évolution additive de telemetry-v1

**Statut :** Accepté (complété par ADR-0016 pour le poste local et ADR-0017 pour le brochage et le gaz brut) · **Date :** 2026-12-17 · **Drivers :** QA-1, QA-5, QA-7

> **Complément 2026-12-21 (sans réécrire la décision historique) :** ADR-0016
> remplace le Raspberry Pi 5 par le poste portable Linux comme plateforme
> locale active (Pi 5 différé optionnel) et fixe les scénarios réseau/cœur hors
> ligne. ADR-0017 précise le brochage de travail (GPIO4/27/32/34), le diviseur
> TP3 du MQ-135, le conflit LED GPIO26/GPIO2 et ajoute le champ optionnel brut
> `gas_adc_raw`. Les phrases ci-dessous décrivent l'état retenu au 2026-12-17 ;
> pour le gaz, elles sont complétées par ADR-0017 (code ADC brut seulement,
> aucune concentration).

## Contexte

L'inventaire physique confirmé est ESP32, Raspberry Pi 5, breadboard, DHT11,
module de pluie MH-RD (plaque + comparateur AO/DO), LDR et capteur de gaz dont
la référence reste inconnue. Aucun baromètre n'a été identifié. La conception
antérieure spécifiait DHT22, BMP280 et lux convertis depuis l'ADC. Les variantes
de cartes et modules ne sont pas identifiées et aucun raccordement n'a été
mesuré.

## Décision

1. Le firmware reste sur ESP32 ; le Raspberry Pi 5 héberge les services locaux.
2. DHT11 fournit les canaux température et humidité avec sa résolution et ses
   limites documentées. Pression, gaz et lux calibrés restent indisponibles.
3. La LDR utilise un pont diviseur. En v1, `light_adc_raw` est un code ADC brut
   sans unité ; `light_relative` est facultatif et exige une calibration
   locale consignée ; `lux` est réservé aux lux calibrés.
4. MH-RD AO est le signal analogique d'état électrique de la plaque et DO une
   détection binaire selon seuil réglable. Aucun signal MH-RD ne signifie des
   millimètres de pluie.
5. Aucun capteur gaz n'est raccordé ou interprété avant identification,
   lecture de la fiche technique et vérification de l'alimentation, courant,
   brochage, sortie et limites de tension.
6. Les nouvelles propriétés optionnelles `light_adc_raw`, `light_relative`,
   `rain_plate_adc`, `quality.clock_status` et `quality.sensor_health` sont
   ajoutées de façon additive dans le schéma v1. Les propriétés historiques
   restent lisibles ; `lux` est déprécié pour toute valeur non calibrée.
7. Les raccordements et numéros GPIO de MOD-1 sont des propositions. Une
   tension de sortie n'est jamais raccordée directement à un GPIO tant que la
   carte, le module et le niveau maximal n'ont pas été vérifiés.

## Conséquences

**Positives**
- Les messages `src=real` ne fabriquent ni pression, ni lux photométriques, ni
  pluie en mm, ni concentration de gaz.
- Les producteurs v1 existants restent compatibles : les nouveaux champs
  sont facultatifs et `measurements` tolère déjà les extensions.
- I2 peut être construit à partir du matériel connu sans renoncer aux
  incréments Open-Meteo, ML, alertes, interface et exploitation.

**Négatives**
- Les fonctions ML dépendant de pression mesurée et les règles d'alerte
  `rain_probable` fondées sur ΔP sont indisponibles en réel tant qu'un
  baromètre n'est pas installé.
- La mesure DHT11 est moins précise que la cible initiale et ne démontre pas à
  elle seule les critères métrologiques du projet.
- AO/DO du MH-RD, la LDR et les sorties DHT11/modules doivent être contrôlées
  sur les composants exacts avant câblage.

## Versionnement du contrat

Cette évolution n'est pas une modification incompatible de v1 : aucun champ
obligatoire ni champ existant n'est supprimé ou réinterprété, les ajouts sont
optionnels et expressément distingués par nom/unité. `rain_mm` conserve sa
sémantique de cumul calibré et `lux` ne doit pas recevoir un ADC converti de
façon empirique. Une évolution qui retire/renomme `lux`, change l'identité,
modifie des champs requis ou introduit une sémantique incompatible nécessitera
`schema_version: 2`, un schéma `telemetry-v2` et un ADR de migration avant gel.
Les mesures de gaz et leur unité attendent l'identification ; leur contrat sera
spécifié explicitement avant leur première publication. En attendant,
`measurements` ne définit aucun champ de gaz et le simulateur n'invente pas de
mesure générique pour ce canal.

## Alternatives écartées

| Alternative | Raison |
|---|---|
| Continuer à spécifier DHT22/BMP280 comme matériel réel | Ce matériel n'est pas dans l'inventaire confirmé |
| Convertir l'ADC LDR en lux par formule arbitraire | Une LDR n'a pas de conversion universelle ni de calibration photométrique |
| Interpréter MH-RD AO comme mm ou intensité de pluie | Le module détecte l'eau sur une plaque conductrice, sans pluviométrie calibrée |
| Supposer un modèle MQ pour le capteur gaz | Aucune référence ni fiche technique n'a été fournie |
| Remplacer en silence le contrat v1 | Le changement pourrait changer la sémantique des consommateurs ; l'option incompatible impose v2 |

## Révision

Réviser après photographie/relevé des références exactes, vérification des
niveaux électriques, essai métrologique comparatif et éventuelle acquisition
d'un baromètre, d'un capteur gaz identifié ou d'un luxmètre de référence.
