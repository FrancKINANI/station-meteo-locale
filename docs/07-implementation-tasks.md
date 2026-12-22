# 7. Implementation Tasks

Backlog ordonné, exécutable par un agent de codage sans réinterprétation. Une
tâche = une unité de livraison testable, un commit (ou une petite série), et un
critère de vérification exécutable.

## 7.1 Mode d'emploi

**Ordre.** Les tâches se prennent selon les phases de l'ordre révisé (§7.2 :
P0 → P9), pas selon le seul ordre numérique des identifiants ; les dépendances
priment. Une tâche dont les dépendances ne sont pas vertes n'est pas commencée.
T-001 à T-003 (socle I0) sont déjà terminées.

**Une tâche non réalisée n'est jamais supprimée.** Elle reste ouverte et son
état figure dans le bilan (document 4, §4.6) : `non commencée`, `en cours`,
`bloquée`, `terminée`.

**Definition of Done d'une tâche** (quatre points, sans exception) :

1. Le code est écrit et exécutable ; aucun `TODO` sur le chemin nominal.
2. Les tests associés existent et passent (`make test`, `make test-js` si JS).
3. La commande de vérification de la carte est exécutée et sa sortie est copiée
   dans le journal de bord / message de commit.
4. Aucun secret, aucune donnée volumineuse, aucun artefact de build committé.

**Chaque tâche renvoie à sa spec de module** (document 6) : la carte liste
l'objectif, les dépendances, les fichiers, les étapes, les tests et la
vérification. Un écart avec la spec doit être signalé, pas improvisé.

**Conventions.** Code et identifiants en anglais ; commits
`<type>(<module>): <résumé>` ; un commit ne mélange pas deux modules.

