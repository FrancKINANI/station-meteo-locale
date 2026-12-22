# MOD-6 — Frontend web natif

**Capacités :** CAP-04 · **Incrément :** I1 (coquille + 2 vues), I3
(comparaison), I4c (modèles), I5 (alertes/santé) ; phases révisées P8 et P9 ·
**ADR :** 0013, 0008, 0009, 0016

## But

Rendre l'état du site lisible en un coup d'œil : valeurs actuelles, tendances,
comparaison avec la météo régionale, prévision locale, alertes, santé — sans
jamais masquer la provenance ni l'âge des données. Le dashboard est servi
localement par FastAPI sur le poste portable Linux et reste utilisable sans
Internet ; seules les vues Open-Meteo et la notification Telegram dépendent
d'Internet (ADR-0016) et affichent leur indisponibilité sans bloquer le reste.

## Périmètre

**Inclus** : application statique (`index.html` + modules ES), client HTTP,
trois vues, graphiques SVG, gestion des états (chargement, vide, erreur), badges
de provenance, panneau santé/alertes, tests des modules purs.

**Exclu** : framework, bundler, TypeScript, authentification, édition de
configuration, cartes géographiques, accès direct à la base ou au broker.

## Structure de fichiers

```
frontend/
├── index.html              coquille, en-tête, navigation, conteneurs de vues
├── src/
│   ├── css/
│   │   ├── tokens.css      variables (couleurs sémantiques, espacements)
│   │   ├── layout.css      grille, en-tête, panneaux
│   │   └── components.css  cartes, badges, tableaux, alertes, squelettes
│   └── js/
│       ├── api.js          fetch + timeout + normalisation d'erreurs
│       ├── poll.js         timer unique, pause onglet inactif, backoff
│       ├── format.js       UTC→local, unités, arrondis, libellés
│       ├── charts.js       SVG : ligne, aire, axes, superposition, légende
│       └── views/
│           ├── realtime.js
│           ├── history.js
│           └── models.js
├── assets/                 favicon, icônes SVG
└── test/                   node --test (api, format, poll)
```

## Vues

### 1. Temps réel

| Élément | Route | Règle |
|---|---|---|
| Cartes température / HR | `/api/v1/observations/latest` | DHT11, résolution et provenance affichées dans l'aide contextuelle |
| Pression | `/api/v1/observations/latest` | actuellement indisponible, afficher « capteur absent » ; aucune valeur issue d'Open-Meteo en carte observation locale |
| Lumière | `/api/v1/observations/latest` | afficher ADC brut ou indice relatif clairement nommé ; `lux` uniquement après calibration photométrique |
| État MH-RD | `rain_detected`, `rain_plate_adc` | « eau détectée sur la plaque » / « aucune détection » ; afficher la polarité/seuil comme à vérifier si non qualifiés ; ne jamais afficher mm |
| Gaz MQ-135 | `gas_adc_raw`, `sensor_health.gas` | si `pending_identification`/`disabled` : « référence à identifier » sans valeur ; sinon afficher uniquement le code ADC brut « gaz (ADC brut, non calibré) », jamais ppm, indice ou seuil |
| Fraîcheur | `age_s` | vert < 120 s, orange < 600 s, rouge + « hors ligne » au-delà |
| Tendance 3 h | `/api/v1/observations?agg=5m` | flèche + delta chiffré, ou « tendance indisponible » |
| Sparklines 6 h | idem | une par grandeur, axe en heure locale |
| Bandeau alertes | `/api/v1/alerts?state=active` | niveau, heure, justification repliable |
| Badge provenance | `src` | permanent, non désactivable sur cette vue |

### 2. Historique & comparaison

- Sélecteur 1 h / 6 h / 24 h / 7 j ; filtre `real` / `sim` / tous.
- Courbes : température + humidité (double axe), pression et luminosité si
  disponibles (unités et sémantique explicites) ; pluie en
  événements (barres), pas en courbe continue (une détection n'est pas une
  intensité).
- Superposition mesure ↔ Open-Meteo via `/api/v1/comparison`, avec le **biais
  affiché en chiffre** et l'âge de la prévision ; si Internet/Open-Meteo est
  indisponible, afficher la dernière prévision avec son âge ou « comparaison
  externe indisponible (hors ligne) », sans erreur de page.
- Gaz : courbe/tableau du seul `gas_adc_raw` en code ADC brut clairement
  étiqueté non calibré, uniquement s'il est présent ; aucune conversion en
  concentration.
- Tableau : min, max, moyenne, couverture, nombre de trous.
- Export CSV de la sélection courante (généré côté client depuis le JSON, pas
  une route serveur supplémentaire).

### 3. Modèles & alertes

- Prévision locale +1/+2/+3 h (T ; P seulement si un baromètre est disponible),
  avec MAE de validation, **skill score vs
  persistance**, version et provenance du modèle (`train_src`, période).
- `available:false` ⇒ raison affichée (`insufficient_data`, `no_active_model`,
  `stale_model`, `src_mismatch`), jamais une valeur inventée.
- Probabilité de pluie + règles déclenchées (depuis `evidence_json`).
- Historique des alertes : état, acquittement, preuve.
- Panneau santé : broker, base, âge de la dernière mesure, état des modèles
  (`/health`).

