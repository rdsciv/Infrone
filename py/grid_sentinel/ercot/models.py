"""Pydantic models for ERCOT data structures."""

from __future__ import annotations

from datetime import datetime
from enum import Enum
from typing import Literal

from pydantic import BaseModel, Field


class StressLevel(str, Enum):
    NORMAL = "normal"
    WATCH = "watch"
    ADVISORY = "advisory"
    EMERGENCY = "emergency"


class LMPReading(BaseModel):
    settlement_point: str
    timestamp: datetime
    lmp: float = Field(description="Locational Marginal Price in $/MWh")
    congestion_component: float = 0.0
    loss_component: float = 0.0
    energy_component: float = 0.0


class SettlementPointPrice(BaseModel):
    settlement_point: str
    timestamp: datetime
    spp: float = Field(description="Settlement Point Price in $/MWh")
    hour_ending: int


class SystemDemand(BaseModel):
    timestamp: datetime
    weather_zone: str
    demand_mw: float
    hour_ending: int


class ORDCAdder(BaseModel):
    timestamp: datetime
    rt_ordc_adder: float = Field(description="Real-time ORDC price adder in $/MWh")
    rt_online_reserve_price: float = 0.0
    rt_offline_reserve_price: float = 0.0


class GridStressState(BaseModel):
    """Composite view of ERCOT grid conditions."""

    timestamp: datetime
    system_demand_mw: float = 0.0
    capacity_mw: float = 80000.0  # approximate ERCOT total capacity
    operating_reserve_mw: float = 0.0
    ordc_price_adder: float = 0.0
    lmp_at_corridor: float = 0.0
    settlement_point: str = ""
    stress_level: StressLevel = StressLevel.NORMAL
    grid_stress_index: float = 0.0

    def compute_stress_level(self) -> StressLevel:
        if (
            self.ordc_price_adder > 1000.0
            or self.operating_reserve_mw < 3000.0
        ):
            return StressLevel.EMERGENCY
        if self.ordc_price_adder > 100.0 or self.grid_stress_index > 0.7:
            return StressLevel.ADVISORY
        if self.ordc_price_adder > 0.0 or self.grid_stress_index > 0.4:
            return StressLevel.WATCH
        return StressLevel.NORMAL
