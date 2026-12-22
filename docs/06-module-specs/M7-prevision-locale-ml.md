# MOD-7 — Prévision locale (Machine Learning)

**Capacités :** CAP-06, CAP-12 · **Incrément :** I4a (dataset + baseline),
I4b (Ridge), I4c (GBM + service) ; phase révisée P9 · **ADR :** 0006, 0008,
0016, 0017

## But

Prévoir la température et la pression à +1, +2 et +3 h, estimer un risque de
pluie à 3 h, et **démontrer le gain — ou l'absence de gain —** par rapport à
une méthode triviale, avec un protocole qui ne triche pas. L'entraînement et
l'inférence tournent sur le poste portable Linux local (ADR-0016) et ne
requièrent pas Internet ; la prévision Open-Meteo utilisée comme feature est
optionnelle et doit être omise proprement hors ligne.

## Principe : progression mesurée, pas escalade

On ne remplace un modèle que si le suivant le bat sur un jeu **chronologiquement
séparé**. Une baseline n'est pas un pis-aller : c'est l'instrument de mesure qui
donne un sens à « MAE = 0,8 °C ».

| Palier | Modèle | Statut |
|---|---|---|
| 1 | **Persistance** : `x̂(t+h) = x(t)` | obligatoire, référence |
| 2 | **Ridge** sur deltas et tendances récentes | première comparaison |
| 3 | **HistGradientBoosting** par cible × horizon | si justifié par les données |

Seuil de remplacement : `MAE_palier_n < 0,98 × MAE_palier_(n−1)` sur le test
chronologique, à l'horizon concerné. Sinon, le palier est documenté comme non
concluant et le précédent reste servi.

Deux seuils différents, à ne pas confondre : **2 %** est le critère de
*sélection* entre paliers (un gain réel mais modeste suffit à retenir un
modèle) ; **15–20 %** (document 1, O4/V5) est la cible de *réussite* du projet.
Un modèle peut donc être retenu et la cible de gain manquée — le rapport doit
dire les deux.

## Périmètre

**Inclus** : dataset builder, baselines, Ridge, GBM, validation walk-forward,
registry d'artefacts avec provenance, service d'inférence, endpoint, calcul du
biais API↔local.

**Exclu** : réseaux récurrents (ADR-0006, réévaluable), apprentissage en ligne,
prévision > 3 h, assimilation de données, réglage fin des hyperparamètres au-delà
d'une recherche simple.

**Disponibilité matérielle.** La pression locale est indisponible dans
l'inventaire actuel : les cibles/features basées sur `pressure_hpa` ou
`pressure_msl_hpa` restent spécifiées mais sont suspendues pour `src=real`
jusqu'à l'installation d'un baromètre. Ne pas combler ces trous avec
Open-Meteo : cette source est une prévision régionale séparée. T/HR sont
disponibles via DHT11 sous ses limites métrologiques. LDR brute/relative et
le module de pluie sont des signaux facultatifs ; un signal de plaque ne
constitue pas une observation de quantité de pluie. Le MQ-135 n'expose qu'un
`gas_adc_raw` brut éventuel, sans calibration : il n'est ni cible ni feature
de prévision tant qu'aucune relation physique documentée n'existe. Chaque
target/modèle est évalué seulement sur les observations non nulles avec
provenance homogène (`real` ou `sim`).

## Trois problèmes distincts

| Problème | Type | Cible | Métriques principales |
|---|---|---|---|
| Température | régression sur delta | `ΔT(h) = T(t+h) − T(t)` | MAE, RMSE, biais, skill score |
| Pression | régression sur delta | `ΔP(h) = P_msl(t+h) − P_msl(t)` | idem |
| Pluie | classification binaire à 3 h | pluie dans `]t, t+3h]` | précision, rappel, F1, Brier, PR-AUC, délai d'alerte |

Aucune moyenne inter-problèmes : un bon score de température ne doit pas
masquer un mauvais classifieur de pluie.

## Jeu de données

| Élément | Règle |
|---|---|
| Unité | un échantillon par mesure valide (pas de `null` sur la cible) |
| Horizons | 1, 2, 3 h (paramétrables) |
| Exclusion | échantillon dont `t+h` dépasse la fin de série, ou fenêtre contenant un trou > 15 min |
| Split | chronologique strict : 70 % train, 15 % validation, 15 % test, **et** walk-forward par blocs de 24 h (≥ 5 folds) |
| Provenance | `src` conservé par échantillon ; aucun mélange `real`/`sim` sans le déclarer explicitement |

## Features

| Famille | Features |
|---|---|
| Niveau courant | `T(t)`, `HR(t)` ; pression, `light_relative` et `rain_detected` uniquement si disponibles et qualifiés ; jamais `lux` depuis ADC brut |
| Lags | 3, 6, 12, 30, 60 min (180 min pour P) |
| Fenêtres | moyenne, écart-type, pente (régression linéaire) sur 30/60/180 min |
| Physique | ΔP3h, ΔT1h, point de rosée, écart `T − Td`, `dP/dt` lissé |
| Cyclique | `sin/cos` de l'heure locale |
| Externe | prévision Open-Meteo au même instant si disponible (optionnel Internet, omise proprement sinon), biais API↔local glissant (6 h) |

