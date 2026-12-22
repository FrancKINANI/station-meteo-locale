"""Contrat des messages simulés du firmware (T-013)."""

from __future__ import annotations

import json
import subprocess
from pathlib import Path

from jsonschema import Draft7Validator

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE_SRC = ROOT / "firmware" / "src"
HOST_SOURCES = (
    "validation.cpp",
    "diagnostics.cpp",
    "identity.cpp",
    "clock.cpp",
    "simulation.cpp",
    "aggregation.cpp",
)


def _load_schema() -> dict:
    return json.loads((ROOT / "contracts" / "telemetry-v1.schema.json").read_text())


def _run_host_harness(tmp_path: Path) -> list[dict]:
    executable = tmp_path / "firmware_host_test"
    command = [
        "g++",
        "-std=c++17",
        "-Wall",
        "-Wextra",
        "-Werror",
        f"-I{FIRMWARE_SRC}",
        str(ROOT / "tests" / "firmware_host_test.cpp"),
        *(str(FIRMWARE_SRC / name) for name in HOST_SOURCES),
        "-o",
        str(executable),
    ]
    subprocess.run(command, check=True, capture_output=True, text=True)
    completed = subprocess.run(
        [str(executable)], check=True, capture_output=True, text=True
    )
    return [json.loads(line) for line in completed.stdout.splitlines() if line.strip()]


def _errors(schema: dict, message: dict) -> list[str]:
    validator = Draft7Validator(schema)
    return [
        f"{'/'.join(map(str, error.absolute_path)) or '<root>'}: {error.message}"
        for error in validator.iter_errors(message)
    ]


def test_simulated_messages_match_telemetry_v1(tmp_path):
    schema = _load_schema()
    messages = _run_host_harness(tmp_path)

    assert len(messages) == 3
    for message in messages:
        assert _errors(schema, message) == []
        assert message["src"] == "sim"
        assert message["station_id"] == "sim-01"
        assert message["boot_id"] == "1a2b3c4d"
        assert message["measurements"]["temperature_c"] is not None
        assert message["measurements"]["gas_adc_raw"] >= 0
        assert message["quality"]["sensor_status"] == "ok"
        assert message["quality"]["sensor_health"] == {
            "dht11": "ok",
            "mh_rd": "ok",
            "ldr": "ok",
            "gas": "ok",
        }

    assert [message["seq"] for message in messages] == [0, 1, 2]
    assert [message["ts_utc"] for message in messages] == [
        "2026-01-01T00:00:00Z",
        "2026-01-01T00:00:05Z",
        "2026-01-01T00:00:10Z",
    ]
    for message in messages:
        measurements = message["measurements"]
        for forbidden in ("pressure_hpa", "lux", "rain_mm"):
            assert forbidden not in measurements
        for key in (
            "light_adc_raw",
            "light_relative",
            "rain_detected",
            "rain_plate_adc",
            "gas_adc_raw",
        ):
            assert key in measurements


def test_schema_still_accepts_existing_v1_message_without_extensions():
    schema = _load_schema()
    legacy_message = {
        "schema_version": 1,
        "station_id": "st-meteo-01",
        "boot_id": "deadbeef",
        "seq": 0,
        "ts_utc": "2026-01-01T00:00:00Z",
        "src": "real",
        "measurements": {
            "temperature_c": 18.2,
            "humidity_pct": 75.0,
            "pressure_hpa": None,
            "lux": None,
            "rain_mm": None,
        },
    }

    assert _errors(schema, legacy_message) == []


def test_gas_raw_is_bounded_integer_without_concentration_fields():
    schema = _load_schema()
    base = {
        "schema_version": 1,
        "station_id": "st-meteo-01",
        "boot_id": "deadbeef",
        "seq": 0,
        "ts_utc": "2026-01-01T00:00:00Z",
        "src": "real",
        "measurements": {},
    }

    assert _errors(schema, {**base, "measurements": {"gas_adc_raw": 0}}) == []
    assert _errors(schema, {**base, "measurements": {"gas_adc_raw": 4095}}) == []
    assert _errors(schema, {**base, "measurements": {"gas_adc_raw": 4096}})
    assert _errors(schema, {**base, "measurements": {"gas_adc_raw": 12.5}})