**Interdits.** Modifier `contracts/telemetry-v1.schema.json` sans tâche dédiée
(et ADR si l'identité change). Entraîner ou servir un modèle sur un mélange
`real`/`sim` non déclaré. Ajouter une dépendance sans justification dans le
commit. Ajouter un framework frontend.

## 7.2 Vue d'ensemble

**Ordre d'exécution révisé (2026-12-21, ADR-0016/0017).** P0 vérification
matérielle/électrique → P1 tests capteurs individuels → P2 firmware ESP32
intégré → P3 Wi-Fi local → P4 broker MQTT local → P5 ingestion Python → P6
persistance SQLite → P7 API FastAPI → P8 dashboard → P9 analytique, détection
d'anomalies et prévisions. Les tâches de simulation (T-004/T-005) sont un
support optionnel ; Open-Meteo (T-017/T-018/T-019) et Telegram (T-028) sont des
intégrations optionnelles dépendant d'Internet.

| Phase | ID | Tâche | Module | Dépend de | Est. |
|---|---|---|---|---|---|
| P0 | T-035 | Vérification matérielle et électrique (carte, modules, tensions, brochage, LED) | MOD-1, M9 | — | 4 h |
| P1 | T-036 | Tests capteurs individuels (DHT11, LDR, pluie, MQ-135 brut) (terminé) | MOD-1 | T-035 | 6 h |
| P2 | T-013 | Architecture firmware modulaire + évolution additive telemetry-v1 + SIM_MODE (terminé) | MOD-1 | T-036 | 5 h |
| P2 | T-014 | Drivers réels DHT11, LDR, module de pluie, MQ-135 brut + NTP | MOD-1 | T-013, T-035, T-036 | 8 h |
| P2 | T-015 | Firmware : tampon NVS, reconnexion, LWT | MOD-1 | T-014 | 5 h |
| P2 | T-016 | Wokwi : diagramme + test de contrat | MOD-1 | T-013 | 3 h |
| P3 | T-037 | Réseau Wi-Fi local : routeur partagé et hotspot du poste | MOD-1, M9 | T-015 | 3 h |
| P4 | T-003 | Broker Mosquitto authentifié + test ACL (terminé) | MOD-9 | T-001 | 2 h |
| P4 | T-038 | Intégration broker MQTT local depuis l'ESP32 (LAN/hotspot, ACL) | MOD-1, M9 | T-037, T-003 | 3 h |
| P5 | T-006 | Validateur + unités (MSL, Td, UTC) | MOD-3, MOD-4 | T-002 | 5 h |
| P5 | T-007 | Worker d'ingestion (identité, flags, events) | MOD-3 | T-038, T-006 | 6 h |
| P6 | T-001 | Bootstrap dépôt, Makefile, outillage (terminé) | MOD-9 | — | 2 h |
| P6 | T-002 | Config typée + schéma SQL + init DB (terminé) | MOD-4, MOD-9 | T-001 | 4 h |
| P6 | T-008 | Repository : séries, agrégats, stats, migration `gas_adc_raw` | MOD-4 | T-002, T-006 | 5 h |
| P7 | T-009 | API lecture + `/health` + statique | MOD-5 | T-007, T-008 | 5 h |
| P8 | T-010 | Coquille frontend + client API + styles | MOD-6 | T-009 | 6 h |
| P8 | T-011 | Vue temps réel | MOD-6 | T-010 | 6 h |
| P8 | T-012 | Vue historique + graphiques SVG | MOD-6 | T-010, T-008 | 7 h |
| P9 | T-039 | Analytique et détection d'anomalies (stats, seuils, capteurs muets) | MOD-7, MOD-8 | T-008 | 5 h |
| P9 | T-020 | Dataset builder + features physiques | MOD-7 | T-008 | 8 h |
| P9 | T-021 | Baseline persistance + harnais walk-forward | MOD-7 | T-020 | 6 h |
| P9 | T-022 | Ridge + comparaison à la baseline | MOD-7 | T-021 | 5 h |
| P9 | T-023 | GBM + registry (si justifié) | MOD-7 | T-022 | 8 h |
| P9 | T-024 | Service d'inférence + endpoint | MOD-7 | T-023 | 5 h |
| P9 | T-025 | Vue modèles (frontend) | MOD-6 | T-024 | 5 h |
| P9 | T-026 | Règles d'alerte pures + tests | MOD-8 | T-007 | 5 h |
| P9 | T-027 | Machine à états persistée + cooldown | MOD-8 | T-026 | 5 h |
| P9 | T-028 | Notification Telegram optionnelle + acquittement | MOD-8 | T-027 | 4 h |
| P9 | T-029 | Scénarios bout-en-bout d'alerte | MOD-8 | T-028, T-005 | 4 h |
| P9 | T-030 | Panneau alertes + santé (frontend) | MOD-6 | T-028, T-010 | 4 h |
| support | T-004 | Générateur de séries + scénarios + CSV (optionnel) | MOD-2 | T-002 | 6 h |
| support | T-005 | Rejeu MQTT temps réel/accéléré (optionnel) | MOD-2 | T-003, T-004 | 3 h |
| optionnel Internet | T-017 | Connecteur Open-Meteo + scheduler | MOD-5 | T-009 | 5 h |
| optionnel Internet | T-018 | Endpoint comparaison + biais | MOD-5 | T-017 | 4 h |
| optionnel Internet | T-019 | Vue comparaison (frontend) | MOD-6 | T-018, T-012 | 5 h |
| consolidation | T-031 | Rate limit + CORS + revue secrets | MOD-9 | T-009 | 3 h |
| consolidation | T-032 | Tests E2E, lint, couverture | MOD-9 | tout | 5 h |
| consolidation | T-033 | Sauvegarde/restauration + procédure de déploiement poste local | MOD-9 | T-002 | 2 h |
| consolidation | T-034 | Documentation finale + figures + bilan d'état | MOD-9 | tout | 5 h |

Total ≈ 187 h (166 h de tâches antérieures + 21 h pour T-035 à T-039). Repère :
15 jours ouvrés ≈ 105 h de travail effectif. L'écart n'est pas un problème de
planification à corriger en supprimant des tâches : il indique **où l'on
s'arrêtera probablement** (analytique/baseline au minimum). Le bilan d'état
(§4.6 du document 4) dira exactement où.

## 7.3 Cartes détaillées — I0/I1 et phases révisées P0–P9

### T-001 — Bootstrap dépôt, Makefile, outillage

**Spec.** M9 · **Objectif.** Un dépôt qui s'installe et dont les commandes de
base répondent.

**Fichiers.** `pyproject.toml`, `.env.example`, `.gitignore`, `Makefile`,
`tests/conftest.py`.

**Étapes.**
1. Vérifier que `pyproject.toml`, `.env.example`, `Makefile` correspondent aux
   specs (aucune dépendance frontend Python).
2. `conftest.py` : fixtures `tmp_env` (environnement isolé) et `tmp_db`
   (SQLite dans `tmp_path`).
3. `tests/test_smoke.py` : importe `services.common`, charge la config d'exemple.
4. Vérifier `make backup`/`make clean` qui échouent proprement sans base.

**Vérification.**
```bash
uv sync --extra dev && cp -n .env.example .env && make test
```

---

### T-002 — Config typée + schéma SQL + init DB

**Spec.** M4, M9 · **Objectif.** Configuration validée, base créée de façon
idempotente, identité de message respectée.

**Fichiers.** `services/common/{config,db,models}.py`,
`services/common/schema.sql`, `tests/test_db.py`.

**Étapes.**
1. `Settings(BaseSettings)` : champs du `.env.example`, validateurs (altitude
   > 0, lat/lon bornés, `STATION_TZ` via `zoneinfo`, `CORS_ORIGINS` découpé en
   liste).
2. `schema.sql` : DDL du document 3 §3.6.4 — `UNIQUE (station_id, boot_id, seq)`,
   index `(station_id, ts_utc)` et `(src, ts_utc)`, `PRAGMA journal_mode=WAL`,
   `busy_timeout=5000`, `foreign_keys=ON`. (T-002 a été livré avant ADR-0017 :
   la migration additive `gas_adc_raw` est portée par T-008.)
3. `db.init()` : crée `data/`, exécute le DDL (`CREATE TABLE IF NOT EXISTS`),
   insère la station depuis la config (`INSERT OR IGNORE`).
4. CLI `init` et `backup <path>`.
5. Tests : double init, contraintes, deux lignes à même `ts_utc` acceptées,
   identité dupliquée refusée.

**Vérification.**
```bash
make db && sqlite3 data/meteo.db ".tables" && make db && make test -k db
```

---

### T-003 — Broker Mosquitto authentifié + test ACL

**Spec.** M9, ADR-0009 · **Objectif.** Refus de l'anonyme, séparation des droits.

**Fichiers.** `deploy/mosquitto/{mosquitto.conf,acl}` (fournis),
`tests/test_broker_manual.md`.

**Étapes.** Documenter `make passwd` (comptes `station`, `platform`) ; vérifier
le refus anonyme, l'écriture autorisée sur son propre topic, le refus croisé,
puis consigner commandes et sorties.

**Vérification.**
```bash
make passwd   # ou STATION_PW=... PLATFORM_PW=... make passwd
make up
mosquitto_pub -h localhost -t meteo/x/measurements -m '{}'        # refus attendu
mosquitto_pub -h localhost -u station -P "$STATION_PW" \
  -t meteo/st-meteo-01/measurements -m '{}'                        # accepté ;
  # le refus croisé se prouve côté abonné (voir tests/test_broker_manual.md)
```

---

### T-004 — Générateur de séries (support optionnel)

**Spec.** M2 · **Objectif.** Données plausibles, déterministes, sur disque.

**Fichiers.** `sim/{generator,scenarios}.py`, `sim/__main__.py`,
`tests/test_sim.py`.

**Étapes.**
1. Cinq scénarios (`stable`, `clear_night`, `rain_front`, `heat_wave`,
   `sensor_dropout`) avec durées, offsets et fronts.
2. `generate(scenario, start, days, seed) -> DataFrame` (colonnes du contrat,
   `src="sim"`), modèle diurne + AR(1) + fronts, cohérence
   pluie↔HR↔pression↔indice lumineux relatif ; ne pas générer de lux présentés
   comme calibrés.
3. CLI `python -m sim generate --scenario rain_front --days 21 --seed 42`.
4. Tests : déterminisme, bornes, corrélations minimales.

**Vérification.**
```bash
uv run python -m sim generate --scenario rain_front --days 21 --seed 42
uv run pytest tests/test_sim.py -v
```

---

### T-005 — Rejeu MQTT (deux modes de temps)

**Spec.** M2 · **Objectif.** Publier un CSV au rythme réel ou accéléré, avec une
identité cohérente.

**Fichiers.** `sim/replay.py`, `tests/test_replay.py`.

**Étapes.**
1. Chaque message reçoit un `boot_id` unique par exécution et des `seq`
   croissants ; validation du schéma **avant** publication.
2. `--speed` est un facteur d'accélération du temps réel (1 = temps réel,
   60 = démonstration 60×) ; `--speed 43200` (défaut de `make sim`) publie
   21 jours en ≈ 42 s ; `ts_utc` = horodatage d'origine du scénario dans tous
   les cas.
