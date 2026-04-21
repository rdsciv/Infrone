"""Pydantic settings loaded from YAML config and environment variables."""

from __future__ import annotations

from pathlib import Path

import yaml
from pydantic import Field
from pydantic_settings import BaseSettings


class ErcotSettings(BaseSettings):
    api_base_url: str = "https://api.ercot.com/api/public-reports"
    api_key: str = Field(default="", alias="ERCOT_API_KEY")
    normal_poll_interval_sec: int = 300
    elevated_poll_interval_sec: int = 120
    emergency_poll_interval_sec: int = 60


class RiskWeightSettings(BaseSettings):
    thermal: float = 0.5
    grid: float = 0.3
    historical: float = 0.2


class CloudSettings(BaseSettings):
    flighthub_api_url: str = ""
    flighthub_api_key: str = Field(default="", alias="FLIGHTHUB_API_KEY")
    mqtt_broker_url: str = ""
    device_sn: str = ""


class AppSettings(BaseSettings):
    ercot: ErcotSettings = ErcotSettings()
    risk_weights: RiskWeightSettings = RiskWeightSettings()
    cloud: CloudSettings = CloudSettings()
    log_level: str = "info"


def load_settings(config_path: str | Path = "config/default.yaml") -> AppSettings:
    """Load settings from YAML file, overridden by environment variables."""
    path = Path(config_path)
    if path.exists():
        with open(path) as f:
            data = yaml.safe_load(f) or {}
        return AppSettings(**data)
    return AppSettings()
