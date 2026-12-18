"""Tests de la configuration et du schéma SQLite (T-002)."""

from __future__ import annotations

import sqlite3
from contextlib import closing

import pytest

from services.common.config import Settings
from services.common.db import backup, connect, db_path, init

EXPECTED_TABLES = {
    "stations",
    "observations",
    "external_forecasts",
    "local_forecasts",
    "alerts",
    "events",
    "model_versions",
}


def test_config_loads_example_and_parses_lists(tmp_env):
    settings = Settings()
    assert settings.station_id == "st-meteo-01"
    assert settings.ml_horizons == [1, 2, 3]
    assert settings.cors_origins == []
    assert settings.station_tz == "Europe/Paris"


def test_config_splits_cors_origins(tmp_env):
    settings = Settings(cors_origins="http://localhost:8080, https://example.test")
    assert settings.cors_origins == ["http://localhost:8080", "https://example.test"]


def test_config_rejects_invalid_altitude(tmp_env):
    with pytest.raises(ValueError):
        Settings(station_altitude_m=0)


def test_config_rejects_invalid_timezone(tmp_env):
    with pytest.raises(ValueError):
        Settings(station_tz="Mars/Olympus")


def test_init_is_idempotent(tmp_env):
    settings = Settings()
    first = init(settings)
    second = init(settings)
    assert first == second

    with closing(connect(first)) as conn:
        tables = {
            row[0]
            for row in conn.execute(
                "SELECT name FROM sqlite_master WHERE type = 'table'"
            )
        }
        station = conn.execute(
            "SELECT id, altitude_m, timezone FROM stations"
        ).fetchone()

    assert EXPECTED_TABLES <= tables
    assert station is not None
    assert tuple(station) == ("st-meteo-01", 35.0, "Europe/Paris")


def test_same_timestamp_is_not_an_identity(tmp_env):
    path = init(Settings())
    row = (
        "st-meteo-01",
        "a1b2c3d4",
        1,
        "2026-12-18T12:00:00Z",
        "2026-12-18T12:00:01Z",
        "real",
        "{}",
    )
    with closing(connect(path)) as conn, conn:
        conn.execute(
            """
            INSERT INTO observations
              (station_id, boot_id, seq, ts_utc, received_at, src, raw_json)
            VALUES (?, ?, ?, ?, ?, ?, ?)
            """,
            row,
        )
        conn.execute(
            """
            INSERT INTO observations
              (station_id, boot_id, seq, ts_utc, received_at, src, raw_json)
            VALUES (?, ?, ?, ?, ?, ?, ?)
            """,
            (row[0], row[1], 2, row[3], row[4], row[5], row[6]),
        )
        count = conn.execute("SELECT COUNT(*) FROM observations").fetchone()[0]

    assert count == 2


def test_duplicate_identity_is_rejected(tmp_env):
    path = init(Settings())
    row = (
        "st-meteo-01",
        "a1b2c3d4",
        1,
        "2026-12-18T12:00:00Z",
        "2026-12-18T12:00:01Z",
        "real",
        "{}",
    )
    with closing(connect(path)) as conn:
        with conn:
            conn.execute(
                """
                INSERT INTO observations
                  (station_id, boot_id, seq, ts_utc, received_at, src, raw_json)
                VALUES (?, ?, ?, ?, ?, ?, ?)
                """,
                row,
            )
        with pytest.raises(sqlite3.IntegrityError):
            conn.execute(
                """
                INSERT INTO observations
                  (station_id, boot_id, seq, ts_utc, received_at, src, raw_json)
                VALUES (?, ?, ?, ?, ?, ?, ?)
                """,
                row,
            )


def test_backup_copies_database(tmp_env, tmp_path):
    settings = Settings()
    path = init(settings)
    destination = backup(tmp_path / "backups" / "meteo.db", settings)

    assert destination.exists()
    with closing(connect(destination)) as conn:
        assert conn.execute("SELECT COUNT(*) FROM stations").fetchone()[0] == 1
    assert db_path(settings) == path


def test_backup_without_database_fails_cleanly(tmp_env, tmp_path):
    settings = Settings(db_url=f"sqlite:///{tmp_path / 'missing.db'}")
    with pytest.raises(FileNotFoundError, match="base absente"):
        backup(tmp_path / "backup.db", settings)
