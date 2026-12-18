# ADR-0012 — Pression absolue si capteur présent, MSL conditionnelle

**Statut :** Accepté · **Date :** 2026-12-10 · **Drivers :** QA-1, QA-5

## Contexte

Un baromètre adapté mesure la **pression absolue** au niveau du capteur.
Open-Meteo fournit la **pression au niveau de la mer** (MSL). À 300 m, l'écart
est d'environ 35 hPa — bien plus grand que le signal météorologique utile
(±10 hPa). Comparer les deux séries sans conversion produit un biais constant
qui rendrait toute analyse et tout modèle absurdes.

## Décision

- Si un baromètre identifié et installé fournit une mesure valide, le firmware
  publie `pressure_hpa` = pression **absolue**, sans transformation.
- La plateforme ne calcule `pressure_msl_hpa` qu'à partir de cette mesure et
  d'une altitude configurée et connue :
  `P_msl = P_abs / (1 − (0,0065 × h / 288,15))^5,255`, avec `h =
  STATION_ALTITUDE_M` issu de la configuration de la station.
- **Inventaire actuel : aucun capteur de pression approprié n'est identifié.**
  `pressure_hpa` et `pressure_msl_hpa` restent donc nulles/absentes. La valeur
  Open-Meteo n'est jamais copiée dans une observation locale et les features
  locales ΔP sont indisponibles.
- Le calcul, lorsqu'il devient applicable, est centralisé
  (`services/common/units.py`) et testé (au niveau de
  la mer, l'altitude nulle doit redonner la même valeur ; altitude connue →
  valeur attendue).
- Lorsqu'un baromètre est présent, l'API expose les deux champs et le frontend
  affiche la MSL par défaut et l'absolue dans la vue diagnostic ; dans
  l'inventaire actuel sans baromètre, les deux champs restent absents et
  l'interface signale l'indisponibilité.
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
- Une altitude fausse produit une MSL fausse : elle est requise et validée
  uniquement lorsqu'un baromètre local est activé.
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
référence d'un capteur GPS et calculer la MSL à la volée par mesure. L'absence
actuelle de baromètre et la sémantique du contrat sont consignées dans
[ADR-0015](ADR-0015-materiel-reel-et-telemetrie.md).
