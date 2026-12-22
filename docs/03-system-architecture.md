# 3. System Architecture

## 3.1 Drivers architecturaux

L'architecture est contrainte par des exigences de qualité (QA), pas par la
beauté du diagramme. Chaque décision des ADR répond à un de ces drivers.

| ID | Driver | Mesure | Conséquence architecturale |
|---|---|---|---|
| QA-1 | Extensibilité capteurs | Ajouter une grandeur en < 1 h, sans modifier l'ingestion | Payload tolérant (`extra`), colonne JSON, contrat versionné |
| QA-2 | Fiabilité de collecte | 0 perte sur coupure réseau de 5 min, ≥ 95 % de couverture 72 h | Tampon NVS côté ESP32, QoS 1, insertion idempotente |
| QA-3 | Latence | p95 capteur → interface < 30 s | Ingestion en continu, pas de batch, rafraîchissement borné |
| QA-4 | Coût et autonomie de décision | 0 € de service, cible matérielle ≤ 60 € | SQLite, Open-Meteo, frontend natif sans build, MQTT |
| QA-5 | Traçabilité | 100 % des mesures étiquetées, métriques séparées | Champ `src` obligatoire, badge UI, filtres ML |
| QA-6 | Exploitabilité | Démarrage en 3 commandes, sauvegarde = copie de fichier | Un dépôt, un venv, un docker-compose minimal |
| QA-7 | Testabilité sans matériel | Chaîne complète démontrable hors station | Simulateur de bout en bout + rejeu MQTT |
| QA-8 | Sécurité minimale crédible | Aucun secret publié, aucun port exposé publiquement | Auth broker, ACL, API lecture seule, frontend sans secret |
| QA-9 | Compréhension de l'interface | Un étudiant doit pouvoir lire et modifier le frontend sans framework | HTML/CSS/JS natifs, modules ES, aucune étape de build |

## 3.2 Niveau 1 — Contexte

```mermaid
flowchart LR
    U["Observateur / décideur local"] -->|"consulte"| SYS["Station météo locale<br/>intelligente"]
    DEV["Mainteneur / évaluateur"] -->|"configure, rejoue, évalue"| SYS
    ENV["Environnement du site<br/>(air, lumière, pluie)"] -->|"grandeurs physiques"| SYS
    WX["Open-Meteo<br/>(prévisions régionales,<br/>optionnel Internet)"] -->|"JSON horaire"| SYS
    SYS -.->|"alertes pluie (optionnel Internet)"| TG["Telegram"]
    SYS -->|"mesures, prévisions, alertes"| U
```

Frontières : le système possède l'acquisition, le transport, le stockage,
l'analyse et la présentation. Il **ne possède pas** la prévision régionale
(fournie) et **n'agit pas** sur le monde physique. Le cœur du système
fonctionne sur le réseau local sans Internet ; Open-Meteo et Telegram sont des
intégrations optionnelles (ADR-0016).

## 3.3 Niveau 2 — Conteneurs

```mermaid
flowchart TB
    subgraph BROWSER["Navigateur (poste de l'utilisateur)"]
        FE["MOD-6 Frontend web<br/>HTML + CSS + JS natifs<br/>modules ES, sans build"]
    end

    subgraph EDGE["Bord (site)"]
        FW["MOD-1 Firmware ESP32<br/>Arduino C++<br/>capteurs + tampon NVS"]
        WOK["Wokwi / simulateur<br/>MOD-2"]
    end

    subgraph PLATFORM["Plateforme locale (poste portable Linux — Omarchy / Arch)"]
        BRK["Broker Mosquitto<br/>auth + ACL"]
        ING["MOD-3 Worker d'ingestion<br/>MQTT → validation → DB"]
        DB[("MOD-4 SQLite<br/>observations, prévisions, alertes")]
        API["MOD-5 API FastAPI<br/>lecture + connecteurs<br/>+ fichiers statiques"]
        ML["MOD-7 Prévision locale<br/>entraînement + service"]
        ALR["MOD-8 Moteur d'alertes<br/>règles + état"]
    end

    FW -->|"Wi-Fi local + MQTT QoS1<br/>telemetry v1"| BRK
    WOK -->|"MQTT QoS1 sim"| BRK
    BRK -->|"abonnement"| ING
    ING -->|"INSERT idempotent"| DB
    API -->|"SELECT / agrégats"| DB
    API -.->|"HTTPS optionnel"| WX["Open-Meteo"]
    ML -->|"features"| DB
    ML -->|"artefacts + scores"| DB
    ALR -->|"lit mesures + prévisions"| DB
    ALR -.->|"notifie (optionnel)"| TG["Telegram"]
    FE -->|"HTTP/JSON<br/>même origine"| API
```

Points d'architecture :

