# ADR-0006 — Prévision sur deltas, Gradient Boosting, baselines d'abord

**Statut :** Accepté · **Date :** 2026-12-10 · **Drivers :** QA-5, QA-7

## Contexte

Objectif : prévoir T et P à +1, +2, +3 h et estimer un risque de pluie, avec
au plus quelques semaines de données, un seul poste de travail et 3 jours de
développement. Les séries météo sont fortement autocorrélées : prédire la
valeur absolue revient souvent à recopier la dernière valeur.

## Décision

1. **Cible = delta** : `ΔT(h) = T(t+h) − T(t)`, idem pour P. Le modèle apprend
   la *dynamique*, pas le niveau ; les données peuvent être standardisées sans
   perdre l'échelle.
2. **Features** : lags (1, 3, 6, 12 pas), moyennes/écarts-types/ pentes sur
   30/60/180 min, tendance de pression ΔP3h, point de rosée et écart
   `T − Td`, heure encodée en sin/cos, prévision externe au même instant,
   biais API↔local glissant.
3. **Modèles, dans l'ordre** : persistance (baseline obligatoire) → Ridge
   (interprétable) → `HistGradientBoostingRegressor` par horizon. Pour la
   pluie : `HistGradientBoostingClassifier` sur événement « pluie dans (t, t+3h] ».
4. **Validation temporelle** : découpage chronologique strict et *walk-forward*
   (entraîner sur le passé, valider sur le futur immédiat, glisser). Jamais de
   `train_test_split` aléatoire : il fuit l'information.
5. **Métriques** : MAE, RMSE, biais, **skill score vs persistance**
   (`1 − MAE_modèle/MAE_persistance`) par horizon et par cible ; pluie :
   précision, rappel, F1, Brier, PR-AUC.
6. **Pas de réseau de neurones en v1** : un LSTM sur 7 jours de données
   mémorise du bruit. Réévalué si > 6 semaines de mesures réelles.

## Conséquences

**Positives**
- La persistance fournit un point de comparaison honnête : un modèle qui ne la
  bat pas est déclaré inutile, pas « prometteur ».
- Les deltas réduisent la dérive saisonnière et rendent le modèle réutilisable.
- Les features physiques (tendance de pression, écart au point de rosée) sont
  directement interprétables en soutenance.
- `HistGradientBoosting` gère les valeurs manquantes et de petits jeux.

**Négatives**
- Neuf modèles à entraîner (3 cibles × 3 horizons) : artefacts et métadonnées à
  versionner proprement.
- Les deltas exigent un réassemblage à l'inférence (`valeur = dernière + delta`),
  donc un test dédié pour éviter une erreur d'unité.
- L'extrapolation au-delà de la plage observée reste limitée (pas de modèle
  physique) : c'est un choix assumé.

**Neutres**
- La graine aléatoire est fixée ; les artefacts portent un hash de dataset.

## Alternatives écartées

| Alternative | Raison |
|---|---|
| ARIMA/SARIMA | Correct pour la pression, mais passe mal les non-linéarités et les entrées exogènes (API externe) ; moins lisible qu'un gradient boosting avec features |
| LSTM/GRU | Volume de données insuffisant, temps d'entraînement et de mise au point disproportionnés |
| Régression polynomiale sur le temps | Ne capture pas les changements de régime (fronts) |
| Persistance seule | Ne répond pas à la question du projet : mesurer un gain |

## Révision

Si ≥ 6 semaines de mesures réelles et ≥ 95 % de couverture : tester un modèle
récurrent léger ou un modèle par régime météo, en conservant le protocole
walk-forward et le baseline. Le protocole, lui, ne change pas.