`Td` par la formule de Magnus ; `T − Td` est la feature la plus interprétable
pour la pluie (marge avant saturation). L'humidité relative seule est ambiguë :
elle dépend de la température.

## Protocole d'évaluation

1. Construire le dataset une fois, le figer (empreinte SHA-256 enregistrée).
2. Évaluer chaque palier sur les **mêmes** folds, sans réentraîner sur le test.
3. Rapporter par cible et par horizon : MAE, RMSE, biais, skill score
   (`1 − MAE_modèle / MAE_persistance`), écart-type entre folds.
4. Pour la pluie : précision, rappel, F1, Brier, PR-AUC et délai médian entre
   l'alerte et la première mesure de pluie.
5. Consigner le résultat négatif tel quel : « pas de gain sur ces données » est
   une conclusion recevable.

## Artefacts et registry

```
ml/models/artifacts/<version>/            # version = 20261230T0300-<hash>
  model_<target>_h<N>.joblib
  metadata.json
```

`metadata.json` contient au minimum : famille (`persistence|ridge|hgb`),
features, hyperparamètres, **`train_src` et `eval_src`**, périodes
d'entraînement et d'évaluation, empreinte du dataset, métriques par fold,
`skill_score`, date d'entraînement.

`model_versions` (SQL) reflète ces champs et désigne le modèle **actif** par
(cible, horizon, `src`). Les artefacts et métadonnées restent locaux sur le
poste portable ; aucun service cloud n'est requis pour l'entraînement ou
l'inférence.

## Service d'inférence

1. Charge l'artefact actif correspondant à (cible, horizon, `src`).
2. Construit les features depuis les 6 dernières heures en base.
3. Prédit le delta, puis réassemble : `valeur = dernière_valeur + delta`.
4. Borne à des plages physiques et refuse si l'entrée est insuffisante.
5. Répond :

```json
{"target":"temperature_c","horizon_h":3,"value":6.4,
 "baseline":6.1,"mae_validation":0.8,"skill_score":0.18,
 "model_family":"hgb","model_version":"20261230T0300-a1b2c3",
 "train_src":"real","eval_src":"real","available":true}
```

Refus explicites (`available:false`) : `insufficient_data` (< `ML_MIN_DAYS` ou
couverture < `ML_MIN_COVERAGE`), `no_active_model`, `stale_model` (artefact
plus vieux que 7 jours), `src_mismatch` (modèle `sim` demandé pour `real`).

## Critères d'acceptation

```gherkin
Scénario: baseline évaluée avant tout modèle
  Étant donné un dataset de 10 jours
  Quand je lance l'évaluation
  Alors un rapport contient les métriques de la persistance par cible et horizon
  Et aucune métrique de modèle avancé n'est présentée sans elle

Scénario: pas de fuite temporelle
  Étant donné un jeu trié
  Quand le dataset builder construit les fenêtres
  Alors la date maximale du train est strictement antérieure à la date minimale
    de la validation, pour chaque fold
  Et un test échoue si une feature contient une valeur de t+h

Scénario: réassemblage du delta
  Étant donné T(t) = 5.0 et un delta prédit de -0.4
  Quand le service produit la prévision à +3 h
  Alors la valeur retournée vaut 4.6 (±1e-6)

Scénario: refus honnête
  Étant donné 3 jours de données
  Quand j'appelle /api/v1/local/forecast
  Alors available vaut false et reason vaut "insufficient_data"

Scénario: provenance du modèle
  Étant donné un modèle entraîné sur src=sim
  Quand une mesure src=real est présente
  Alors le modèle sim n'est pas servi pour real
  Et reason vaut "src_mismatch"
```

## Tests requis

- Anti-fuite : ordre temporel des folds vérifié programmatiquement.
- Dataset builder : trous, `null`, fin de série, sources mélangées.
- Réassemblage : delta positif, négatif, bornes physiques.
- Reproductibilité : graine fixée ⇒ même MAE à 1e-6.
- Registry : modèle inactif non servi, modèle périmé signalé, `src` respecté.
- Comparaison : le rapport contient toujours la persistance à côté du modèle.

## Risques et questions ouvertes

- **Skill nul sur `real`** : possible et acceptable si documenté. La valeur du
  livrable est alors la méthode, la baseline et l'analyse du biais régional.
- Entraîner sur `sim` et servir sur `real` n'a aucune validité : interdit par
  `src_mismatch`.
- 9 modèles de régression + 1 classifieur : une fonction factory unique, pas
  neuf scripts.
- Les seuils de remplacement (2 %) sont un choix ; ils doivent être écrits dans
  le rapport pour que le lecteur puisse contester la décision.
