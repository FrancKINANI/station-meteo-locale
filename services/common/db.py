"""Initialisation et sauvegarde de la base SQLite."""

from __future__ import annotations

import argparse
import sqlite3
import sys
from datetime import UTC, datetime
from pathlib import Path

from pydantic import ValidationError

from .config import Settings

SCHEMA_PATH = Path(__file__).with_name("schema.sql")


def db_path(settings: Settings | None = None) -> Path:
    """Convertit DB_URL en chemin SQLite local."""
    settings = settings or Settings()
    prefix = "sqlite:///"
    if not settings.db_url.startswith(prefix):
        raise ValueError("DB_URL doit commencer par sqlite:///")
    raw_path = settings.db_url[len(prefix) :]
    if not raw_path or raw_path == ":memory:":
        raise ValueError("DB_URL doit désigner un fichier SQLite")
    return Path(raw_path)


def connect(path: Path) -> sqlite3.Connection:
    """Ouvre une connexion avec les réglages SQLite du projet."""
    conn = sqlite3.connect(path)
    conn.row_factory = sqlite3.Row
    conn.execute("PRAGMA foreign_keys = ON")
    conn.execute("PRAGMA busy_timeout = 5000")
    conn.execute("PRAGMA journal_mode = WAL")
    return conn


def init(settings: Settings | None = None) -> Path:
    """Crée le schéma et la station si nécessaire ; idempotent."""
    settings = settings or Settings()
    path = db_path(settings)
    path.parent.mkdir(parents=True, exist_ok=True)

    conn = connect(path)
    try:
        with conn:
            conn.executescript(SCHEMA_PATH.read_text(encoding="utf-8"))
            conn.execute(
                """
                INSERT OR IGNORE INTO stations
                  (id, name, lat, lon, altitude_m, timezone, created_at)
                VALUES (?, ?, ?, ?, ?, ?, ?)
                """,
                (
                    settings.station_id,
                    settings.station_name,
                    settings.station_lat,
                    settings.station_lon,
                    settings.station_altitude_m,
                    settings.station_tz,
                    _utc_now(),
                ),
            )
    finally:
        conn.close()
    return path


def backup(destination: str | Path, settings: Settings | None = None) -> Path:
    """Copie cohérente de la base vers destination."""
    source = db_path(settings)
    if not source.exists():
        raise FileNotFoundError(f"base absente : {source}")
    destination = Path(destination)
    destination.parent.mkdir(parents=True, exist_ok=True)

    src = connect(source)
    dst = connect(destination)
    try:
        src.backup(dst)
    finally:
        dst.close()
        src.close()
    return destination


def _utc_now() -> str:
    return datetime.now(UTC).strftime("%Y-%m-%dT%H:%M:%SZ")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="python -m services.common.db")
    subparsers = parser.add_subparsers(dest="command", required=True)
    subparsers.add_parser("init", help="crée le schéma et la station")
    backup_parser = subparsers.add_parser("backup", help="copie la base")
    backup_parser.add_argument("destination")

    args = parser.parse_args(argv)
    try:
        if args.command == "init":
            path = init()
            print(f"Base initialisée : {path}")
        else:
            path = backup(args.destination)
            print(f"Sauvegarde créée : {path}")
    except (FileNotFoundError, ValueError, sqlite3.Error, ValidationError) as exc:
        print(f"Erreur : {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
