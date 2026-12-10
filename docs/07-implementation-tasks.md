# 7. Implementation Tasks

Backlog ordonné, exécutable par un agent de codage sans réinterprétation. Une
tâche = une unité de livraison testable, un commit (ou une petite série), et un
critère de vérification exécutable.

## 7.1 Mode d'emploi

**Ordre.** Les tâches se prennent dans l'ordre des identifiants. Une tâche dont
les dépendances ne sont pas vertes n'est pas commencée.

**Definition of Done d'une tâche** (les quatre points, sans exception) :

1. Le code est écrit et importable/exécutable ; aucun `TODO` laissé dans le
   chemin nominal.
2. Les tests associés existent et passent (`make test`).
3. La commande de vérification de la carte est exécutée et copiée dans le
   message de commit ou le journal de bord.
4. Aucun secret, aucune donnée volumineuse, aucun artefact de build committé.

**Conventions.** Code et identifiants en anglais ; messages de commit
`<type>(<module>): <résumé>` (`feat(ingest): …`, `fix(api): …`) ; un commit ne
mélange pas deux modules.

**Interdits.** Ne pas modifier `contracts/telemetry-v1.schema.json` sans tâche
dédiée et montée de `schema_version`. Ne pas entraîner ni servir un modèle sur
un mélange `real`/`sim` non déclaré. Ne pas ajouter de dépendance sans la
justifier dans le commit.

## 7.2 Vue d'ensemble

| ID | Tâche | Module | Incr. | Dépend de | Est. |
|---|---|---|---|---|---|
| T-001 | Bootstrap dépôt, Makefile, outillage | MOD-9 | I0 | — | 2 h |
| T-002 | Config typée + schéma SQL + init DB | MOD-4, MOD-9 | I0 | T-001 | 4 h |
| T-003 | Broker Mosquitto authentifié + test ACL | MOD-9 | I0 | T-001 | 2 h |
| T-004 | Générateur de séries + scénarios + CSV | MOD-2 | I1 | T-002 | 6 h |
| T-005 | Rejeu MQTT (rythme réel et accéléré) | MOD-2 | I1 | T-003, T-004 | 3 h |
| T-006 | Validateur + normalisation (MSL, UTC) | MOD-3, MOD-4 | I1 | T-002 | 5 h |
| T-007 | Worker d'ingestion + idempotence + events | MOD-3 | I1 | T-005, T-006 | 6 h |
| T-008 | Repository : séries, agrégats, stats | MOD-4 | I1 | T-002 | 5 h |
| T-009 | API lecture + `/health` | MOD-5 | I1 | T-007, T-008 | 5 h |
| T-010 | Dashboard v1 (temps réel + historique) | MOD-6 | I1 | T-009 | 8 h |
| T-011 | Firmware : squelette PlatformIO + SIM_MODE | MOD-1 | I2 | T-003 | 4 h |
| T-012 | Firmware : capteurs réels + NTP | MOD-1 | I2 | T-011 | 6 h |
| T-013 | Firmware : tampon NVS, reconnexion, LWT | MOD-1 | I2 | T-012 | 5 h |
| T-014 | Wokwi : diagramme + test de contrat | MOD-1 | I2 | T-011 | 3 h |
| T-015 | Connecteur Open-Meteo + scheduler | MOD-5 | I3 | T-009 | 5 h |
| T-016 | Endpoint comparaison + biais | MOD-5 | I3 | T-015 | 4 h |
| T-017 | Dashboard : comparaison et biais | MOD-6 | I3 | T-016 | 4 h |
| T-018 | Dataset builder + features physiques | MOD-7 | I4 | T-008 | 8 h |
| T-019 | Baselines + évaluation walk-forward | MOD-7 | I4 | T-018 | 6 h |
| T-020 | Modèles GBM + registry d'artefacts | MOD-7 | I4 | T-019 | 8 h |
| T-021 | Service d'inférence + endpoint | MOD-7 | I4 | T-020 | 5 h |
| T-022 | Dashboard : vue modèles | MOD-6 | I4 | T-021 | 4 h |
| T-023 | Règles d'alerte pures + tests | MOD-8 | I5 | T-007 | 5 h |
| T-024 | Machine à états persistée + cooldown | MOD-8 | I5 | T-023 | 5 h |
| T-025 | Notification Telegram + acquittement | MOD-8 | I5 | T-024 | 4 h |
| T-026 | Scénarios bout-en-bout d'alerte | MOD-8 | I5 | T-025, T-005 | 4 h |
| T-027 | Sécurité : rate limit + revue secrets | MOD-9 | I6 | T-009 | 3 h |
| T-028 | Tests E2E, lint, couverture | MOD-9 | I6 | tout | 4 h |
| T-029 | Sauvegarde/restauration + procédure edge | MOD-9 | I6 | T-002 | 2 h |
| T-030 | Documentation finale + figures | MOD-9 | I6 | tout | 5 h |

