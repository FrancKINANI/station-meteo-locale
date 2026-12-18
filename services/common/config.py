"""Configuration typée de la station et de la plateforme."""

from __future__ import annotations

from typing import Annotated
from zoneinfo import ZoneInfo, ZoneInfoNotFoundError

from pydantic import Field, field_validator
from pydantic_settings import BaseSettings, NoDecode, SettingsConfigDict


class Settings(BaseSettings):
    """Variables du fichier .env, validées au démarrage."""

    model_config = SettingsConfigDict(
        env_file=".env",
        env_file_encoding="utf-8",
        case_sensitive=False,
        extra="ignore",
    )

    # Station
    station_id: str = Field(pattern=r"^[a-z0-9-]{1,32}$")
    station_name: str = ""
    station_lat: float = Field(ge=-90, le=90)
    station_lon: float = Field(ge=-180, le=180)
    station_altitude_m: float = Field(gt=0)
    station_tz: str

    # Broker MQTT
    mqtt_host: str
    mqtt_port: int = Field(ge=1, le=65535)
    mqtt_user: str
    mqtt_password: str
    mqtt_topic_prefix: str = "meteo"
    mqtt_qos: int = Field(default=1, ge=0, le=2)
    mqtt_client_id: str = "ingest-01"

    # Stockage
    db_url: str = "sqlite:///./data/meteo.db"

    # Prévisions externes
    open_meteo_base: str = "https://api.open-meteo.com/v1/forecast"
    forecast_refresh_minutes: int = Field(default=30, gt=0)
    forecast_http_timeout_s: float = Field(default=10, gt=0)

    # Alertes
    telegram_bot_token: str = ""
    telegram_chat_id: str = ""
    alerts_enabled: bool = True

    # ML
    ml_min_days: int = Field(default=7, gt=0)
    ml_min_coverage: float = Field(default=0.60, ge=0, le=1)
    ml_horizons: Annotated[list[int], NoDecode] = Field(
        default_factory=lambda: [1, 2, 3]
    )
    model_dir: str = "ml/models/artifacts"

    # Frontend
    frontend_dir: str = "frontend"
    cors_origins: Annotated[list[str], NoDecode] = Field(default_factory=list)

    # Exploitation
    log_level: str = "INFO"

    @field_validator("station_tz")
    @classmethod
    def _valid_timezone(cls, value: str) -> str:
        try:
            ZoneInfo(value)
        except ZoneInfoNotFoundError as exc:
            raise ValueError(f"STATION_TZ inconnu : {value}") from exc
        return value

    @field_validator("ml_horizons", mode="before")
    @classmethod
    def _parse_horizons(cls, value):
        if isinstance(value, str):
            return [int(part.strip()) for part in value.split(",") if part.strip()]
        return value

    @field_validator("cors_origins", mode="before")
    @classmethod
    def _parse_cors_origins(cls, value):
        if isinstance(value, str):
            return [part.strip() for part in value.split(",") if part.strip()]
        return value
