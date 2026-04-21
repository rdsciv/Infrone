"""Adaptive ERCOT data polling loop.

Polling frequency increases under grid stress:
- Normal: 5 min LMP, 15 min demand
- Elevated (ORDC adder > $0): 2 min LMP
- Emergency (ORDC > $1000 or reserves < 3000 MW): 1 min LMP, immediate re-prioritization
"""

from __future__ import annotations

import asyncio
import logging
from typing import Callable

from grid_sentinel.ercot.cache import ErcotCache
from grid_sentinel.ercot.client import ErcotClient
from grid_sentinel.ercot.models import GridStressState, StressLevel

logger = logging.getLogger(__name__)

GridStressCallback = Callable[[GridStressState], None]


class ErcotPoller:
    def __init__(
        self,
        client: ErcotClient,
        cache: ErcotCache,
        settlement_points: list[str],
        weather_zone: str = "SOUTH_CENTRAL",
        normal_interval: int = 300,
        elevated_interval: int = 120,
        emergency_interval: int = 60,
    ) -> None:
        self._client = client
        self._cache = cache
        self._settlement_points = settlement_points
        self._weather_zone = weather_zone
        self._intervals = {
            StressLevel.NORMAL: normal_interval,
            StressLevel.WATCH: elevated_interval,
            StressLevel.ADVISORY: elevated_interval,
            StressLevel.EMERGENCY: emergency_interval,
        }
        self._running = False
        self._current_stress = StressLevel.NORMAL
        self._callbacks: list[GridStressCallback] = []
        self._last_state: GridStressState | None = None

    def on_stress_update(self, callback: GridStressCallback) -> None:
        self._callbacks.append(callback)

    @property
    def last_state(self) -> GridStressState | None:
        return self._last_state

    @property
    def current_interval(self) -> int:
        return self._intervals.get(self._current_stress, 300)

    async def poll_once(self) -> GridStressState:
        state = await self._client.get_grid_stress(
            self._settlement_points, self._weather_zone
        )

        # Compute grid stress index
        from grid_sentinel.risk.grid_stress import compute_grid_stress_index
        state.grid_stress_index = await compute_grid_stress_index(state, self._cache)
        state.stress_level = state.compute_stress_level()

        # Cache the results
        lmp_readings = await self._client.get_lmp(self._settlement_points)
        await self._cache.store_lmp(lmp_readings)
        await self._cache.store_grid_stress(state)

        # Track stress level changes
        if state.stress_level != self._current_stress:
            logger.warning(
                "Grid stress level changed: %s -> %s",
                self._current_stress.value,
                state.stress_level.value,
            )
            self._current_stress = state.stress_level

        self._last_state = state
        for cb in self._callbacks:
            cb(state)

        return state

    async def run(self) -> None:
        self._running = True
        logger.info(
            "ERCOT poller started (settlement points: %s, zone: %s)",
            self._settlement_points,
            self._weather_zone,
        )

        while self._running:
            try:
                await self.poll_once()
            except Exception:
                logger.exception("ERCOT poll cycle failed")

            interval = self.current_interval
            logger.debug("Next ERCOT poll in %ds (stress=%s)", interval, self._current_stress.value)
            await asyncio.sleep(interval)

    def stop(self) -> None:
        self._running = False
        logger.info("ERCOT poller stopped")