3. Publication par lots (200 messages, pause), `--station-id sim-01` par défaut.
4. Tests avec faux client paho : ordre, identité, conformité, comptage.

**Vérification.**
```bash
make up && make sim && mosquitto_sub -u platform -P "$PLATFORM_PW" -t 'meteo/#' -C 3 -v
```

---

### T-006 — Validateur + unités

**Spec.** M3, M4 · **Objectif.** Une fonction pure : message brut → ligne de base
ou rejet motivé.

**Fichiers.** `services/common/{contract,units}.py`, `tests/test_contract.py`,
`tests/test_units.py`.

**Étapes.**
1. Charger le schéma depuis la racine du dépôt (pas depuis le cwd).
2. `validate(raw) -> Result[Message, Rejection]` : taille, JSON,
   `schema_version`, schéma (dont `boot_id`/`seq`), `station_id`, plages
   (flag, pas rejet), écart d'horloge (flag) ; `gas_adc_raw` seulement entier
   0–4095 nullable, conservé brut sans conversion.
3. `pressure_to_msl` uniquement si une mesure absolue est présente, `dew_point`, normalisation LDR brute→indice relatif après calibration, `to_utc`.
4. Tests : chaque code de rejet, MSL (identité à 0 m ; 300 m → ±0,5),
   point de rosée aux bornes.

