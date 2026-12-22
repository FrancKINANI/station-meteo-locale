# ADR-0017 — Brochage ESP32 retenu, canal gaz MQ-135 brut et vérifications électriques

**Statut :** Accepté · **Date :** 2026-12-21 · **Drivers :** QA-1, QA-5, QA-7

## Contexte

La documentation TP3 identifie un module de gaz **MQ-135** et une affectation
de travail des broches de l'ESP32 : DHT11, LDR, module de pluie et module de
gaz. L'inventaire physique et les niveaux électriques restent toutefois à
confirmer sur les composants exacts avant tout raccordement alimenté. Le
contrat `telemetry-v1` ne définissait aucun champ de gaz tant que le capteur et
sa sémantique n'étaient pas documentés.

Deux contradictions ou incertitudes doivent être conservées explicitement :

- la table de câblage TP3 indique un **LED sur GPIO26**, tandis que l'exemple de
  firmware utilise `LED_PIN 2` (**GPIO2**) : les deux valeurs sont documentées,
  aucune n'est choisie silencieusement ;
- le module MQ-135 est identifié par la documentation TP3, mais sa référence
  physique exacte, son alimentation, son préchauffage et la tension réelle de
  sa sortie AO restent à vérifier.

Contraintes électriques : les entrées ESP32 sont **3,3 V uniquement et ne sont
pas tolérantes au 5 V**. La sortie AO du MQ-135 doit passer par le **diviseur
de tension TP3** avant GPIO34 ; la LDR doit être montée en pont diviseur avec
une résistance fixe sur GPIO32, dans les limites ADC ; la polarité de la sortie
DO du capteur de pluie doit être vérifiée.

## Décision

1. **Affectation de travail retenue pour l'ESP32** (à vérifier physiquement et
   électriquement avant de la déclarer validée) :

   | Signal | Composant | GPIO de travail | Remarque |
   |---|---|---|---|
   | DATA | DHT11 | GPIO4 | Vérifier variante, alimentation et pull-up vers 3,3 V |
   | AO | Module gaz MQ-135 | GPIO34 via diviseur de tension TP3 | Entrée analogique ADC1 ; diviseur obligatoire ; jamais de 5 V direct |
   | DO | Module capteur de pluie | GPIO27 | Entrée numérique ; polarité eau/sèche à vérifier |
   | Point milieu | LDR + résistance fixe | GPIO32 (entrée analogique) | Pont diviseur obligatoire ; tension dans les limites ADC |
   | LED témoin | GPIO26 (table TP3) **ou** GPIO2 (`LED_PIN 2` dans l'exemple firmware) | Conflit documenté | Ne rien choisir avant vérification physique de la carte et du firmware d'exemple |

   Aucun autre actionneur n'est retenu dans l'implémentation actuelle.

2. **Vérification électrique préalable obligatoire.** Identifier la carte ESP32
   et les modules ; mesurer au multimètre l'alimentation et les sorties (DATA,
   AO, DO, point milieu LDR, LED) avant de les relier à l'ESP32 ; vérifier la
   masse commune de tous les signaux filaires ; amener tout niveau au-delà de
   3,3 V dans les limites ESP32 avec une adaptation calculée et re-testée
   (diviseur TP3 pour AO MQ-135, pont diviseur pour la LDR) ; ne jamais
   supposer qu'une mention commerciale « 3,3–5 V » protège les GPIO.

3. **Sémantique des mesures brutes.** Le module MQ-135 n'expose dans le contrat
   qu'un **code ADC brut optionnel `gas_adc_raw`** (entier 0–4095), sans unité
   et sans interprétation : jamais de concentration en ppm, de qualité d'air
   ou de seuil gaz tant que l'identité, l'alimentation, la courbe de réponse
   et une calibration ne sont pas établies. La LDR expose `light_adc_raw`
   (code brut) et, seulement après calibration locale documentée,
   `light_relative` ; `lux` reste null/absent jusqu'à calibration
   photométrique. Le module de pluie expose `rain_detected` et, si le câblage
   AO est vérifié, `rain_plate_adc` ; il ne mesure jamais des millimètres de
   pluie (`rain_mm` reste réservé à un pluviomètre calibré).

4. **Évolution additive de `telemetry-v1`.** Le champ optionnel `gas_adc_raw`
   est ajouté au schéma JSON, avec type nullable et plage 0–4095. Aucun champ
   obligatoire ni aucune sémantique existante n'est modifié ; la compatibilité
   des messages v1 est conservée. La colonne nullable correspondante est
   documentée dans le modèle cible ; sa migration SQLite sera appliquée avec
   la tâche de persistance dédiée (le schéma implémenté par T-002 reste la
   référence tant que cette migration n'est pas réalisée).

5. **Ordre d'implémentation.** La vérification matérielle/électrique et les
   tests individuels de chaque capteur précèdent le firmware ESP32 intégré, le
   réseau local, le broker, l'ingestion, la persistance, l'API, le dashboard
   puis l'analytique et les prévisions.

## Conséquences

**Positives**
- Le firmware et le contrat disposent d'une affectation et d'un canal brut
  explicites sans fabriquer de mesure calibrée.
- Le conflit LED et les incertitudes électriques sont visibles au lieu d'être
  masqués par un choix arbitraire.
- Les messages `src=real` restent honnêtes : gaz brut non calibré, lux null,
  pluie sans mm.

**Négatives**
- Aucune grandeur de gaz interprétée (ppm, indice) n'est disponible ; seules
  des valeurs ADC brutes pourront être publiées après vérification.
- Le brochage n'est pas encore une validation électrique : chaque montage doit
  être mesuré et consigné avant d'être déclaré opérationnel.
- La migration SQLite de `gas_adc_raw` reste à faire avant l'ingestion réelle
  de ce champ.

## Alternatives écartées

| Alternative | Raison |
|---|---|
| Choisir GPIO2 ou GPIO26 pour la LED sans vérification | La contradiction TP3/firmware doit être tranchée sur la carte réelle |
| Convertir l'ADC MQ-135 en ppm ou en indice de qualité d'air | Aucune calibration ni courbe de réponse validée ; ce serait une mesure inventée |
| Brancher AO du MQ-135 directement sur GPIO34 | Risque de dépassement 3,3 V selon l'alimentation du module ; diviseur TP3 obligatoire |
| Interpréter le capteur de pluie en millimètres | Un module à plaque/DO ne mesure pas un cumul pluviométrique |
| Ajouter un champ obligatoire au contrat v1 | Casserait la compatibilité des producteurs existants ; l'ajout optionnel suffit |

## Révision

Réviser après relevé photographique et mesures électriques des composants
exacts, résolution documentée du conflit LED, qualification du module MQ-135
et éventuelle calibration métrologique (lux, gaz, pluviomètre).
