# ADR-0006 — Progression ML : persistance → Ridge → GBM, sur deltas

**Statut :** Accepté (révisé le 2026-12-12) · **Date initiale :** 2026-12-10 ·
**Drivers :** QA-5, QA-7

## Contexte

Objectif : prévoir T et P à +1, +2, +3 h et estimer un risque de pluie, avec
un historique dont la taille dépend de la disponibilité de la station (quelques
jours à quelques semaines), un seul poste de travail et peu de temps.

Les séries météo sont fortement autocorrélées : prédire la valeur absolue
revient souvent à recopier la dernière valeur. Un modèle complexe peut donc
obtenir une erreur faible **sans aucun apport** — et, sur peu de données,
surapprendre le bruit.

## Décision

### 1. Progression expérimentale obligatoire

| Étape | Modèle | Rôle |
|---|---|---|
| 1 | **Persistance** : `x̂(t+h) = x(t)` | baseline de référence, obligatoire |
| 2 | **Ridge** sur deltas et features temporelles | premier modèle, interprétable |
| 3 | **HistGradientBoosting** par cible × horizon | modèle avancé, **seulement si justifié** |

Chaque étape ne remplace la précédente que si elle la bat sur un jeu de test
**chronologiquement séparé**, avec une marge ≥ 2 % de MAE. Sinon, l'étape est
documentée comme non concluante et la précédente reste servie.

Une baseline n'est pas un renoncement : c'est l'instrument de mesure qui permet
de dire si un modèle avancé apporte quelque chose. Sans elle, « le modèle a une
MAE de 0,8 °C » ne veut rien dire.

### 2. Cible = delta

`ΔT(h) = T(t+h) − T(t)`, idem pour P. Le modèle apprend la *dynamique*, pas le
niveau ; les données sont standardisables sans perdre l'échelle, et la dérive
saisonnière pèse moins.

### 3. Features

Lags (1, 3, 6, 12 pas), moyennes/écarts-types/pentes sur 30/60/180 min,
tendance de pression ΔP3h, point de rosée et écart `T − Td`, heure encodée en
sin/cos, prévision externe au même instant, biais API↔local glissant.

### 4. Validation temporelle

Découpage chronologique strict et *walk-forward* (entraîner sur le passé,
valider sur le futur immédiat, glisser, ≥ 5 fenêtres). Jamais de
`train_test_split` aléatoire : il fuit l'information.

### 5. Trois problèmes distincts, trois évaluations

| Problème | Type | Métriques |
|---|---|---|
| Température | régression (delta) | MAE, RMSE, biais, skill score |
| Pression | régression (delta) | idem |
| Risque de pluie | classification binaire à 3 h | précision, rappel, F1, Brier, PR-AUC, délai d'alerte |

Aucune moyenne inter-problèmes n'est présentée : elle masquerait un échec
derrière un succès.

### 6. Provenance

`train_src` et `eval_src` sont enregistrés dans les métadonnées du modèle. Un
modèle entraîné sur `sim` ne peut pas être servi pour des données `real`, et
ses performances ne sont jamais présentées comme une validation terrain
(ADR-0008).

## Conséquences

**Positives**
- Le rapport peut affirmer « le modèle avancé apporte X % » ou « n'apporte rien,
  la persistance suffit » — les deux sont des résultats recevables.
- Ridge donne une référence interprétable (signe et poids des tendances).
- Les features physiques (tendance de pression, écart au point de rosée) sont
  défendables en soutenance.
- Le refus explicite d'un modèle non validé évite une fausse promesse.

**Négatives**
- Jusqu'à 9 modèles de régression (3 cibles × 3 horizons) + 1 classifieur :
  artefacts et métadonnées à versionner proprement.
- Les deltas exigent un réassemblage à l'inférence (`valeur = dernière + delta`),
  donc un test dédié.
- Le protocole walk-forward est plus coûteux à coder qu'un split unique.
- Sans données suffisantes, seul le pipeline est démontré — pas la performance.

**Neutres**
- Graine fixée ; chaque artefact porte l'empreinte du jeu d'entraînement.
- Le passage à un modèle plus lourd (récurrent) reste possible sans changer le
  protocole ni le baseline.

## Alternatives écartées

| Alternative | Raison |
|---|---|
| Modèle complexe d'emblée | Aucune référence pour mesurer l'apport ; risque de surapprentissage invisible |
| ARIMA/SARIMA | Correct pour la pression, gère mal les entrées exogènes et les non-linéarités ; moins lisible qu'un modèle à features |
| LSTM/GRU | Volume de données insuffisant, temps de mise au point disproportionné |
| Régression polynomiale sur le temps | Ne capture pas les changements de régime (fronts) |
| Persistance seule | Ne répond pas à la question du projet : mesurer un gain |

## Révision

Si le jeu de données dépasse ~6 semaines de mesures réelles avec ≥ 95 % de
couverture : tester un modèle par régime météo ou un récurrent léger, en
conservant le protocole walk-forward et les baselines. Le protocole ne change
pas ; c'est lui qui garantit la comparabilité des résultats.
