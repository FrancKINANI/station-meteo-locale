PRAGMA journal_mode = WAL;
PRAGMA busy_timeout = 5000;
PRAGMA foreign_keys = ON;

CREATE TABLE IF NOT EXISTS stations (
  id TEXT PRIMARY KEY, name TEXT, lat REAL, lon REAL,
  altitude_m REAL NOT NULL, timezone TEXT NOT NULL, created_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS observations (
  id INTEGER PRIMARY KEY,
  station_id TEXT NOT NULL REFERENCES stations(id),
  boot_id TEXT NOT NULL,
  seq INTEGER NOT NULL,
  ts_utc TEXT NOT NULL,
  received_at TEXT NOT NULL,
  src TEXT NOT NULL CHECK (src IN ('real','sim')),
  temperature_c REAL, humidity_pct REAL,
  pressure_hpa REAL,
  pressure_msl_hpa REAL,
  lux REAL,
  light_adc_raw INTEGER, light_relative REAL,
  rain_mm REAL, rain_detected INTEGER, rain_plate_adc INTEGER,
  rssi_dbm INTEGER, quality_flags TEXT,
  raw_json TEXT NOT NULL,
  UNIQUE (station_id, boot_id, seq)
);
CREATE INDEX IF NOT EXISTS idx_obs_ts ON observations (station_id, ts_utc);
CREATE INDEX IF NOT EXISTS idx_obs_src_ts ON observations (src, ts_utc);

CREATE TABLE IF NOT EXISTS external_forecasts (
  id INTEGER PRIMARY KEY,
  station_id TEXT NOT NULL, source TEXT NOT NULL,
  fetched_at TEXT NOT NULL, valid_at TEXT NOT NULL,
  temperature_c REAL, humidity_pct REAL, pressure_msl_hpa REAL,
  precip_mm REAL, precip_prob_pct REAL, weather_code INTEGER,
  UNIQUE (station_id, source, fetched_at, valid_at)
);

CREATE TABLE IF NOT EXISTS local_forecasts (
  id INTEGER PRIMARY KEY,
  station_id TEXT NOT NULL, issued_at TEXT NOT NULL, valid_at TEXT NOT NULL,
  target TEXT NOT NULL CHECK (target IN ('temperature_c','pressure_msl_hpa','rain')),
  horizon_h INTEGER NOT NULL, value REAL, prob REAL,
  model_version TEXT NOT NULL, src TEXT NOT NULL,
  UNIQUE (station_id, issued_at, valid_at, target, model_version)
);

CREATE TABLE IF NOT EXISTS alerts (
  id INTEGER PRIMARY KEY, station_id TEXT NOT NULL,
  type TEXT NOT NULL, severity TEXT NOT NULL,
  state TEXT NOT NULL,
  key TEXT NOT NULL,
  raised_at TEXT NOT NULL, resolved_at TEXT,
  acked_at TEXT, evidence_json TEXT NOT NULL,
  UNIQUE (key, raised_at)
);

CREATE TABLE IF NOT EXISTS events (
  id INTEGER PRIMARY KEY, ts_utc TEXT NOT NULL,
  level TEXT NOT NULL, source TEXT NOT NULL, code TEXT NOT NULL,
  message TEXT, meta_json TEXT
);

CREATE TABLE IF NOT EXISTS model_versions (
  version TEXT PRIMARY KEY, trained_at TEXT NOT NULL,
  horizon_h INTEGER NOT NULL, target TEXT NOT NULL,
  model_family TEXT NOT NULL,
  train_src TEXT NOT NULL, eval_src TEXT NOT NULL,
  train_period TEXT NOT NULL, eval_period TEXT NOT NULL,
  metrics_json TEXT NOT NULL, artifact_path TEXT NOT NULL, active INTEGER NOT NULL
);