**Vérification.** `uv run pytest tests/test_contract.py tests/test_units.py -v`

---

### T-007 — Worker d'ingestion

**Spec.** M3 · **Objectif.** Broker → base, sans perte silencieuse.

**Fichiers.** `services/ingest/{worker,repository}.py`, `tests/test_ingest.py`.

**Étapes.**
1. paho v2 : `on_connect` (souscriptions), reconnexion backoff, `on_message` →
   validate → insert.
2. `INSERT ... ON CONFLICT (station_id, boot_id, seq) DO NOTHING`, compteurs de
   doublons.
3. Events : `seq_gap` (par boot), `station_boot`, `clock_skew`, `obs_rejected`,
   `sensor_fault`.
4. Arrêt propre SIGTERM.
5. Tests : valide, triple doublon, deux messages même seconde, message sans
   `src`, station inconnue, MSL.

**Vérification.**
```bash
make ingest & make sim
sqlite3 data/meteo.db "select count(*), count(distinct boot_id) from observations;"
```

---

### T-008 — Repository

**Spec.** M4 · **Objectif.** Requêtes de l'API, du ML et du frontend.

**Fichiers.** `services/common/queries.py`, `tests/test_queries.py`.

**Étapes.**
1. `series(...)` : `raw`/`5m`/`1h`, filtre `src`, plafond 10 000 points avec
   réduction de granularité annoncée dans la réponse.
2. `latest(...)` : dernière mesure + `age_s` (calculé sur `received_at`, pour
   ne pas afficher un rejeu accéléré comme « maintenant »).
3. `stats(...)` : min/max/moy, couverture attendue vs réelle, trous > 2×
   l'intervalle.
4. Migration additive SQLite `gas_adc_raw INTEGER` nullable (idempotente,
   testée sur base existante) et report dans `services/common/schema.sql`, sans
   aucune colonne de concentration ni conversion.
5. Tests : bornes, agrégat sur jeu connu, détection de trous, migration
   legacy→nouveau schéma, performance.

**Vérification.** `uv run pytest tests/test_queries.py -v --durations=5`

---

### T-009 — API lecture, `/health`, statique

**Spec.** M5 · **Objectif.** API documentée, frontend servi, frontière nette.

**Fichiers.** `services/api/main.py`, `services/api/routers/*.py`,
`services/api/schemas.py`, `tests/test_api.py`.

**Étapes.**
1. Routes `/api/v1/observations*` + `/health` (ping DB, âge dernière mesure,
   présence broker).
2. Montage `StaticFiles(FRONTEND_DIR)` sur `/` **après** les routes API ;
   `index.html` en racine.
3. CORS : `allow_origins=settings.cors_origins` (vide par défaut), jamais `*`.
4. Erreurs normalisées, `response_model` partout.
5. Tests : codes 200/400/404, base vide, ordre de montage, CORS autorisé/refusé.

**Vérification.**
```bash
make api
curl -s localhost:8000/health | jq
curl -s "localhost:8000/api/v1/observations?agg=5m&from=...&to=..." | jq '.points|length'
curl -sI localhost:8000/ | head -3
```

---

### T-010 — Coquille frontend + client API + styles

**Spec.** M6 · **Objectif.** Une page qui se charge, navigue entre vues et parle
à l'API sans fuite de secret.

