"""Vérifications minimales du socle (T-001)."""

import os
from pathlib import Path

from dotenv import dotenv_values

import services.common

ROOT = Path(__file__).resolve().parents[1]

REQUIRED_ENV = {
    "STATION_ID",
    "STATION_NAME",
    "STATION_LAT",
    "STATION_LON",
    "STATION_ALTITUDE_M",
    "STATION_TZ",
    "MQTT_HOST",
    "MQTT_PORT",
    "MQTT_USER",
    "MQTT_PASSWORD",
    "MQTT_TOPIC_PREFIX",
    "MQTT_QOS",
    "MQTT_CLIENT_ID",
    "DB_URL",
    "CORS_ORIGINS",
}


def test_services_common_importable():
    assert services.common is not None


def test_env_example_contains_required_keys():
    values = dotenv_values(ROOT / ".env.example")
    assert REQUIRED_ENV <= values.keys()


def test_tmp_env_loads_example_values(tmp_env):
    values = dotenv_values(tmp_env)
    assert os.environ["STATION_ID"] == values["STATION_ID"]
    assert os.environ["DB_URL"] == values["DB_URL"]
