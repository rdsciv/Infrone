"""JSON schema for inspection findings uploaded to FlightHub 2."""

from __future__ import annotations

from datetime import datetime
from typing import Literal

from pydantic import BaseModel, Field


class FindingLocation(BaseModel):
    lat: float
    lon: float
    alt_agl_m: float


class FindingAnomaly(BaseModel):
    anomaly_class: str = Field(alias="class")
    confidence: float
    thermal_delta_c: float
    vlm_description: str
    risk_score: float
    risk_level: Literal["LOW", "MODERATE", "HIGH", "CRITICAL"]


class FindingGridContext(BaseModel):
    settlement_point: str
    lmp_usd_mwh: float
    grid_stress: str
    operating_reserve_mw: float


class FindingMedia(BaseModel):
    thermal_image_url: str = ""
    rgb_image_url: str = ""
    orbit_video_url: str = ""


class InspectionFinding(BaseModel):
    finding_id: str
    timestamp: datetime
    location: FindingLocation
    anomaly: FindingAnomaly
    grid_context: FindingGridContext
    media: FindingMedia = FindingMedia()