**Fichiers.** `frontend/index.html`, `frontend/src/css/*`, `frontend/src/js/`
(`api.js`, `poll.js`, `format.js`), `frontend/test/*.test.js`.

**Étapes.**
1. `index.html` : en-tête, navigation (3 boutons), conteneurs de vues, bandeau
   santé, aucun script inline métier.
2. `api.js` : `getLatest`, `getSeries`, `getStats`, `getHealth` ; timeout 5 s ;
   erreurs `{kind, message, retryable}` ; base URL relative (`/api/v1`).
3. `poll.js` : timer unique, `document.visibilityState`, backoff, arrêt après
   3 échecs, reprise sur action utilisateur.
4. `format.js` : UTC→local (`Intl.DateTimeFormat`), unités, `null` → « — »,
   badge `sim`/`real`, âge lisible.
5. `tokens.css`/`layout.css`/`components.css` : variables, grille, cartes,
   badges, squelettes.
6. Tests Node : format, poll, api (fetch mocké, 200/404/500/timeout).

**Vérification.**
```bash
make api &            # sert / et /api/v1
make test-js
curl -s localhost:8000/ | head -5
```

---

### T-011 — Vue temps réel

**Spec.** M6 · **Objectif.** L'état actuel, honnête, en un coup d'œil.

**Fichiers.** `frontend/src/js/views/realtime.js`, `frontend/src/js/charts.js`
(sparklines), `frontend/test/*`.

**Étapes.**
1. Cartes T/HR ; pression absente explicitement, jamais de valeur par défaut ; afficher ADC/indice LDR avec sémantique distincte, lux seulement calibrés.
2. État du module de pluie (« eau détectée sur la plaque » / « aucune détection »), polarité/seuil affichés comme à vérifier si non qualifiés, sans quantité en mm ; gaz MQ-135 : « référence à identifier » ou, après validation, code ADC brut « gaz (ADC brut, non calibré) » sans ppm ni seuil.
3. Fraîcheur colorée sur `age_s` (seuils 120 s / 600 s) + « hors ligne ».
4. Tendance 3 h : delta chiffré depuis `/observations?agg=5m` ou « indisponible ».
5. Badge provenance permanent.
6. États : chargement (squelettes), API injoignable (bandeau + dernière valeur), intégrations externes indisponibles hors ligne sans casser la vue.

**Vérification.** Checklist manuelle M6 (nominal, hors ligne, API coupée, `null`).

---

### T-012 — Vue historique + graphiques SVG

**Spec.** M6 · **Objectif.** Voir et comparer dans le temps.

**Fichiers.** `frontend/src/js/views/history.js`, `charts.js`,
`frontend/test/charts.test.js`.

**Étapes.**
1. `charts.js` : axes, ligne, aire, superposition, légende, `role="img"`,
   `<title>` par point, décimation à 2 000 points.
2. Sélecteur 1 h/6 h/24 h/7 j, filtre `real`/`sim`/`tous`, re-render sur
   changement.
3. Courbes T+HR (double axe), pression/lumière uniquement si disponibles avec
   leur sémantique ; eau sur plaque en événements (barres), jamais en mm ni en
   ligne continue.
4. Tableau min/max/moy/couverture/trous depuis `/observations/stats`.
5. Export CSV côté client.
6. Styles distincts `sim`/`real` (couleur + motif) quand « tous » est actif.

**Vérification.** Données simulées 7 j : les courbes s'affichent, le filtre
change la série, le tableau de stats correspond à un calcul manuel.

**Porte I1 atteinte si** : une mesure `sim` apparaît en < 30 s, badge visible,
doublon non affiché, erreur API gérée, `make test` et `make test-js` verts.

---

### T-035 — Vérification matérielle et électrique (P0)

**Spec.** M1, M9, ADR-0016/0017 · **Objectif.** Connaître le matériel exact et
rendre le brochage sûr avant toute connexion alimentée.

**Étapes.**
1. Identifier la carte ESP32 (variante, famille ADC, sérigraphie) et chaque
   module : DHT11, LDR, module de pluie (DO/AO), module MQ-135.
2. Relever références/fabriquant/datasheets ; photographier les marquages.
3. Mesurer au multimètre alimentations, sorties DATA/AO/DO/point milieu LDR et
   vérifier la masse commune ; consigner les tensions min/max.
4. Vérifier le diviseur de tension TP3 du MQ-135 (rapport réel, tension AO
   avant et après diviseur, limite 3,3 V/ADC sur GPIO34).
