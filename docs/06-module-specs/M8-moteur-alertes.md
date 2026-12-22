# MOD-8 — Moteur d'alertes

**Capacités :** CAP-07, CAP-11 · **Incrément :** I5 ; phase révisée P9 ·
**ADR :** 0010, 0016, 0017

## But

Transformer des observations et des prévisions en **un petit nombre d'alertes
justifiées**, sans harceler l'utilisateur ni rater un événement. Le moteur
tourne sur le poste portable Linux local ; les alertes sont persistées et
visibles dans l'interface locale même sans Internet (ADR-0016). La notification
Telegram est optionnelle et dépendante d'Internet.

## Périmètre

**Inclus** : évaluation périodique des règles, machine à états persistée,
hystérésis, confirmation temporelle, cooldown, acquittement idempotent,
notification Telegram, journal des décisions.

**Exclu** : apprentissage des seuils (v2), alertes par SMS/mail, escalade
multi-niveaux.

## Règles

Seuils configurables (`ALERT_*` dans `.env`), valeurs par défaut entre
parenthèses.

| Type | Condition | Sévérité | Notes |
|---|---|---|---|
| `rain_imminent` | `rain_detected` (5 dernières min) **et** ΔP3h ≤ −0,5 hPa — uniquement si pression locale disponible | warning | eau déjà détectée sur la plaque, tendance confirmée |
| `rain_probable` | ΔP3h ≤ −1,5 hPa (−1,0 relâchement) **et** HR ≥ 85 % (80 %) **et** (T−Td) ≤ 2 °C (3 °C) — uniquement si pression locale disponible | warning | préventif, libellé « risque » |
| `heavy_rain` | cumul estimé > 2 mm/h — **uniquement** si un pluviomètre calibré fournit `rain_mm` ; sinon règle désactivée | critical | si capteur analogique non calibré, ne pas l'activer |
| `sensor_fault` | aucune mesure valide depuis 15 min, ou `sensor_status=error` | info | couvre aussi l'arrêt de la station |
| `external_rain` | probabilité Open-Meteo ≥ 60 % dans 3 h | info (affichage) | jamais notifié seul ; optionnel, dépendant d'Internet |