Total ≈ 137 h — à ajuster : les tâches T-011 à T-014 sont partiellement
parallèles au reste et peuvent être réduites si le matériel est absent.

## 7.3 Cartes détaillées — Incrément I0 et I1

### T-001 — Bootstrap dépôt, Makefile, outillage

**Objectif.** Un dépôt qui s'installe et dont les commandes de base répondent.

**Fichiers.** `pyproject.toml`, `.env.example`, `.gitignore`, `Makefile`,
`README.md`, `tests/__init__.py`, `tests/conftest.py`.

**Étapes.**
1. Vérifier que `pyproject.toml`, `.env.example`, `Makefile` fournis
   correspondent aux specs ; corriger les noms de modules au besoin.
2. `conftest.py` : fixture `tmp_env` (variables d'environnement isolées) et
   fixture `tmp_db` (SQLite dans `tmp_path`).
3. `tests/test_smoke.py` : importe `services.common` et valide que la config
   d'exemple se charge.
4. Vérifier les cibles `backup` et `clean` du Makefile (déjà présentes) et
   qu'elles échouent proprement quand la base est absente.

**Vérification.**
```bash
uv sync --extra dev && cp -n .env.example .env && make test
```

**Piège.** Ne pas faire dépendre les tests d'un `.env` réel : tout passe par
`monkeypatch`/fixtures.

---

### T-002 — Config typée + schéma SQL + init DB

**Objectif.** Une configuration validée et une base créée de façon idempotente.

**Fichiers.** `services/common/config.py`, `services/common/db.py`,
`services/common/models.py`, `services/common/schema.sql`, `tests/test_db.py`.

**Étapes.**
1. `Settings(BaseSettings)` : champs du `.env.example`, validateurs (altitude
   > 0, lat/lon bornés, `STATION_TZ` via `zoneinfo`), `model_config` avec
   `env_file=".env"`.
2. `schema.sql` : le DDL du document 3 §3.6.3, `PRAGMA journal_mode=WAL`,
   `PRAGMA busy_timeout=5000`, `PRAGMA foreign_keys=ON`.
3. `db.init()` : crée le dossier `data/`, exécute le DDL (`CREATE TABLE IF NOT
   EXISTS`), insère la station depuis la config (`INSERT OR IGNORE`).
4. `python -m services.common.db init` et `... backup <path>`.
5. Tests : double init sans erreur, contraintes d'unicité, `src` invalide
   rejeté.

**Vérification.**
```bash
make db && sqlite3 data/meteo.db ".tables" && make db && make test -k db
```

---

### T-003 — Broker Mosquitto authentifié + test ACL

**Objectif.** Un broker qui refuse l'anonyme et sépare les droits station /
plateforme.

**Fichiers.** `deploy/mosquitto/mosquitto.conf`, `acl` (fournis), `README.md`
section broker, `tests/test_broker_manual.md`.

**Étapes.**
1. Documenter `make passwd` (deux comptes : `station`, `platform`).
2. Lancer le broker, vérifier : `mosquitto_sub` sans identifiants → refus ;
   avec `platform` → abonnement OK ; avec `station` → publication sur
   `meteo/autre/measurements` refusée.
3. Consigner les commandes et résultats dans `tests/test_broker_manual.md`.

**Vérification.**
```bash
make up && mosquitto_pub -h localhost -t meteo/x/measurements -m '{}'   # doit échouer
mosquitto_pub -h localhost -u station -P "$STATION_PW" -t meteo/st-meteo-01/measurements -m '{}'
```

**Piège.** `passwd` est ignoré par Git : le script doit échouer avec un message
clair s'il manque, plutôt que de laisser Mosquitto démarrer en erreur obscure.

---

### T-004 — Générateur de séries + scénarios + CSV

**Objectif.** Des données plausibles, déterministes, écrites sur disque.

**Fichiers.** `sim/generator.py`, `sim/scenarios.py`, `sim/__main__.py`,
`tests/test_sim.py`.

**Étapes.**
1. `scenarios.py` : paramètres des cinq scénarios (`stable`, `clear_night`,
   `rain_front`, `heat_wave`, `sensor_dropout`) : durée, offsets, front.
2. `generator.py` : fonctions pures `generate(scenario, start, days, seed) ->
   DataFrame` avec les colonnes du contrat + `src="sim"`.
3. Modèle : diurne + AR(1) + fronts ; cohérence pluie↔HR↔pression↔lux.
4. CLI : `python -m sim generate --scenario rain_front --days 21 --seed 42
   --out data/sim/rain_front_42.csv`.
5. Tests : déterminisme (deux générations identiques), bornes, corrélations
   minimales sur 7 jours.

**Vérification.**
```bash
uv run python -m sim generate --scenario rain_front --days 21 --seed 42
uv run pytest tests/test_sim.py -v
```

---

### T-005 — Rejeu MQTT

**Objectif.** Publier un CSV dans le broker au rythme réel ou accéléré.

**Fichiers.** `sim/replay.py`, `tests/test_replay.py`.

**Étapes.**
1. Lecture CSV, construction des messages conformes au contrat
   (`schema_version`, `seq`, `ts_utc`, `src`, `quality`).
2. Publication par lots (rafale 200 messages, pause), `--speed` pour
   accélérer, `--station-id` (défaut `sim-01`).
3. Validation de chaque message par le schéma **avant** publication.
4. Test avec un faux client paho : nombre de messages, ordre des `seq`,
   conformité.

**Vérification.**
```bash
make up && make sim   # 21 jours en < 60 s
mosquitto_sub -u platform -P "$PLATFORM_PW" -t 'meteo/#' -C 3 -v
```

**Piège.** Ne pas publier en boucle sans pause : Mosquitto limite les messages
en attente et le rejeu échouerait partiellement, ce qui fausserait la porte I1.

---

### T-006 — Validateur + normalisation

**Objectif.** Une fonction pure qui transforme un message brut en ligne de base
ou en rejet motivé.

**Fichiers.** `services/common/contract.py`, `services/common/units.py`,
`tests/test_contract.py`, `tests/test_units.py`.

**Étapes.**
1. Charger `contracts/telemetry-v1.schema.json` (chemin résolu depuis la racine
   du dépôt, pas depuis le cwd).
2. `validate(raw: bytes) -> Result[Message, Rejection]` : taille, JSON,
   `schema_version`, schéma, `station_id` regex, plages physiques (flag, pas
   rejet), écart d'horloge (flag).
3. `units.pressure_to_msl(p_abs, altitude_m)` (formule barométrique) +
   `to_utc(dt)`, `dew_point(T, RH)`, `lux_from_adc()`.
4. Tests : chaque code de rejet, cas valide, calcul MSL (niveau de la mer :
   identité ; 300 m : valeur attendue ± 0,5), point de rosée aux bornes.

**Vérification.**
```bash
uv run pytest tests/test_contract.py tests/test_units.py -v
```

**Piège.** Le test « pression à altitude nulle » doit renvoyer exactement la
même valeur ; s'il échoue, la formule est mal parenthésée.

---

### T-007 — Worker d'ingestion

**Objectif.** Brancher le broker sur la base, sans perte silencieuse.

**Fichiers.** `services/ingest/worker.py`, `services/ingest/repository.py`,
`tests/test_ingest.py`.

**Étapes.**
1. Client paho v2 : `on_connect` (souscription `meteo/+/measurements` et
   `status`), reconnexion backoff, `on_message` → `T-006` → insertion.
2. `INSERT ... ON CONFLICT (station_id, ts_utc, src) DO NOTHING`, compter
   doublons.
3. Events : `seq_gap` (seq non consécutif par station), `clock_skew`,
   `obs_rejected` (avec motif), `sensor_fault` (si `sensor_status=error`).
4. Arrêt propre sur SIGTERM (déconnexion, flush).
5. Tests : message valide inséré ; trois fois le même → une ligne ; message
   sans `src` → 0 ligne + event ; station inconnue → rejet ; MSL calculée.

**Vérification.**
```bash
make ingest &   # terminal 1
make sim        # terminal 2
sqlite3 data/meteo.db "select count(*), min(src), max(src) from observations;"
```

---

### T-008 — Repository : séries, agrégats, stats

**Objectif.** Les requêtes dont dépendent l'API, le ML et le dashboard.

**Fichiers.** `services/common/queries.py`, `tests/test_queries.py`.

**Étapes.**
1. `series(station_id, from_, to_, agg, src)` : `raw`, `5m`, `1h` (bucket par
   arrondi d'epoch), plafond 10 000 points avec réduction automatique de la
   granularité + indication dans la réponse.
2. `latest(station_id, src=None)` : dernière mesure + `age_s` (calculé avec
   `received_at`).
3. `stats(station_id, window)` : min/max/moy par grandeur, nombre de points
   attendus vs réels (couverture), liste des trous > 2 × intervalle.
4. Index vérifiés ; requête d'agrégat 7 j < 300 ms sur 10 000 lignes.
5. Tests : bornes inclusives/exclusives documentées, agrégat correct sur un jeu
   connu, trous détectés.

**Vérification.**
```bash
uv run pytest tests/test_queries.py -v --durations=5
```

---

### T-009 — API lecture + `/health`

**Objectif.** Une API documentée qui expose les données sans exposer la base.

**Fichiers.** `services/api/main.py`, `services/api/routers/*.py`,
`services/api/schemas.py`, `tests/test_api.py`.

**Étapes.**
1. App FastAPI, `GET /health` (ping DB, dernier message, présence broker via
   `$SYS` ou horodatage), `/api/v1/observations*`.
2. Schémas Pydantic en sortie, `response_model` partout ; erreurs normalisées
   (`{"error":{"code","message"}}`), handler d'exception global.
3. Injection de dépendance pour la session DB (override en test).
4. Tests `TestClient` : 200/400/404, plage invalide, base vide, réponse sans
   `null` non déclaré.

**Vérification.**
```bash
make api   # puis http://localhost:8000/docs
curl -s localhost:8000/health | jq
curl -s "localhost:8000/api/v1/observations?from=2026-12-01T00:00:00Z&to=2026-12-08T00:00:00Z&agg=5m" | jq '.points|length'
```

---

### T-010 — Dashboard v1

**Objectif.** Voir les données vivantes, avec la provenance.

**Fichiers.** `dashboard/app.py`, `dashboard/api_client.py`,
`dashboard/views/{realtime,history}.py`, `tests/test_dashboard.py`.

**Étapes.**
1. Client API avec `st.cache_data(ttl=5)`, gestion d'erreur renvoyant un état
   explicite (pas d'exception affichée brute).
2. Vue temps réel : 4 cartes, fraîcheur colorée, badge provenance, sparklines
   6 h, bandeau alertes (vide en I1).
3. Vue historique : plage, filtre `src`, courbes Plotly, tableau de stats.
4. Tests `AppTest` avec client mocké : cas nominal, aucune donnée, API en
   erreur.

**Vérification.**
```bash
streamlit run dashboard/app.py   # avec make api et make sim en parallèle
```

**Porte I1 atteinte** si : une mesure simulée apparaît en < 30 s, le badge
`sim` est visible, une mesure dupliquée n'apparaît pas deux fois.

## 7.4 Cartes synthétiques — Incréments I2 à I6

| ID | Contenu attendu | Vérification clé |
|---|---|---|
| T-011 | `platformio.ini` (env `esp32dev`, `wokwi`), structure `src/main.cpp`, config `secrets.h.example`, boucle de publication factice `SIM_MODE` | message `sim` reçu dans le broker, valide au schéma |
| T-012 | DHT22, BMP280, LDR, pluie ; NTP ; gestion d'erreur par capteur ; LED d'état | 30 min de mesures `real`, écarts plausibles vs référence |
| T-013 | tampon NVS anneau 500, vidage ordonné, `seq` persistant, LWT, reconnexion | coupure Wi-Fi 5 min → 0 perte (test manuel documenté) |
| T-014 | `wokwi/diagram.json`, `wokwi/wokwi.toml`, README de lancement | capture Wokwi + flux dans le dashboard |
| T-015 | connecteur Open-Meteo (timeout, retry, mapping), stockage `external_forecasts`, scheduler 30 min, verrou anti-chevauchement | 2 runs stockés, aucune requête depuis une route |
| T-016 | `/comparison` : sélection du run antérieur à l'instant observé, interpolation, biais | test anti-fuite du futur |
| T-017 | superposition mesure/API, affichage du biais et de l'âge de la prévision | capture d'écran, API coupée → dégradation propre |
| T-018 | dataset builder : lags, fenêtres, deltas, Td, sin/cos, refus des trous > 15 min | test anti-fuite : aucune feature de `t+h` |
| T-019 | persistance, moyenne mobile, Ridge ; walk-forward ; MAE/RMSE/biais/skill par horizon | tableau de métriques reproductible (graine fixe) |
| T-020 | GBM par cible × horizon, sélection vs baseline (marge 2 %), artefacts + `metadata.json`, table `model_versions` | rechargement d'artefact → mêmes prédictions |
| T-021 | `/local/forecast` : réassemblage delta, bornes physiques, `available:false` motivé, cohérence `src` | test réassemblage + test refus (3 jours de données) |
| T-022 | vue modèles : valeurs, intervalle d'erreur, skill score, statut et provenance du modèle | capture, cas `available:false` lisible |
| T-023 | règles pures (`rain_imminent`, `rain_probable`, `heavy_rain`, `sensor_fault`), hystérésis, horloge injectée | table de tests seuils/relâchement |
| T-024 | machine à états persistée (OK→PENDING→ACTIVE→RESOLVED), cooldown 60 min, `evidence_json`, redémarrage | test transitions + redémarrage |
| T-025 | client Telegram (mocké en test), message court + justification, retry 3×, `acked_at` idempotent | `POST /ack` double → 204/204 |
| T-026 | scénarios `rain_front` (1 alerte), `stable` (0), `sensor_dropout` (1 info) rejoués de bout en bout | suite pytest dédiée, sans réseau |
| T-027 | rate limit 30/min + `429`/`Retry-After`, revue secrets (checklist M9), API liée à `127.0.0.1` | checklist cochée + commandes de contrôle |
| T-028 | E2E : rejeu → base → API → alertes ; lint vert ; couverture ≥ 70 % sur `common` et `ml` | `make test && make lint` |
| T-029 | `make backup`, restauration vérifiée (`integrity_check` + comptage), procédure systemd Pi | restauration sur base neuve, données identiques |
| T-030 | README final, captures des trois vues, figures du rapport (chaîne, comparaison, métriques ML), tableau sim/réel | relecture : chaque chiffre du rapport a une source dans le dépôt |

## 7.5 Passation à l'agent de codage

Prompt de démarrage recommandé (remplacer la tâche) :

> Tu implémentes la tâche **T-002** du dépôt `station-meteo-locale`. Lis d'abord
> `docs/00-index.md`, `docs/03-system-architecture.md` (§3.6.3), puis
> `docs/06-module-specs/M4-storage-donnees.md` et `M9-exploitation-securite.md`.
> Respecte les contrats existants : `contracts/telemetry-v1.schema.json`,
> `pyproject.toml`, `Makefile`. Écris les tests avant de considérer la tâche
> finie, exécute la commande de vérification de la carte, et termine par un
> résumé : fichiers créés, tests exécutés avec leur sortie, écarts éventuels
> avec la spec.

**Garde-fous à rappeler à chaque tâche :**

1. Ne pas changer un contrat (`contracts/`, DDL, routes) sans le signaler
   explicitement et sans ADR.
2. Toute donnée fabriquée porte `src="sim"` ; toute lecture ML précise son
   `src` ; aucune métrique mixte.
3. Pas de secret, pas de `print` de debug, pas de dépendance non justifiée.
4. Une valeur manquante reste manquante : jamais de `0`, de moyenne ou de
   remplissage silencieux.
5. Si la spec est ambiguë, choisir l'option la plus simple, l'écrire dans le
   résumé, et ne pas inventer une capacité.
6. Les tests ne doivent dépendre ni du réseau, ni d'un broker réel, ni de
   l'heure courante (horloge injectée).

## 7.6 Traçabilité finale

| Incrément | Tâches | Porte de sortie | Capacités couvertes |
|---|---|---|---|
| I0 | T-001 → T-003 | démarrage machine vierge | CAP-03, CAP-09 |
| I1 | T-004 → T-010 | mesure simulée visible en < 30 s, sans doublon | CAP-01*, CAP-02, CAP-03, CAP-04, CAP-08 |
| I2 | T-011 → T-014 | 30 min de mesures sans trou + reprise après coupure | CAP-01, CAP-02, CAP-10 |
| I3 | T-015 → T-017 | comparaison avec biais et âge, dégradation propre | CAP-05 |
| I4 | T-018 → T-022 | skill score par horizon + refus motivé | CAP-06, CAP-12 |
| I5 | T-023 → T-026 | 1 alerte sur front, 0 sur conditions stables | CAP-07, CAP-11 |
| I6 | T-027 → T-030 | démo de 10 min, dépôt publiable | CAP-09 |

\* CAP-01 est simulée en I1 et réelle en I2 : la colonne `src` rend la
distinction explicite, conformément à ADR-0008.
