"""Async ERCOT REST API client."""

from __future__ import annotations

import logging
from datetime import datetime, timezone
from typing import Any

import aiohttp

from grid_sentinel.ercot import endpoints
from grid_sentinel.ercot.models import (
    GridStressState,
    LMPReading,
    ORDCAdder,
    StressLevel,
    SystemDemand,
)

logger = logging.getLogger(__name__)


class ErcotClient:
    """Client for ERCOT Public API data products."""

    def __init__(self, api_key: str, base_url: str = endpoints.BASE_URL) -> None:
        self._api_key = api_key
        self._base_url = base_url.rstrip("/")
        self._session: aiohttp.ClientSession | None = None

    async def _ensure_session(self) -> aiohttp.ClientSession:
        if self._session is None or self._session.closed:
            self._session = aiohttp.ClientSession(
                headers={
                    "Ocp-Apim-Subscription-Key": self._api_key,
                    "Accept": "application/json",
                }
            )
        return self._session

    async def close(self) -> None:
        if self._session and not self._session.closed:
            await self._session.close()

    async def _get(self, path: str, params: dict[str, Any] | None = None) -> dict[str, Any]:
        session = await self._ensure_session()
        url = f"{self._base_url}{path}"
        async with session.get(url, params=params) as resp:
            if resp.status != 200:
                text = await resp.text()
                logger.error("ERCOT API error %d: %s", resp.status, text[:200])
                raise RuntimeError(f"ERCOT API returned {resp.status}")
            return await resp.json()

    async def get_lmp(self, settlement_points: list[str]) -> list[LMPReading]:
        """Fetch real-time LMP for given settlement points (NP6-788-CD)."""
        readings: list[LMPReading] = []
        for sp in settlement_points:
            try:
                data = await self._get(
                    endpoints.LMP_PATH,
                    {endpoints.PARAM_SETTLEMENT_POINT: sp},
                )
                for record in data.get("data", []):
                    readings.append(
                        LMPReading(
                            settlement_point=sp,
                            timestamp=datetime.fromisoformat(
                                record.get("SCEDTimestamp", record.get("timestamp", ""))
                            ),
                            lmp=float(record.get("LMP", 0)),
                            congestion_component=float(record.get("congestionComponent", 0)),
                            loss_component=float(record.get("lossComponent", 0)),
                            energy_component=float(record.get("energyComponent", 0)),
                        )
                    )
            except Exception:
                logger.exception("Failed to fetch LMP for %s", sp)
        return readings

    async def get_ordc_adders(self) -> ORDCAdder | None:
        """Fetch latest real-time ORDC price adders (NP6-323-CD)."""
        try:
            data = await self._get(endpoints.RT_PRICE_ADDERS_PATH)
            records = data.get("data", [])
            if not records:
                return None
            latest = records[-1]
            return ORDCAdder(
                timestamp=datetime.fromisoformat(latest.get("SCEDTimestamp", "")),
                rt_ordc_adder=float(latest.get("rtORDCPriceAdder", 0)),
                rt_online_reserve_price=float(latest.get("rtOnLineReservePrice", 0)),
                rt_offline_reserve_price=float(latest.get("rtOffLineReservePrice", 0)),
            )
        except Exception:
            logger.exception("Failed to fetch ORDC adders")
            return None

    async def get_system_demand(self, weather_zone: str = "SOUTH_CENTRAL") -> SystemDemand | None:
        """Fetch actual system load by weather zone (NP6-235-CD)."""
        try:
            data = await self._get(
                endpoints.SYSTEM_LOAD_PATH,
                {endpoints.PARAM_WEATHER_ZONE: weather_zone},
            )
            records = data.get("data", [])
            if not records:
                return None
            latest = records[-1]
            return SystemDemand(
                timestamp=datetime.fromisoformat(latest.get("timestamp", "")),
                weather_zone=weather_zone,
                demand_mw=float(latest.get("demand", 0)),
                hour_ending=int(latest.get("hourEnding", 0)),
            )
        except Exception:
            logger.exception("Failed to fetch system demand")
            return None

    async def get_grid_stress(
        self,
        settlement_points: list[str],
        weather_zone: str = "SOUTH_CENTRAL",
    ) -> GridStressState:
        """Build composite grid stress state from multiple data products."""
        now = datetime.now(tz=timezone.utc)
        state = GridStressState(timestamp=now)

        lmp_readings = await self.get_lmp(settlement_points)
        if lmp_readings:
            state.lmp_at_corridor = max(r.lmp for r in lmp_readings)
            state.settlement_point = lmp_readings[0].settlement_point

        ordc = await self.get_ordc_adders()
        if ordc:
            state.ordc_price_adder = ordc.rt_ordc_adder

        demand = await self.get_system_demand(weather_zone)
        if demand:
            state.system_demand_mw = demand.demand_mw

        state.operating_reserve_mw = state.capacity_mw - state.system_demand_mw
        state.stress_level = state.compute_stress_level()

        return state
