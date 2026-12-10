# MOD-7 — Prévision locale (Machine Learning)

**Capacités :** CAP-06, CAP-12 · **Incrément :** I4 · **ADR :** 0006, 0008

## But

Prévoir la température et la pression à +1, +2 et +3 h, produire une
probabilité de pluie à 3 h, et **démontrer le gain** (ou l'absence de gain) par
rapport à la persistance, avec une méthode qui ne triche pas.

## Périmètre

**Inclus** : construction du jeu de données (fenêtres, deltas), baselines,
modèles, validation temporelle walk-forward, registry d'artefacts avec
métadonnées, service d'inférence, endpoint `/local/forecast`, calcul du biais
API↔local.

**Exclu** : réseaux récurrents (ADR-0006), apprentissage en ligne, prévision
au-delà de 3 h, assimilation de données.

## Jeu de données

| Élément | Règle |
|---|---|
| Unité | un échantillon par mesure valide (pas de `null` sur la cible) |
| Cible T | `ΔT(h) = T(t+h) − T(t)` pour h ∈ {1,2,3} (heures) |
| Cible P | `ΔP(h) = P_msl(t+h) − P_msl(t)` |
| Cible pluie | `y = 1` si une mesure `rain_detected=true` ou `rain_mm>0` apparaît dans `]t, t+3h]` |
| Exclusion | les échantillons dont `t+h` dépasse la fin de série ou contient un trou > 15 min |
| Split | chronologique : 70 % train, 15 % validation, 15 % test, plus walk-forward par blocs de 24 h |

## Features

| Famille | Features |
|---|---|
| Niveau courant | `T(t)`, `HR(t)`, `P(t)`, `lux(t)`, `rain_detected(t)` |
| Lags | 3, 6, 12, 30, 60 min (et 180 min pour P) |
| Fenêtres | moyenne, écart-type, pente (régression linéaire) sur 30/60/180 min |
| Physique | ΔP3h, ΔT1h, point de rosée, écart `T − Td`, `dP/dt` lissé |
| Cyclique | `sin/cos` de l'heure locale et du jour |
| Externe | prévision Open-Meteo au même instant, biais API↔local glissant (6 h) |

`Td` est calculé par la formule de Magnus ; l'écart `T − Td` est la feature la
plus interprétable pour la pluie (marge avant saturation).

## Modèles et protocole

1. **Baselines** : persistance (`Δ = 0`), moyenne mobile, Ridge.
2. **Principal** : `HistGradientBoostingRegressor` par (cible, horizon) ;
   `HistGradientBoostingClassifier` pour la pluie.
3. **Validation** : walk-forward — entraîner jusqu'à J, valider sur J+1,
   glisser, 5 fenêtres minimum ; rapporter moyenne et dispersion.
4. **Métriques** : MAE, RMSE, biais, skill score vs persistance (par horizon et
   par cible), et pour la pluie : précision, rappel, F1, Brier, PR-AUC,
   **délai médian d'alerte** (minutes avant la première pluie observée).
5. **Sélection** : un modèle n'est activé que si `MAE_modèle < MAE_persistance`
   sur la validation, à cet horizon, avec une marge ≥ 2 % ; sinon baseline
   conservée (et c'est un résultat, pas un échec).

## Artefacts et service

```
ml/models/artifacts/<version>/       # version = 20261230T0300-<hash>
  model_<target>_h<N>.joblib
  metadata.json                      # features, plages d'entraînement, src, métriques
```

`model_versions` (SQL) référence version, cible, horizon, `src`,
`metrics_json`, `artifact_path`, `active`.

Service d'inférence : charge l'artefact actif, construit les features à partir
des 6 dernières heures en base, prédit le delta, **réassemble** la valeur
absolue (`T(t) + ΔT`), borne à des plages physiques, et renvoie :

```json
{"target":"temperature_c","horizon_h":3,"value":6.4,
 "baseline":6.1,"mae_validation":0.8,"skill_score":0.18,
 "model_version":"20261230T0300-a1b2c3","src":"real","available":true}
```

Si données insuffisantes (`< ML_MIN_DAYS` jours, couverture
`< ML_MIN_COVERAGE`), l'API renvoie `available:false` avec `reason`
(`insufficient_data`, `no_active_model`, `stale_model`).

## Critères d'acceptation

```gherkin
Scénario: pas de fuite temporelle
  Étant donné un jeu de données trié
  Quand le dataset builder construit les fenêtres
  Alors la date maximale du train est strictement antérieure à la date
    minimale de la validation, pour chaque fold
  Et un test échoue si une feature contient une valeur de t+h

Scénario: réassemblage du delta
  Étant donné T(t) = 5.0 et un delta prédit de -0.4
  Quand le service produit la prévision à +3 h
  Alors la valeur retournée vaut 4.6 (±1e-6)

Scénario: refus honnête
  Étant donné 3 jours de données
  Quand j'appelle /api/v1/local/forecast
  Alors available vaut false et reason vaut "insufficient_data"

Scénario: comparaison baseline
  Étant donné un modèle entraîné
  Quand j'évalue la validation
  Alors le rapport contient MAE du modèle ET MAE de la persistance
  Et le skill score est calculé, pas estimé
```

## Tests requis

- Anti-fuite : vérification programmatique de l'ordre temporel des folds.
- Réassemblage : cas positif, négatif, bornes physiques.
- Dataset builder : trous, valeurs `null`, fin de série, `src` mélangés
  (refus d'entraîner sur un mélange sans le déclarer).
- Reproductibilité : même graine + même dataset ⇒ même MAE à 1e-6.
- Registry : modèle inactif non servi, modèle périmé signalé.

## Risques et questions ouvertes

- **Skill nul sur `real`** : c'est possible et acceptable si c'est documenté.
  La valeur du livrable est alors la méthode et l'analyse du biais régional.
- Entraîner sur `sim` puis servir sur `real` n'a pas de sens : le `src` du
  modèle doit correspondre à celui de l'inférence, sinon refus explicite.
- Les 3 cibles × 3 horizons = 9 modèles : garder une fonction factory unique
  plutôt que 9 scripts.