Hystérésis : la valeur entre parenthèses est le seuil de relâchement (la
condition doit devenir franchement fausse pour s'éteindre).

**Sémantique des signaux de pluie** (à ne pas confondre) :

**État de l'inventaire :** aucun baromètre local n'est identifié. En
conséquence, `rain_imminent` combinant le module de pluie et ΔP,
`rain_probable` et `heavy_rain` sont inactives sur les observations `real` de
la configuration actuelle. `rain_detected` peut uniquement déclencher un
événement informatif « eau détectée sur la plaque » après vérification de la
polarité et du seuil du module de pluie. Les règles complètes restent conçues
pour une configuration future équipée ; elles ne sont pas déclarées
implémentées. Le MQ-135 ne fournit au mieux qu'un `gas_adc_raw` brut non
calibré : aucune règle d'alerte de qualité d'air ou de seuil gaz n'est définie
(ADR-0017).

| Signal | Signification | Usage autorisé |
|---|---|---|
| `rain_detected` | eau présente sur la surface du capteur | déclencher `rain_imminent`, jamais un cumul |
| `rain_mm` | hauteur mesurée par un pluviomètre **calibré** | `heavy_rain` uniquement |
| `ΔP3h` + HR + `T−Td` | conditions favorables à la condensation | `rain_probable`, avec libellé « risque » |
| probabilité Open-Meteo | prévision régionale | corroboration affichée, jamais alerte seule |

Une seule pression ne « prévoit » pas la pluie : la classification est une
estimation expérimentale combinant plusieurs signaux, évaluée sur événements
annotés (précision/rappel), pas une vérité météorologique.

## Machine à états

```
         règle vraie ≥ 10 min              règle fausse ≥ 30 min
OK ───────────────────────────────► ACTIVE ───────────────────────► RESOLVED
 ▲                                    │  │
 │                                    │  └─(acquittement)─► reste ACTIVE,
 │                                    │                    notifications suspendues
 └────────── nouvelle alerte (cooldown écoulé) ──────────────────────┘
```

- État persisté en base : un redémarrage ne réémet pas une alerte active.
- `key = "{station_id}:{type}"` ; unicité `(key, raised_at)`.
- Cooldown 60 min par `key` : pas de nouvelle notification tant que la fenêtre
  court, même si l'état oscille.
- `evidence_json` obligatoire : valeurs, seuils, fenêtre d'observation,
  version des règles.

## Interfaces

| Sens | Élément | Détail |
|---|---|---|
| Entrée | `observations` (fenêtre 6 h) | moyennes, deltas calculés par le moteur |
| Entrée | `local_forecasts` (probabilité pluie) | utilisée comme corroboration |
| Sortie | table `alerts` | création/transition |
| Sortie | Telegram `sendMessage` | optionnel, dépendant d'Internet ; texte court + justification + lien vers l'interface locale ; échec sans impact sur l'alerte persistée |
| Sortie | logs | une ligne par évaluation de règle en cas de changement d'état |
| API | `GET /alerts`, `POST /alerts/{id}/ack` | lecture + acquittement |

Message type :

```
⚠️ Risque de pluie — Station locale (warning)
Tendance : pression -2,1 hPa / 3 h · HR 91 % · T-Td 1,4 °C
Émise à 14:32 UTC · Confirmation 10 min · Preuve #1284
```

## Erreurs et dégradations

| Cas | Réaction |
|---|---|
| Telegram indisponible / Internet absent | alerte persistée, `notify_status=failed` ou `notify_status=disabled`, retry borné si configuré ; visible dans l'interface locale quoi qu'il arrive |
| Données manquantes | règles neutralisées sauf `sensor_fault` (c'est son rôle) |
| Prévision locale absente | règles purement physiques appliquées ; pas de blocage |
| Redémarrage pendant PENDING | l'état repart de zéro (acceptable) ou est restauré si persisté — test dédié |
| Double évaluation concurrente | verrou en base / un seul processus évaluateur |

## Critères d'acceptation

```gherkin
Scénario: front de pluie
  Étant donné une série simulée avec chute de pression de 8 hPa en 6 h
    et HR montant à 92 %
  Quand le moteur évalue la fenêtre
  Alors une seule alerte rain_probable passe à ACTIVE
  Et evidence_json contient la valeur de ΔP3h et de T-Td
  Et aucune seconde notification n'est émise dans les 60 min

Scénario: anti-faux-positif
  Étant donné 60 min de conditions stables
  Quand le moteur évalue chaque minute
  Alors aucune alerte n'est créée

Scénario: capteur muet
  Étant donné aucune mesure depuis 16 min
  Alors une alerte sensor_fault (info) est créée

Scénario: acquittement
  Étant donné une alerte ACTIVE
  Quand j'appelle POST /alerts/{id}/ack deux fois
  Alors la réponse est 204 les deux fois
  Et aucune nouvelle notification n'est envoyée pendant la validité de l'alerte
```

## Tests requis

- Règles pures (fonctions sans effet de bord, horloge injectée) : chaque règle
  vraie/fausse, chaque seuil d'hystérésis.
- Machine à états : toutes les transitions, y compris redémarrage et double
  acquittement.
- Scénarios de bout en bout sur données simulées : `rain_front` (1 alerte),
  `stable` (0 alerte), `sensor_dropout` (1 alerte info).
- Notification : client Telegram mocké, vérification du contenu et du retry.

## Risques et questions ouvertes

- Les 10 min de confirmation sont un compromis délai/bruit ; à réévaluer avec
  les données réelles du scénario `rain_front`.
- `rain_mm` issue d'un capteur à bascule n'est pas une intensité fiable : ne
  pas construire `heavy_rain` dessus sans calibration (CAP-11).
- Les règles `rain_imminent` et `rain_probable` restent bloquées tant qu'aucun
  baromètre local n'est installé ; ne pas les simuler en `real`.
- Le libellé doit distinguer « pluie détectée » et « risque de pluie » : une
  alerte qui ment sur son niveau détruit la confiance plus qu'elle n'aide.
