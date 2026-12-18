"""Fixtures partagées par les tests."""

import shutil
from pathlib import Path

import pytest
from dotenv import dotenv_values

ROOT = Path(__file__).resolve().parents[1]


@pytest.fixture
def tmp_env(tmp_path, monkeypatch):
    """Charge .env.example dans un environnement et un répertoire isolés."""
    env_path = tmp_path / ".env"
    shutil.copyfile(ROOT / ".env.example", env_path)
    for key, value in dotenv_values(env_path).items():
        if value is not None:
            monkeypatch.setenv(key, value)
    monkeypatch.chdir(tmp_path)
    return env_path


@pytest.fixture
def tmp_db(tmp_path):
    """Chemin d'une base SQLite jetable, non encore créée."""
    return tmp_path / "meteo.db"