- **Le poste portable Linux est le serveur local actif** (ADR-0016) : il
  regroupe le broker, l'ingestion, SQLite, l'API, le frontend et les services
  d'analyse/alertes/ML. Le Raspberry Pi 5 est une cible future optionnelle
  différée, sans dépendance active. Le réseau local supporte deux scénarios :
  ESP32 + poste sur le même routeur Wi-Fi, ou poste en hotspot avec l'ESP32
  connecté dessus.
- **Le cœur est hors ligne par défaut** : seule la chaîne locale est requise
  pour acquérir, stocker, servir et afficher. Open-Meteo et Telegram sont des
  intégrations optionnelles dépendantes d'Internet qui dégradent proprement.
- **Le frontend ne parle qu'à l'API** : jamais à SQLite, jamais au broker. Un
  seul chemin de lecture, testable, versionné.
- **L'API sert aussi les fichiers statiques du frontend** en mode nominal : une
  seule origine, donc aucune configuration CORS à défendre. Le mode « frontend
  seul » existe pour travailler l'interface isolément (§3.8).
- **L'alerte vit côté plateforme**, pas dans le firmware : les règles évoluent
  sans reflasher, et l'historique est disponible.
- **L'ingestion et l'API sont deux processus** partageant `services/common`
  (modèles SQLAlchemy, config, validation). Un crash d'API n'arrête pas la
  collecte.

### Répartition des responsabilités (non négociable)

| Composant | Responsable de | N'est pas responsable de |
|---|---|---|
| Frontend (MOD-6) | Affichage, interactions, état de chargement, messages d'erreur, badges de provenance | Calcul métier, agrégation lourde, accès base, secrets |
| API (MOD-5) | Contrats JSON, agrégats, comparaison, service des modèles, validation d'entrée, limitation de débit, fichiers statiques | Décider d'une alerte, écrire une mesure, entraîner un modèle en ligne |
| Ingestion (MOD-3) | Validation du contrat, normalisation, persistance idempotente | Interpréter les mesures, notifier |
| ML (MOD-7) | Features, entraînement, artefacts, métriques, inférence | Exposer du JSON au navigateur, décider d'alerter |
| Alertes (MOD-8) | Règles, machine à états, preuves, notification | Modifier les mesures, servir des pages |
| Firmware (MOD-1) | Acquisition, horodatage, tampon, publication | Conversion MSL, décision d'alerte, présentation |

## 3.4 Niveau 3 — Composants internes

### Worker d'ingestion (MOD-3)

```mermaid
flowchart LR
    B["mqtt client<br/>paho, reconnexion auto"] --> V["Validator<br/>jsonschema v1 + plages"]
    V -->|invalide| DLQ["journal + compteur<br/>(pas de perte silencieuse)"]
    V -->|valide| N["Normalizer<br/>UTC, MSL conditionnelle, arrondis"]
    N --> W["Repository<br/>INSERT ON CONFLICT DO NOTHING"]
    W --> D[("SQLite WAL")]
    N --> E["Event emitter<br/>health, gap, sensor_fault"]
    E --> D
```

Détails qui comptent :

- **Idempotence** : identité `(station_id, boot_id, seq)`, indépendante de
  l'horloge (ADR-0014). QoS 1 livre au moins une fois ; le doublon est
  éliminé en base, pas en mémoire.
- **Normalisation de la pression** : si un baromètre local publie une pression
  absolue, la plateforme peut calculer `pressure_msl_hpa` à partir de
  `STATION_ALTITUDE_M` (ADR-0012). Aucun baromètre n'étant identifié dans
  l'inventaire actuel, les champs de pression locale restent absents/nuls ; les
  prévisions Open-Meteo restent dans leur flux distinct.
- **Horloge** : `ts_utc` vient de l'appareil (NTP). Si l'écart avec l'horodatage
  serveur dépasse ±120 s, la mesure est stockée mais marquée `clock_skew` et
  `received_at` fait foi pour l'affichage (ADR-0011). L'horodatage n'entre pas
  dans l'identité : une dérive d'horloge ne crée donc jamais de doublon.
- **Tampon de reconnexion** : à la reconnexion, l'ESP32 vide sa file NVS ; les
  messages arrivent avec des `ts_utc` anciens et leur identité d'origine
  (`boot_id`, `seq`) : ils ne sont jamais réinsérés deux fois.

### API (MOD-5)

| Composant | Rôle | Dépendance |
|---|---|---|
| `routers/observations` | Séries, dernière valeur, agrégats | Repository |
| `routers/forecast` | Prévisions locales servies | Registry de modèles |
| `routers/external` | Prévisions Open-Meteo stockées | Connecteur + cache |
| `routers/alerts` | Liste, acquittement | Moteur d'alertes |
| `routers/health` | Broker, DB, âge de la dernière mesure, modèles | Tous |
| `connectors/open_meteo` | Fetch, mapping des codes météo, retry | httpx |
| `scheduler` | Rafraîchissement API (30 min), entraînement (nuit), purge | — |
| `static` | Sert `frontend/` sur `/` | `FRONTEND_DIR` |