## Communication avec l'API

| Sujet | Règle |
|---|---|
| Origine | même origine en mode nominal (servi par FastAPI) |
| Timeout | 5 s par requête (`AbortController`) |
| Erreurs | 4xx/5xx et erreur réseau → objet `{kind, message, retryable}` |
| Rafraîchissement | 1 timer par vue, ≥ 5 s, pause si `document.hidden` |
| Arrêt | après 3 échecs consécutifs, polling suspendu + bandeau + bouton « réessayer » |
| Cache | aucun cache persistant ; le serveur fait foi |
| Format | JSON uniquement ; aucune donnée sensible dans les URL |

`api.js` expose des fonctions nommées par route (`getLatest`, `getSeries`,
`getComparison`, `getLocalForecast`, `getAlerts`, `ackAlert`, `getHealth`) —
pas de client générique « magic », pour garder les routes visibles à l'écran.

## États d'interface (obligatoires)

| État | Déclencheur | Rendu |
|---|---|---|
| Chargement initial | première requête | squelettes de cartes, pas de zéros |
| Actualisation | polling | valeurs conservées, indicateur discret |
| Vide | 200 avec série vide / 404 | message explicite + action proposée |
| Partiel | certaines grandeurs `null` | « — » par grandeur, pas de page d'erreur |
| API injoignable | réseau / 5xx | bandeau, dernière valeur avec horodatage |
| Hors ligne station | `age_s` > 600 | badge rouge, dernière valeur conservée |
| Cœur hors ligne / Internet absent | échec Open-Meteo ou Telegram | les vues locales (temps réel, historique, alertes persistées, santé) restent fonctionnelles ; les intégrations externes affichent dernière valeur + âge ou indisponibilité |
| Erreur de configuration | CORS refusé (mode 8080) | message dédié renvoyant à la doc |

## Graphiques (SVG natif)

- Dimensions calculées depuis le conteneur, redessin sur `resize` (debounce).
- Décimation à 2 000 points maximum côté client (min/max par pixel) : pas de
  perte visuelle, coût constant.
- Axe des temps en heure locale, infobulle/`<title>` en UTC pour les valeurs.
- Séries `sim` et `real` : styles distincts (couleur + motif), jamais une seule
  courbe continue mélangeant les deux.
- Accessibilité : `role="img"` + résumé textuel (`aria-label`) du min/max.

## Tests requis

| Type | Outil | Contenu |
|---|---|---|
| Modules purs | `node --test` | `format.js` (fuseaux, unités, `null`), `poll.js` (pause, backoff, arrêt après 3 échecs) |
| Client API | `node --test` + `fetch` mocké | 200, 404, 500, timeout, JSON invalide |
| Rendu | checklist manuelle documentée | 3 vues, états vide/erreur, badge provenance |
| Fumée (optionnel) | Playwright si installé | l'index charge, une valeur connue s'affiche |

Aucune dépendance frontend n'est ajoutée pour les tests : Node ≥ 20 avec
`node --test` suffit.

## Critères d'acceptation

```gherkin
Scénario: affichage temps réel
  Étant donné une mesure insérée il y a 10 s
  Quand j'ouvre la vue Temps réel
  Alors la valeur est affichée avec age_s < 30
  Et le badge de provenance correspond à src
  Et aucune requête réseau ne part vers un port différent de l'API

Scénario: station hors ligne
  Étant donné aucune mesure depuis 10 minutes
  Alors la fraîcheur est rouge et le libellé indique "hors ligne"
  Et la dernière valeur reste visible avec son horodatage

Scénario: API indisponible
  Étant donné le serveur API arrêté
  Quand la vue tente une actualisation
  Alors un bandeau "API injoignable" apparaît
  Et le polling s'arrête après 3 échecs
  Et aucune exception non gérée n'apparaît en console

Scénario: absence de prévision locale
  Étant donné aucun modèle actif
  Quand j'ouvre la vue Modèles
  Alors un message explique l'indisponibilité et la condition d'apparition
  Et aucune valeur numérique n'est affichée pour la prévision

Scénario: provenance explicite
  Étant donné des données src=sim et src=real sur la même plage
  Quand j'affiche l'historique avec le filtre "tous"
  Alors les deux séries sont visuellement distinguables
  Et la légende nomme la provenance de chacune
```

## Risques et questions ouvertes

- **Pas de framework = pas de réactivité automatique.** Mitigation : une seule
  fonction `render()` par vue, appelée après chaque mise à jour ; revue
  systématique des champs périmés.
- Le SVG maison n'offrira pas le zoom/pan : si la démonstration l'exige, la
  réponse est une plage API plus fine, pas une bibliothèque.
- Aucune ressource CDN externe n'est chargée : polices, styles, scripts et
  graphiques sont servis localement pour que le dashboard fonctionne sans
  Internet.
- L'accès depuis un autre appareil du réseau n'est pas authentifié (réseau de
  confiance, ADR-0009) : à annoncer, pas à masquer, et ne jamais exposer l'API
  hors du réseau local/hotspot.
- `fetch` vers `:8080` sans `CORS_ORIGINS` échoue avec un message navigateur peu
  clair : le README doit documenter ce cas en premier.