5. Vérifier le pont diviseur LDR (valeur de résistance fixe, tension GPIO32
   dans les limites ADC), la polarité du DO pluie à sec/humide, la variante et
   le pull-up du DHT11.
6. Documenter le conflit LED GPIO26 (table TP3) vs GPIO2 (`LED_PIN 2` exemple
   firmware) et le trancher par observation de la carte/firmware, sans choix
   silencieux.
7. Mettre à jour `docs/08-hardware-audit.md` avec les mesures et les points
   restant incertains ; ne déclarer validé que ce qui a été mesuré.

**Vérification.** Tableau de mesures et photos/références consignés ; aucun
GPIO candidat hors limite 3,3 V ; incertitudes restantes listées.

---

### T-036 — Tests capteurs individuels (P1)

**Spec.** M1, ADR-0017 · **Objectif.** Valider chaque capteur séparément avant
le firmware intégré.

**Étapes.**
1. DHT11 sur GPIO4 : lecture température/humidité, cadence ≥ 1 s, gestion
   d'erreur/checksum.
2. LDR sur GPIO32 : relevés ADC sombre/éclairé, plage et stabilité ; pas de
   conversion lux.
3. Module de pluie sur GPIO27 : états sec/humide, polarité réelle du DO,
   rebonds éventuels ; si AO utilisé, vérifier d'abord son niveau.
4. MQ-135 sur GPIO34 via diviseur TP3 : relevé ADC brut dans plusieurs états
   d'air, sans aucune conversion ppm/concentration ; vérifier le préchauffage.
5. Consigner les relevés et limites ; aucun driver n'est intégré tant qu'un
   test électrique n'est pas documenté.

**Vérification.** Relevés par capteur (valeurs brutes, états, erreurs) dans le
journal de bord ; seuls les capteurs vérifiés sont activables (`ENABLE_*`).

**État.** Terminé et accepté le 2026-12-22 — relevés dans
`docs/08-hardware-audit.md` ; valeurs brutes uniquement, limites documentées.

---

### T-037 — Réseau Wi-Fi local (P3)

**Spec.** M1, M9, ADR-0016 · **Objectif.** Relier l'ESP32 au poste local sans
dépendre d'Internet, dans les deux scénarios supportés.

**Étapes.**
1. Scénario routeur partagé : connecter ESP32 et poste au même Wi-Fi, vérifier
   la joignabilité de l'IP locale du poste.
2. Scénario hotspot du poste : créer le point d'accès, y connecter l'ESP32,
   vérifier DHCP/IP et joignabilité sans routeur ni Internet.
3. Consigner RSSI, reconnexion et coupure/reprise Wi-Fi 5 min.
4. Documenter la configuration réseau (sans secret versionné) et les règles de
   pare-feu locales.

**Vérification.** L'ESP32 joint le poste en TCP/MQTT dans les deux scénarios,
sans accès Internet ; coupure 5 min → reprise.

---

### T-038 — Intégration broker MQTT local (P4)

**Spec.** M9, M1, ADR-0009/0016 · **Objectif.** Vérifier le broker existant
(T-003) depuis l'ESP32 sur le réseau local/hotspot.

**Étapes.**
1. Démarrer le broker local sur le poste avec `allow_anonymous false` et ACL.
2. Publier depuis l'ESP32 avec le compte `station` sur ses topics et lire la
   commande ; vérifier le refus anonyme et le refus croisé.
3. Vérifier que le port broker n'est pas exposé à Internet et n'est accessible
   que sur le réseau local/hotspot attendu.
4. Consigner les sorties de test.

**Vérification.** Publication ESP32 acceptée, anonyme/croisée refusée, aucun
port public ; test reproductible.

---

### T-039 — Analytique et détection d'anomalies (P9)

**Spec.** M7, M8, ADR-0006/0010 · **Objectif.** Première couche analytique
locale : statistiques, seuils, capteurs muets/aberrants, avant/avec la
prévision.

**Étapes.**
1. Fonctions pures d'agrégats et de détection : trous, valeurs hors plages,
   capteurs muets, dérive simple ; horloge injectée.
2. Événements `sensor_fault` / anomalies journalisés et visibles via `/health`
   ou API, sans confondre `null` et valeur aberrante.
3. Tests synthétiques : série stable, capteur muet, valeur hors plage.
4. Brancher les prévisions T-020+ et alertes T-026+ sur ces primitives sans
   dépendance Internet.

**Vérification.** Tests unitaires verts et événement visible dans le journal
ou l'API ; aucune valeur manquante remplacée par 0.