L'API est **en lecture** pour les données ; seules exceptions : `POST
/alerts/{id}/ack` et les déclencheurs internes d'entraînement. Pas d'écriture
d'observation via REST : une seule voie d'écriture (MQTT → ingestion), donc un
seul contrat à défendre.

### Frontend (MOD-6)

```mermaid
flowchart LR
    subgraph NAV["Navigateur"]
        IDX["index.html<br/>coquille + navigation"] --> RT["views/realtime.js"]
        IDX --> HI["views/history.js"]
        IDX --> MO["views/models.js"]
        RT --> APIJS["api.js<br/>fetch, timeout, erreurs"]
        HI --> APIJS
        MO --> APIJS
        RT --> CH["charts.js<br/>SVG natif"]
        HI --> CH
        RT --> POLL["poll.js<br/>rafraîchissement borné"]
        RT --> FMT["format.js<br/>UTC→local, unités, badges"]
    end
    APIJS -->|"HTTP/JSON"| FAST["FastAPI<br/>MOD-5"]
```

Règles de conception :

- Modules ES natifs, aucune étape de build, aucun CDN : le code livré est le
  code exécuté.
- Graphiques en SVG généré (`charts.js`) : suffisant pour des séries de 10 000
  points, sans dépendance. Limite assumée : pas de zoom/pan en v1 ; la plage se
  choisit par requête.
- `poll.js` : un seul timer par vue, 5 s minimum, pause quand l'onglet est
  masqué (`document.visibilityState`), arrêt après 3 erreurs consécutives.
- Toute erreur API devient un état lisible : « API injoignable », « données
  indisponibles », avec conservation de la dernière valeur connue et de son
  horodatage.

### Prévision locale (MOD-7)

Progression expérimentale explicite (ADR-0006) : chaque étape doit battre la
précédente sur un test **chronologiquement séparé**, sinon elle n'est pas
retenue.

```mermaid
flowchart LR
    D[("observations")] --> F["Dataset builder<br/>fenêtres glissantes, deltas"]
    X[("prévisions externes")] --> F
    F --> S["Séparation temporelle<br/>train / validation / test<br/>walk-forward"]
    S --> E1["Étape 1<br/>persistance"]
    S --> E2["Étape 2<br/>Ridge"]
    S --> E3["Étape 3<br/>HistGradientBoosting<br/>(si justifié)"]
    E1 --> EV["Évaluation<br/>MAE, RMSE, biais,<br/>skill score, Brier"]
    E2 --> EV
    E3 --> EV
    EV --> REG["Registry<br/>artefact + metadata JSON<br/>+ provenance et périodes"]
    REG --> API
```

Règle de service : un modèle n'est servi que si son artefact existe, que son
jeu d'entraînement est suffisant (`ML_MIN_DAYS`, couverture), que sa provenance
`src` correspond aux données d'inférence, et que son erreur de validation est
meilleure que la persistance à l'horizon demandé ; sinon l'API répond
`available: false` avec la raison.

### Alertes (MOD-8)

Règles physiques + machine à états (ADR-0010). La distinction sémantique est
essentielle :

| Signal | Ce que c'est | Ce que ce n'est pas |
|---|---|---|
| `rain_detected` | eau présente sur la surface du capteur | une hauteur de pluie |
| `rain_mm` | un cumul, **uniquement** si un pluviomètre calibré existe | une intensité déduite d'un capteur binaire |
| `rain_probable` | une estimation expérimentale combinant tendance de pression, humidité et écart au point de rosée | une prévision déterministe |
| `external_rain` | probabilité d'un modèle régional | une observation locale |

## 3.5 Flux — séquences

### Mesure → interface

```mermaid
sequenceDiagram
    participant S as ESP32
    participant B as Mosquitto
    participant I as Ingestion
    participant D as SQLite
    participant A as API
    participant F as Frontend

    S->>S: lecture capteurs (60 s)
    S->>S: horodatage NTP UTC
    S->>B: PUBLISH meteo/st/measurements QoS1
    B->>I: message
    I->>I: validation + normalisation MSL
    I->>D: INSERT ... ON CONFLICT DO NOTHING
    F->>A: GET /api/v1/observations/latest (5 s)
    A->>D: SELECT dernière mesure
    A-->>F: JSON + provenance
    F->>F: rendu (badge sim/real, âge)
