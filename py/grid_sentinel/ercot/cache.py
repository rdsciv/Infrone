"""Local SQLite cache for ERCOT data (24hr offline buffer)."""

from __future__ import annotations

import json
import logging
from datetime import datetime, timedelta, timezone
from pathlib import Path

import aiosqlite

from grid_sentinel.ercot.models import GridStressState, LMPReading

logger = logging.getLogger(__name__)

SCHEMA = """
CREATE TABLE IF NOT EXISTS lmp_history (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    settlement_point TEXT NOT NULL,
    timestamp TEXT NOT NULL,
    lmp REAL NOT NULL,
    congestion_component REAL DEFAULT 0,
    loss_component REAL DEFAULT 0,
    energy_component REAL DEFAULT 0,
    created_at TEXT DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE IF NOT EXISTS grid_stress_history (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    timestamp TEXT NOT NULL,
    data_json TEXT NOT NULL,
    created_at TEXT DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX IF NOT EXISTS idx_lmp_sp_ts ON lmp_history(settlement_point, timestamp);
CREATE INDEX IF NOT EXISTS idx_stress_ts ON grid_stress_history(timestamp);
"""


class ErcotCache:
    def __init__(self, db_path: str | Path = "ercot_cache.db") -> None:
        self._db_path = str(db_path)
        self._db: aiosqlite.Connection | None = None

    async def initialize(self) -> None:
        self._db = await aiosqlite.connect(self._db_path)
        await self._db.executescript(SCHEMA)
        await self._db.commit()
        logger.info("ERCOT cache initialized at %s", self._db_path)

    async def close(self) -> None:
        if self._db:
            await self._db.close()

    async def store_lmp(self, readings: list[LMPReading]) -> None:
        if not self._db or not readings:
            return
        await self._db.executemany(
            "INSERT INTO lmp_history (settlement_point, timestamp, lmp, "
            "congestion_component, loss_component, energy_component) "
            "VALUES (?, ?, ?, ?, ?, ?)",
            [
                (
                    r.settlement_point,
                    r.timestamp.isoformat(),
                    r.lmp,
                    r.congestion_component,
                    r.loss_component,
                    r.energy_component,
                )
                for r in readings
            ],
        )
        await self._db.commit()

    async def store_grid_stress(self, state: GridStressState) -> None:
        if not self._db:
            return
        await self._db.execute(
            "INSERT INTO grid_stress_history (timestamp, data_json) VALUES (?, ?)",
            (state.timestamp.isoformat(), state.model_dump_json()),
        )
        await self._db.commit()

    async def get_lmp_history(
        self, settlement_point: str, hours: int = 24
    ) -> list[LMPReading]:
        if not self._db:
            return []
        cutoff = (datetime.now(tz=timezone.utc) - timedelta(hours=hours)).isoformat()
        cursor = await self._db.execute(
            "SELECT settlement_point, timestamp, lmp, congestion_component, "
            "loss_component, energy_component FROM lmp_history "
            "WHERE settlement_point = ? AND timestamp > ? ORDER BY timestamp",
            (settlement_point, cutoff),
        )
        rows = await cursor.fetchall()
        return [
            LMPReading(
                settlement_point=r[0],
                timestamp=datetime.fromisoformat(r[1]),
                lmp=r[2],
                congestion_component=r[3],
                loss_component=r[4],
                energy_component=r[5],
            )
            for r in rows
        ]

    async def get_lmp_percentile(
        self, settlement_point: str, percentile: float = 0.9
    ) -> float:
        """Get the Nth percentile LMP from cached history."""
        history = await self.get_lmp_history(settlement_point)
        if not history:
            return 50.0  # sensible default
        prices = sorted(r.lmp for r in history)
        idx = int(len(prices) * percentile)
        return prices[min(idx, len(prices) - 1)]

    async def prune_old_data(self, retain_hours: int = 24) -> None:
        if not self._db:
            return
        cutoff = (datetime.now(tz=timezone.utc) - timedelta(hours=retain_hours)).isoformat()
        await self._db.execute("DELETE FROM lmp_history WHERE timestamp < ?", (cutoff,))
        await self._db.execute("DELETE FROM grid_stress_history WHERE timestamp < ?", (cutoff,))
        await self._db.commit()
