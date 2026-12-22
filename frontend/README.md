# Frontend — application web native

Interface de supervision en **HTML, CSS et JavaScript natifs** (modules ES),
sans framework, sans étape de build, sans dépendance CDN.

## Contraintes de conception

1. Le frontend **ne parle qu'à l'API FastAPI** en HTTP/JSON. Il n'ouvre jamais
   SQLite, ne se connecte jamais au broker MQTT et ne contient aucun secret.
2. Aucun framework (React, Vue, Svelte, Alpine…). Toute évolution en ce sens
   exige un ADR (voir `docs/05-adrs/ADR-0013-frontend-web-natif.md`).
3. Aucune bibliothèque de graphiques : les courbes sont du SVG généré
   (`src/js/charts.js`). Limite assumée : pas de zoom/pan en v1, la plage se
   choisit par requête API.
4. Une donnée manquante reste manquante (« — »), jamais `0` ni une valeur
   interpolée silencieusement.
5. La provenance `sim` / `real` est toujours visible et ne peut pas être
   masquée sur la vue temps réel (ADR-0008).
6. Le dashboard est servi localement par FastAPI, sans ressource CDN ni
   dépendance Internet pour le cœur ; les vues Open-Meteo/Telegram optionnelles
   affichent leur indisponibilité ou la dernière donnée connue avec son âge
   (ADR-0016).
7. Un `gas_adc_raw` éventuel n'est affiché que comme code ADC brut non calibré,
   jamais en ppm/concentration ; `rain_plate_adc`/`rain_detected` ne sont jamais
   affichés en mm.

## Structure cible

```
frontend/
├── index.html              point d'entrée unique (vue = section affichée)
├── src/
│   ├── css/
│   │   ├── tokens.css      couleurs, espacements, typographie
│   │   ├── layout.css      grille, en-tête, panneaux
│   │   └── components.css  cartes, badges, tableau, alertes
│   └── js/
│       ├── api.js          client HTTP : timeout, erreurs, typing implicite
│       ├── poll.js         rafraîchissement borné, pause si onglet inactif
│       ├── format.js       dates UTC→local, unités, arrondis, badges
│       ├── charts.js       SVG : lignes, aires, axes, superposition
│       └── views/
│           ├── realtime.js
│           ├── history.js
│           └── models.js
├── assets/                 icônes, favicon
└── test/                   tests Node (modules purs, fetch mocké)
```

`index.html` ne contient pas de logique métier : il monte les vues et délègue.

## Développement

| Mode | Commande | Origine |
|---|---|---|
| Principal (API + frontend) | `make api` → http://localhost:8000 | même origine, pas de CORS |
| Frontend seul | `make frontend-dev` → http://localhost:8080 | origine distincte, nécessite `CORS_ORIGINS` |

Dans les deux cas : pas de build, pas de `npm install`. Modifier un fichier puis
rafraîchir suffit.

## Tests

```bash
make test-js     # node --test frontend/test
```

Les modules `api.js`, `format.js` et `poll.js` sont écrits pour être testables
sans DOM (`fetch` injecté). Le rendu est vérifié par une checklist manuelle
documentée dans la spec M6, plus un test de fumée Playwright si l'outil est
disponible — jamais une dépendance obligatoire.