```

### Coupure réseau et reprise

```mermaid
sequenceDiagram
    participant S as ESP32
    participant B as Mosquitto
    participant I as Ingestion
    S->>B: connexion perdue
    S->>S: tampon NVS (max 500 messages complets)
    S->>B: reconnexion
    S->>B: PUBLISH messages tamponnés (boot_id + seq d'origine)
    B->>I: rafale
    I->>I: déduplication par (station_id, boot_id, seq)
    I-->>I: événement gap si seq discontinu pour un même boot
```

### Prévision et alerte

```mermaid
sequenceDiagram
    participant C as Scheduler
    participant X as Open-Meteo
    participant A as API
    participant M as ML
    participant E as Alertes
    participant T as Telegram

    C->>X: GET forecast (30 min)
    X-->>C: JSON horaire
    C->>A: stockage prévisions externes
    C->>M: entraînement/inférence (nuit + horaire)
    M->>M: features → modèle → prévision +3 h
    M->>A: prévisions locales + scores
    E->>A: lit mesures + prévisions
    E->>E: évalue règles, hystérésis, cooldown
    alt risque confirmé
        E->>T: notification (niveau, justification)
    end
```

## 3.6 Contrats

### 3.6.1 Qui parle à qui, avec quel contrat

| Lien | Contrat | Versionné | Validé par |
|---|---|---|---|
| Firmware → broker | MQTT `telemetry-v1` (JSON) | `schema_version: 1` + JSON Schema | MOD-1 (client), MOD-3 (serveur) |
| Broker → ingestion | même message, QoS 1, au moins une fois | idem | MOD-3 |
| Ingestion → base | `INSERT` idempotent sur `(station_id, boot_id, seq)` | DDL | MOD-4 |
| Base → API | requêtes SQL + modèles Pydantic | routes `/api/v1` | MOD-5 |
| API → frontend | JSON, codes HTTP, erreurs normalisées | `/api/v1` + `/health` | MOD-6 (client), MOD-5 (contrat) |
| ML → API | artefact + `metadata.json` + métriques | `model_version` | MOD-7 |
| Alertes → notification | payload Telegram (texte) + ligne `alerts` | — | MOD-8 |
| Frontend → API | sous-ensemble des routes §3.6.3 | — | MOD-6 |

### 3.6.2 MQTT

| Topic | Direction | QoS | Retained | Charge |
|---|---|---|---|---|
| `meteo/{station_id}/measurements` | station → plateforme | 1 | non | `telemetry-v1` |
| `meteo/{station_id}/status` | station → plateforme | 1 | oui | `{"online":true,"fw":"0.1.0","boot_id":"a1b2c3d4"}` (LWT `online:false`) |
| `meteo/{station_id}/cmd` | plateforme → station | 1 | non | `{"action":"set_interval","value_s":30}` |

Règles : `station_id` en `[a-z0-9-]{1,32}` ; un message > 4 Ko est rejeté
(loggé) ; `schema_version` inconnu → rejet loggé, jamais d'insertion partielle.

Contrat de charge utile (extrait ; source de vérité :
`contracts/telemetry-v1.schema.json`) :

```json
{
  "schema_version": 1,
  "station_id": "st-meteo-01",
  "boot_id": "a1b2c3d4",
  "seq": 421,
  "ts_utc": "2026-12-10T11:02:03Z",
  "ts_uptime_ms": 3723000,
  "src": "real",
  "fw": "0.1.0",
  "measurements": {
    "temperature_c": 4.2, "humidity_pct": 87.5,
    "pressure_hpa": null, "lux": null,
    "light_adc_raw": 1430, "light_relative": null,
    "rain_detected": null, "rain_plate_adc": 2170,
    "rain_mm": null, "gas_adc_raw": null
  },
  "quality": {"rssi_dbm": -62, "read_errors": 0, "sensor_status": "ok"}
}
```

Le canal gaz est exposé uniquement par le champ optionnel **`gas_adc_raw`**
(entier 0–4095, code ADC brut du module MQ-135 via le diviseur TP3 sur GPIO34,
ADR-0017). Aucune concentration en ppm, aucun indice de qualité d'air et aucune
unité ne sont définis : `gas_adc_raw` reste null/absent tant que l'identité
physique, l'alimentation, la tension AO et le diviseur ne sont pas vérifiés.
`quality.sensor_health.gas` peut signaler `pending_identification` ou
`disabled` avant validation. Le contrat distingue les mesures physiques de la
pression locale (absente aujourd'hui) des prévisions Open-Meteo, stockées dans
un flux séparé ; `lux` exige une calibration photométrique, et
`light_relative` une calibration locale documentée. Le module de pluie expose
`rain_detected`/`rain_plate_adc` mais jamais de mm.

**Identité d'un message** : `(station_id, boot_id, seq)`. Voir ADR-0014 pour la
justification et la migration. `ts_utc` reste une donnée : deux mesures
légitimes peuvent partager une seconde, et une correction NTP ne doit jamais
créer de doublon.

### 3.6.3 HTTP (API locale, v1)

`/health` est la seule route non versionnée (ops + bandeau de santé). Toutes
les autres sont préfixées `/api/v1`. Colonne « Frontend » : route consommée
par l'interface.

| Méthode | Route | Réponse | Frontend | Notes |
|---|---|---|---|---|
| GET | `/health` | état broker, DB, âge dernière mesure, modèles | oui | utilisé par le bandeau santé |
| GET | `/api/v1/observations/latest?station_id=` | dernière mesure + `age_s` | oui | 404 si aucune |
| GET | `/api/v1/observations?from=&to=&agg=raw\|5m\|1h&src=` | série | oui | plafond 10 000 points |
| GET | `/api/v1/observations/stats?window=24h` | min/max/moy, couverture, trous | oui | panneau « qualité » |
| GET | `/api/v1/external/forecast?hours=12` | prévision stockée + `age_s` | oui | jamais d'appel réseau synchrone |
| GET | `/api/v1/local/forecast?horizons=1,2,3` | prévisions + métriques + `available` | oui | refus explicite si modèle absent |
| GET | `/api/v1/comparison?hours=6` | mesures vs API alignées + biais | oui | calcul serveur |
| GET | `/api/v1/alerts?state=active` | alertes + justification | oui | |
| POST | `/api/v1/alerts/{id}/ack` | 204 | oui | idempotent |

Contraintes transverses : lecture seule côté données, CORS limité à une
liste explicite (`CORS_ORIGINS`, vide par défaut), rate limit simple (token
bucket par IP), erreurs au format `{"error": {"code","message"}}`.

### 3.6.4 Modèle de données

Schéma **cible** (le DDL implémenté par T-002 dans `services/common/schema.sql`
reste la référence exécutable ; la colonne `gas_adc_raw` ajoutée au contrat par
ADR-0017 y sera portée par la migration de T-008) :

```sql
CREATE TABLE stations (
  id TEXT PRIMARY KEY, name TEXT, lat REAL, lon REAL,
  altitude_m REAL NOT NULL, timezone TEXT NOT NULL, created_at TEXT NOT NULL
);

CREATE TABLE observations (
  id INTEGER PRIMARY KEY,
  station_id TEXT NOT NULL REFERENCES stations(id),
  boot_id TEXT NOT NULL,               -- identité (ADR-0014)
  seq INTEGER NOT NULL,                -- identité
  ts_utc TEXT NOT NULL,                -- donnée, ISO 8601 UTC
  received_at TEXT NOT NULL,           -- horodatage serveur
  src TEXT NOT NULL CHECK (src IN ('real','sim')),
  temperature_c REAL, humidity_pct REAL,
  pressure_hpa REAL,                   -- absolue ; nullable, aucun capteur actuel
  pressure_msl_hpa REAL,               -- dérivée uniquement d'une pression mesurée
  lux REAL,                            -- nullable ; lux calibrés uniquement
  light_adc_raw INTEGER, light_relative REAL,
  rain_mm REAL, rain_detected INTEGER, rain_plate_adc INTEGER,
  gas_adc_raw INTEGER,                 -- nullable ; code ADC brut MQ-135 (ADR-0017), jamais une concentration
  rssi_dbm INTEGER, quality_flags TEXT, -- CSV: null_sensor, clock_skew…
  raw_json TEXT NOT NULL,
  UNIQUE (station_id, boot_id, seq)
);
CREATE INDEX idx_obs_ts ON observations (station_id, ts_utc);
CREATE INDEX idx_obs_src_ts ON observations (src, ts_utc);

CREATE TABLE external_forecasts (
  id INTEGER PRIMARY KEY,
  station_id TEXT NOT NULL, source TEXT NOT NULL,  -- 'open-meteo'
  fetched_at TEXT NOT NULL, valid_at TEXT NOT NULL,
  temperature_c REAL, humidity_pct REAL, pressure_msl_hpa REAL,
  precip_mm REAL, precip_prob_pct REAL, weather_code INTEGER,
  UNIQUE (station_id, source, fetched_at, valid_at)
);

CREATE TABLE local_forecasts (
  id INTEGER PRIMARY KEY,
  station_id TEXT NOT NULL, issued_at TEXT NOT NULL, valid_at TEXT NOT NULL,
  target TEXT NOT NULL CHECK (target IN ('temperature_c','pressure_msl_hpa','rain')),
  horizon_h INTEGER NOT NULL, value REAL, prob REAL,
  model_version TEXT NOT NULL, src TEXT NOT NULL,
  UNIQUE (station_id, issued_at, valid_at, target, model_version)
);

CREATE TABLE alerts (
  id INTEGER PRIMARY KEY, station_id TEXT NOT NULL,
  type TEXT NOT NULL, severity TEXT NOT NULL,   -- info|warning|critical
  state TEXT NOT NULL,                          -- pending|active|resolved
  key TEXT NOT NULL,                            -- déduplication logique
  raised_at TEXT NOT NULL, resolved_at TEXT,
  acked_at TEXT, evidence_json TEXT NOT NULL,
  UNIQUE (key, raised_at)
);

CREATE TABLE events (   -- observabilité : gaps, erreurs capteur, DLQ
  id INTEGER PRIMARY KEY, ts_utc TEXT NOT NULL,
  level TEXT NOT NULL, source TEXT NOT NULL, code TEXT NOT NULL,
  message TEXT, meta_json TEXT
);

CREATE TABLE model_versions (
  version TEXT PRIMARY KEY, trained_at TEXT NOT NULL,
  horizon_h INTEGER NOT NULL, target TEXT NOT NULL,
  model_family TEXT NOT NULL,          -- persistence|ridge|hgb
  train_src TEXT NOT NULL, eval_src TEXT NOT NULL,
  train_period TEXT NOT NULL, eval_period TEXT NOT NULL,
  metrics_json TEXT NOT NULL, artifact_path TEXT NOT NULL, active INTEGER NOT NULL
);
```

Rétention : observations brutes conservées (volume négligeable : ~1 500
lignes/jour) ; prévisions externes purgées à 30 jours ; événements à 90 jours.

### 3.6.5 Frontend — consommation et états

| État | Source | Rendu exigé |
|---|---|---|
| Chargement | requête en cours | squelette, jamais de valeurs à zéro |
| Nominal | 200 | valeurs + `age_s` + badge provenance |
| Donnée absente | `null` / 404 | « — » + explication |
| API indisponible | erreur réseau ou 5xx | bandeau « API injoignable », dernière valeur horodatée |
| Modèle absent | `available:false` | raison affichée (`insufficient_data`, `no_active_model`, `stale_model`, `src_mismatch`) |
| Station muette | `age_s` > 600 | badge « hors ligne » rouge |
| Frontend seul (port 8080) | origine différente | dépend de `CORS_ORIGINS` ; erreur CORS documentée |

## 3.7 Bord — électronique et responsabilités

La conception électronique proposée, le diagramme et les risques de brochage
sont documentés dans [MOD-1](06-module-specs/M1-firmware-acquisition.md). Les
broches ci-dessous sont l'affectation de travail issue de TP3 (ADR-0017) ; elles
restent à vérifier sur la carte exacte et au multimètre avant tout raccordement
alimenté. Aucune connexion n'est déclarée validée.

| Signal | Composant | GPIO de travail | Rôle / statut |
|---|---|---|---|
| DATA | DHT11 | GPIO4 | Température + HR ; entrée/sortie numérique, pull-up vers 3,3 V si nécessaire ; variante/alimentation à vérifier |
| Point milieu | LDR + résistance fixe | GPIO32 / ADC1 | Pont diviseur obligatoire ; code ADC brut puis indice relatif calibré ; pas des lux ; vérifier tension dans les limites ADC |
| AO | MQ-135 (module gaz) | GPIO34 / ADC1 via diviseur de tension TP3 | Code ADC brut `gas_adc_raw` uniquement ; **diviseur TP3 obligatoire**, identité/alimentation/tension AO à vérifier ; jamais de concentration ni de 5 V direct |
| DO | Module de pluie (MH-RD) | GPIO27 | Détection binaire au seuil réglable ; polarité eau/sèche à vérifier ; jamais des mm |
| LED témoin | GPIO26 (table TP3) **ou** GPIO2 (`LED_PIN 2` exemple firmware) | conflit documenté | Ne pas choisir silencieusement ; trancher physiquement avant firmware |
| Pression | aucun capteur | aucun | `pressure_hpa`/`pressure_msl_hpa` null/absents |

Le schéma de principe, la formule du pont LDR, les composants complémentaires
(résistance de pont, éventuel pull-up, diviseur TP3, découplage) et les limites
des capteurs sont dans MOD-1. Sur ESP32 classique, GPIO34–39 sont entrée seule
et ADC1 évite les restrictions ADC2 en usage Wi-Fi ; GPIO32 et GPIO34 sont sur
ADC1 (confirmer la famille exacte de la carte avant de retenir le brochage).
Aucun GPIO ESP32 ne reçoit plus de 3,3 V : les entrées ne sont pas tolérantes
au 5 V. Alimenter les modules au niveau validé et mesurer AO/DO/DATA sans les
raccorder ; l'AO du MQ-135 passe par le diviseur TP3 et toute sortie
susceptible de dépasser 3,3 V nécessite une adaptation calculée et testée. Les
signaux filaires des capteurs partagent GND avec l'ESP32. Le poste portable et
l'ESP32 communiquent par Wi-Fi/MQTT : pas de lien de masse poste↔ESP32 dans
cette topologie.

**Répartition.** ESP32 : drivers indépendants, acquisition, validation,
horodatage UTC, identité `(station_id, boot_id, seq)`, diagnostics, provenance,
tampon NVS, reconnexion et MQTT. **Poste portable Linux (Omarchy / Arch)** :
Mosquitto, worker d'ingestion, validation de contrat, SQLite, API FastAPI,
frontend natif et services d'analytique, d'alertes et de ML (ADR-0016). Le
Raspberry Pi 5 est différé optionnel. Le firmware ne calcule pas la pression
MSL et ne décide pas des alertes.

**Disponibilité actuelle.** DHT11 fournit T/HR avec résolution de 1 °C/1 %RH
et précision typique de l'ordre de ±2 °C/±4 %RH selon fiche ; ses limites
empêchent de revendiquer la cible O2 sans comparaison. Le module de pluie
détecte l'eau sur sa plaque : DO est un état binaire selon seuil réglable
(polarité à vérifier), AO éventuel un signal analogique d'état de plaque ; ils
ne mesurent jamais des mm. La LDR fournit une réponse relative dépendante du
diviseur, du spectre et de la calibration. Le MQ-135 fournit au mieux un code
ADC brut (`gas_adc_raw`) après vérification électrique ; ce n'est ni une
concentration ni une qualité d'air calibrée. Aucun baromètre n'étant recensé,
pression absolue et MSL restent nulles/absentes.

Choix conservés : 60 s d'échantillonnage nominal, lecture tolérante avec nulls,
aucune veille profonde en v1. `rain_mm` reste réservé à un pluviomètre adapté
calibré. La précision et les plages détaillées sont dans MOD-1.

## 3.8 Modes d'exécution

| Mode | Usage | Origine du frontend | Composants actifs |
|---|---|---|---|
| `api` (nominal) | développement, démo sur poste local | servie par FastAPI sur `/` | Mosquitto + ingestion + API + frontend |
| `frontend-dev` | travail isolé sur l'interface | `python -m http.server :8080` | Mosquitto + ingestion + API + serveur statique |
| `local` | station réelle ESP32 + services sur poste portable Linux | servie par FastAPI sur `/` | Mosquitto + ingestion + API + SQLite sur le poste local |
| `sim-only` | sans matériel | comme `api` | rejeu `sim` à la place du firmware |

Aucune différence de code entre modes : uniquement `.env` et la commande de
lancement. Le mode `frontend-dev` exige `CORS_ORIGINS=http://localhost:8080` ;
c'est le seul cas où CORS est configuré.

### 3.8.1 Réseau local et fonctionnement hors ligne (ADR-0016)

| Scénario | Topologie | Vérification attendue |
|---|---|---|
| Routeur Wi-Fi partagé | ESP32 et poste portable connectés au même routeur local | L'ESP32 joint l'IP locale du poste sur le port MQTT authentifié |
| Hotspot du poste | Le poste crée un point d'accès Wi-Fi ; l'ESP32 s'y connecte | Même chemin MQTT, sans routeur ni Internet ; IP du poste stable sur le hotspot |

Le broker reste lié au réseau local avec authentification/ACL (ADR-0009), sans
exposition publique ni redirection de port. L'API est liée à `127.0.0.1` par
défaut en développement ; pour consulter le dashboard depuis un autre appareil
du réseau local/hotspot, elle peut être liée explicitement à l'interface locale
du poste avec pare-feu, jamais exposée à Internet. La chaîne cœur fonctionne
sans Internet ; Open-Meteo et Telegram sont optionnels et ne bloquent ni
l'acquisition, ni la persistance, ni l'affichage local.

Pas de reverse proxy, pas de bundler, pas de CDN : chaque couche ajoutée doit
avoir une raison écrite.

## 3.9 Modes de défaillance

| Panne | Détection | Effet visible | Mitigation |
|---|---|---|---|
| Wi-Fi perdu | reconnexion, LED | aucune mesure pendant la coupure | tampon NVS 500 messages, rejeu au retour |
| Hotspot/routeur local arrêté | échec de connexion ESP32 | collecte en tampon côté ESP32 | redémarrer le réseau local ; reprise automatique ; tampon NVS |
| Poste local en veille/éteint | absence de broker/ingestion | station tamponne ; dashboard indisponible | configuration alimentation/veille, relance des services, tampon NVS |
| Broker arrêté | `/health`, LWT | bandeau « station hors ligne » | `restart: unless-stopped`, reconnexion auto |
| Base verrouillée | exception SQLAlchemy | ingestion ralentie | WAL + `busy_timeout=5000`, retry borné |
| Internet absent | erreurs HTTP externes | comparaison externe figée/indisponible, notifications distantes désactivées | cœur local inchangé ; dernière prévision avec âge ; alerte persistée dans l'interface |
| Open-Meteo indisponible / quota | HTTP ≠ 200, timeout | comparaison figée | cache 30 min, âge affiché, retry exponentiel |
| Horloge ESP32 fausse | écart `ts_utc`/`received_at` | axe temporel suspect | NTP boot + horaire, flag `clock_skew`, identité insensible à l'horloge |
| Capteur débranché ou lecture ratée | `null`/champ omis + `sensor_health=error` + `read_errors` | trou dans une courbe, `sensor_status=partial` | message partiel, nouvel essai au cycle suivant, événement `sensor_fault` |
| Capteur intermittent ou valeur aberrante (`NaN`, hors plage) | validation du driver et bornes du contrat | seul le canal fautif est omis, jamais `0` ni clampé | rejet + compteur d'erreurs + diagnostic par capteur ; autres capteurs publiés |
| ADC collé à 0/4095 ou bruité | codes bruts + moyenne 8 lectures (DO pluie : majorité 5) | valeur brute sans unité, interprétation limitée | pas de rejet arbitraire sans calibration ; détection ultérieure par analytique ; contrôle électrique T-035 |
| Redémarrage/crash ESP32 (watchdog, brownout, panic) | `# reset_reason=...` au boot, nouveau `boot_id` | `seq` repart à 0, coupure visible | identité `(station_id, boot_id, seq)`, tampon NVS T-015, déduplication serveur |
| API arrêtée | erreur `fetch` | bandeau « API injoignable » | dernière valeur conservée avec horodatage, arrêt du polling après 3 échecs |
| Frontend ouvert en `:8080` sans CORS | erreur CORS console | aucune donnée | message explicite + procédure documentée |
| Modèle absent/périmé | registry | pas de prévision locale | `available:false` + raison, jamais de valeur inventée |
| Double livraison MQTT | `(boot_id, seq)` dupliqué | — | contrainte unique, `ON CONFLICT DO NOTHING` |
| Message malformé | validation JSON Schema | message rejeté | journal + compteur `dlq`, aucune insertion partielle |
| Disque plein | écriture échoue | perte de nouvelles mesures | purge rétention, alerte `disk`, arrêt propre |

## 3.10 Budget de performance et limites

| Opération | Budget | Justification |
|---|---|---|
| Ingestion d'un message | < 10 ms | une insertion + calcul MSL conditionnel (aucun sans pression mesurée) |
| Requête dernière mesure | < 20 ms | index sur `(station_id, ts_utc)` |
| Agrégat 7 jours (5 min) | < 300 ms | agrégation SQL, index, ~2 000 lignes |
| Page frontend (3 vues) | < 1,5 s | 4 appels API + 2 graphiques SVG |
| Rendu d'une courbe 2 000 points | < 100 ms | décimation côté client si nécessaire |
| Entraînement complet | < 60 s | 3 cibles × 3 horizons, ~10⁴ échantillons |
| Rejeu 3 semaines | < 60 s | 30 000 messages publiés en rafale contrôlée |

Capacité de conception : 1 station, 1 mesure/minute, 5 grandeurs, 1 opérateur.
Au-delà (10 stations), SQLite reste viable jusqu'à ~10⁷ lignes ; le passage à
Postgres/Timescale est prévu par ADR-0002 et ne change pas le schéma logique.

## 3.11 Décisions renvoyées aux ADR

| Sujet | ADR |
|---|---|
| MQTT plutôt que HTTP comme voie principale | ADR-0001 |
| SQLite plutôt que Timescale/Influx en v1 | ADR-0002 |
| Deux processus Python + monorepo | ADR-0003 |
| Streamlit (historique, remplacé) | ADR-0004 |
| Open-Meteo plutôt qu'OpenWeather | ADR-0005 |
| Progression persistance → Ridge → GBM | ADR-0006 |
| PlatformIO + Wokwi, mode SIM_MODE | ADR-0007 |
| Étiquette `src` obligatoire | ADR-0008 |
| Secrets et surface d'exposition | ADR-0009 |
| Machine à états d'alerte et anti-rebond | ADR-0010 |
| Gestion du temps et des horloges | ADR-0011 |
| Pression absolue vs MSL | ADR-0012 |
| Frontend HTML/CSS/JS natif, sans framework | ADR-0013 |
| Identité de message `(station_id, boot_id, seq)` | ADR-0014 |
| Inventaire réel, limites de mesure et évolutions compatibles telemetry-v1 | ADR-0015 |
| Poste portable Linux comme serveur local, deux scénarios réseau, cœur hors ligne, Pi 5 différé | ADR-0016 |
| Brochage ESP32 retenu, MQ-135 brut via diviseur TP3, conflit LED à vérifier | ADR-0017 |