## 7.4 Cartes synthétiques — I2 à I6

| ID | Contenu attendu | Spec | Vérification clé |
|---|---|---|---|
| T-013 | Structure modulaire documentée (`config`, drivers, acquisition, validation, agrégation, horloge, identité, MQTT, diagnostics), PlatformIO, `SIM_MODE`, nouveaux champs optionnels v1 (`light_adc_raw`, `light_relative`, `rain_plate_adc`, `gas_adc_raw` brut seulement, qualité), identité `boot_id` + `seq` ; conflit LED documenté GPIO26/GPIO2 | M1, ADR-0015/0017 | messages `sim` conformes v1 ; compatibilité des champs existants vérifiée |
| T-014 | DHT11 sur GPIO4 (lecture ≥1 s, cycle nominal 60 s), LDR sur GPIO32 avec pont diviseur (ADC brut ; indice relatif uniquement après calibration locale), module de pluie DO sur GPIO27 (AO éventuel vérifié), MQ-135 AO sur GPIO34 via diviseur TP3 (ADC brut seulement) ; NTP ; erreur par capteur ; `ENABLE_*` ; aucune pression actuelle ; LED selon T-035 | M1, ADR-0017 | avant tout raccordement : modèle de carte/modules, tensions maximales, alimentation, masse commune, polarité, diviseur TP3 et protections documentés ; 30 min de relevés `real` après validation électrique ; pression/lux calibrés/pluie mm/Concentration gaz absents |
| T-015 | tampon NVS (messages complets), vidage ordonné, LWT, reconnexion | M1, M3 | coupure Wi-Fi 5 min → 0 perte, 0 doublon |
| T-016 | `wokwi/diagram.json`, `wokwi.toml`, README ; test de contrat sur 100 messages ; diagramme identifié comme simulation | M1 | capture + flux `sim` dans l'interface ; aucune validation électrique réelle revendiquée |
| T-017 | connecteur Open-Meteo (timeout, retry, mapping), stockage runs, scheduler + verrou | M5 | 2 runs stockés, aucune requête depuis une route |
| T-018 | `/comparison` : run antérieur à l'instant observé, interpolation, biais | M5 | test anti-fuite du futur |
| T-019 | vue comparaison : superposition, biais chiffré, âge de la prévision | M6 | API coupée → dégradation propre |
| T-020 | dataset builder : lags, fenêtres, deltas, Td, sin/cos, refus des trous > 15 min | M7 | test anti-fuite : aucune feature `t+h` |
| T-021 | persistance + walk-forward + rapport MAE/RMSE/biais/skill par cible et horizon | M7 | rapport reproductible (graine, empreinte dataset) |
| T-022 | Ridge sur les mêmes folds, comparaison explicite à la persistance | M7 | décision « retenu / non concluant » écrite |
| T-023 | GBM par cible × horizon, sélection si gain ≥ 2 %, registry avec `train_src`/`eval_src` | M7 | rechargement d'artefact → prédictions identiques |
| T-024 | `/local/forecast` : réassemblage delta, bornes, `available:false` motivé, `src_mismatch` | M7 | tests réassemblage + refus |
| T-025 | vue modèles : valeurs, MAE, skill score, version et provenance du modèle | M6 | cas `available:false` lisible |
| T-026 | règles pures, hystérésis, horloge injectée, désactivation de `heavy_rain` sans pluviomètre et des règles ΔP sans pression locale | M8 | table de tests seuils/relâchement |
| T-027 | machine à états persistée, cooldown 60 min, `evidence_json`, reprise après redémarrage | M8 | transitions + redémarrage |
| T-028 | client Telegram mocké, retry 3×, `acked_at` idempotent | M8 | double acquittement → 204/204 |
| T-029 | scénarios `rain_front` (1 alerte), `stable` (0), `sensor_dropout` (1 info) | M8 | suite pytest sans réseau |
| T-030 | panneau alertes + santé : niveau, heure, preuve, acquittement | M6 | alerte visible, acquittement reflété |
| T-031 | rate limit 30/min, CORS liste blanche, checklist M9, API liée à `127.0.0.1` par défaut en dev ; liaison explicite à l'interface locale (routeur/hotspot) seulement si accès dashboard distant, jamais exposée à Internet | M9 | checklist cochée + tests |
| T-032 | E2E : rejeu → base → API → interface (fumée) ; lint ; couverture ≥ 70 % (`common`, `ml`) | M9 | `make test && make test-js && make lint` |
| T-033 | `make backup`, restauration vérifiée, procédure de déploiement sur poste portable Linux (systemd/Docker local, routeur ou hotspot) ; Pi 5 documenté comme cible différée optionnelle | M9, ADR-0016 | restauration → données identiques ; procédure hors ligne reproductible |
| T-034 | README final, captures 3 vues, figures, **bilan d'état §4.6 rempli**, séparation sim/réel | M9 | chaque chiffre du rapport a une source |

