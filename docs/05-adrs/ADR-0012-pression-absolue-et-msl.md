# ADR-0012 — Pression absolue au capteur, MSL calculée côté plateforme

**Statut :** Accepté · **Date :** 2026-12-10 · **Drivers :** QA-1, QA-5

## Contexte

Un BMP280 mesure la **pression absolue** au niveau du capteur. Open-Meteo
fournit la **pression au niveau de la mer** (MSL). À 300 m d'altitude, l'écart
est d'environ 35 hPa — bien plus grand que le signal météorologique utile
(±10 hPa). Comparer les deux séries sans conversion produit un biais constant
qui rendrait toute analyse et tout modèle absurdes.

## Décision

- Le firmware publie `pressure_hpa` = pression **absolue**, sans transformation :
  c'est la mesure brute du capteur, donc traçable et reproductible.
- La plateforme calcule `pressure_msl_hpa` à l'ingestion :
  `P_msl = P_abs / (1 − (0,0065 × h / 288,15))^5,255`, avec `h =
  STATION_ALTITUDE_M` issu de la configuration de la station.
- Le calcul est centralisé (`services/common/units.py`) et testé (au niveau de
  la mer, l'altitude nulle doit redonner la même valeur ; altitude connue →
  valeur attendue).
- L'API expose les deux champs ; le dashboard affiche la MSL par défaut et
  l'absolue dans la vue diagnostic.
- Les features ML de tendance utilisent la MSL (comparable, homogène) ; la
  tendance étant identique sur une courte durée, le choix ne crée pas
  d'incohérence.

## Conséquences

**Positives**
- Comparaison directe avec Open-Meteo.
- Le calcul est refait si l'altitude est corrigée : on peut recalculer
  l'historique sans redemander les données au capteur (`raw_json` conservé).
- Un déplacement de la station se traduit par un changement d'altitude, pas de
  code.

**Négatives**
- Une altitude fausse produit une MSL fausse : elle est donc une configuration
  obligatoire et validée au démarrage (erreur explicite si absente).
- Une mesure de capteur défaillant (300 hPa) doit être filtrée par plage avant
  conversion, sinon la MSL devient fantaisiste.

**Neutres**
- La formule barométrique est une approximation standard d'atmosphère ; elle
  introduit moins d'1 hPa d'erreur sur la plage visée.

## Alternatives écartées

| Alternative | Raison |
|---|---|
| Convertir dans le firmware | Duplique la logique, empêche la correction a posteriori, et fige l'altitude dans le binaire |
| Stocker uniquement la MSL | Perd la mesure brute ; impossible de recalculer ou de diagnostiquer le capteur |
| Stocker uniquement l'absolue | Rend toute comparaison externe fausse par construction |
| Utiliser la pression API comme référence pour le ML | Revient à prédire la prévision, pas l'observation locale |

## Révision

Si une station est mobile ou si l'altitude varie, stocker aussi la pression de
référence d'un capteur GPS et calculer la MSL à la volée par mesure.