## 7.5 Passation à l'agent de codage

Prompt de démarrage recommandé (remplacer la tâche) :

> Tu implémentes la tâche **T-035** du dépôt `station-meteo-locale`. Lis
> `docs/00-index.md`, `docs/03-system-architecture.md` (§3.6.4 et §3.7), puis
> `docs/06-module-specs/M1-firmware-acquisition.md`, `docs/08-hardware-audit.md`
> et `docs/05-adrs/ADR-0017-brochage-et-gaz-brut.md`. Respecte les contrats
> existants : `contracts/telemetry-v1.schema.json` (identité
> `(station_id, boot_id, seq)`, ADR-0014 ; `gas_adc_raw` brut seulement),
> `pyproject.toml`, `Makefile`. Consigne les mesures électriques et mets à jour
> `docs/08-hardware-audit.md` avant de considérer la tâche finie, exécute la
> commande de vérification de la carte, et termine par un résumé : fichiers
> créés/modifiés, mesures ou tests exécutés avec leur sortie, écarts éventuels
> avec la spec.

**Garde-fous à rappeler à chaque tâche :**

1. Ne pas changer un contrat (`contracts/`, DDL, routes) sans le signaler et
   sans ADR.
2. Toute donnée fabriquée porte `src="sim"` ; toute lecture ML précise son
   `src` ; aucune métrique mixte.
3. Le frontend n'accède qu'aux routes HTTP ; jamais de secret, jamais de SQL,
   jamais de MQTT dans `frontend/`.
4. Une valeur manquante reste manquante : jamais `0`, jamais une moyenne
   silencieuse.
5. Pas de framework frontend, pas de dépendance non justifiée, pas de CDN.
6. Si la spec est ambiguë : choisir l'option la plus simple, l'écrire dans le
   résumé, ne pas inventer une capacité.
7. Les tests ne dépendent ni du réseau, ni d'un broker réel, ni de l'heure
   courante (horloge injectée, `fetch` mocké).

## 7.6 Traçabilité

| Phase | Tâches | Porte de sortie | Capacités |
|---|---|---|---|
| P0 | T-035 | matériel/modules identifiés, mesures électriques, diviseur TP3 polarité et LED consignés | CAP-01, CAP-09 |
| P1 | T-036 | chaque capteur testé séparément avec relevés | CAP-01 |
| P2 | T-013 → T-016 | firmware intégré, 30 min de mesures sans trou + reprise | CAP-01, CAP-02, CAP-10 |
| P3 | T-037 | Wi-Fi local routeur/hotspot, hors Internet | CAP-02, CAP-09 |
| P4 | T-003 ✓, T-038 | broker local authentifié joignable et ACL vérifiée | CAP-02, CAP-09 |
| P5 | T-006, T-007 | MQTT → base sans perte silencieuse, doublons dédupliqués | CAP-02, CAP-03 |
| P6 | T-002 ✓, T-008 | persistance SQLite, requêtes/agrégats, migration `gas_adc_raw` | CAP-03 |
| P7 | T-009 | API lecture + `/health` + statique | CAP-04 |
| P8 | T-010 → T-012 | dashboard local hors ligne, provenance visible | CAP-04 |
| P9 | T-039, T-020 → T-030 | analytique/anomalies, baseline, skill par horizon, refus motivé, alertes | CAP-06, CAP-07, CAP-11, CAP-12 |
| support | T-004, T-005 | scénarios simulés rejouables, `src=sim` | CAP-08 |
| optionnel Internet | T-017 → T-019, T-028 | Open-Meteo/Telegram si Internet, dégradation propre sinon | CAP-05, CAP-07 |
| consolidation | T-031 → T-034 | démo de 10 min, dépôt publiable, bilan d'état | CAP-09 |

CAP-01 est simulée via MOD-2 (support) et réelle en P0–P2 : la colonne `src`
rend la distinction explicite (ADR-0008). Une tâche non atteinte reste ouverte ;
elle n'est ni supprimée ni cochée.
