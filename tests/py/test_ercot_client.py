"""Tests for ERCOT API client (using mock HTTP responses)."""

from datetime import datetime, timezone
from unittest.mock import AsyncMock, patch

import pytest

from grid_sentinel.ercot.client import ErcotClient
from grid_sentinel.ercot.models import StressLevel


@pytest.fixture
def client() -> ErcotClient:
    return ErcotClient(api_key="test-key", base_url="https://test.ercot.com/api")


class TestErcotClient:
    @pytest.mark.asyncio
    async def test_get_lmp_parses_response(self, client: ErcotClient) -> None:
        mock_response = {
            "data": [
                {
                    "SCEDTimestamp": "2026-04-21T14:00:00+00:00",
                    "LMP": "45.30",
                    "congestionComponent": "2.10",
                    "lossComponent": "0.50",
                    "energyComponent": "42.70",
                }
            ]
        }
        with patch.object(client, "_get", new_callable=AsyncMock, return_value=mock_response):
            readings = await client.get_lmp(["TEMPLE_RN"])
        assert len(readings) == 1
        assert readings[0].lmp == 45.30
        assert readings[0].settlement_point == "TEMPLE_RN"

    @pytest.mark.asyncio
    async def test_get_ordc_adders(self, client: ErcotClient) -> None:
        mock_response = {
            "data": [
                {
                    "SCEDTimestamp": "2026-04-21T14:00:00+00:00",
                    "rtORDCPriceAdder": "150.0",
                    "rtOnLineReservePrice": "100.0",
                    "rtOffLineReservePrice": "50.0",
                }
            ]
        }
        with patch.object(client, "_get", new_callable=AsyncMock, return_value=mock_response):
            adder = await client.get_ordc_adders()
        assert adder is not None
        assert adder.rt_ordc_adder == 150.0

    @pytest.mark.asyncio
    async def test_get_system_demand(self, client: ErcotClient) -> None:
        mock_response = {
            "data": [
                {
                    "timestamp": "2026-04-21T14:00:00+00:00",
                    "demand": "52000",
                    "hourEnding": "14",
                }
            ]
        }
        with patch.object(client, "_get", new_callable=AsyncMock, return_value=mock_response):
            demand = await client.get_system_demand("SOUTH_CENTRAL")
        assert demand is not None
        assert demand.demand_mw == 52000.0


class TestGridStressState:
    def test_normal_conditions(self) -> None:
        from grid_sentinel.ercot.models import GridStressState

        state = GridStressState(
            timestamp=datetime.now(tz=timezone.utc),
            operating_reserve_mw=30000,
            ordc_price_adder=0.0,
            grid_stress_index=0.1,
        )
        assert state.compute_stress_level() == StressLevel.NORMAL

    def test_emergency_low_reserves(self) -> None:
        from grid_sentinel.ercot.models import GridStressState

        state = GridStressState(
            timestamp=datetime.now(tz=timezone.utc),
            operating_reserve_mw=2000,
        )
        assert state.compute_stress_level() == StressLevel.EMERGENCY

    def test_emergency_high_ordc(self) -> None:
        from grid_sentinel.ercot.models import GridStressState

        state = GridStressState(
            timestamp=datetime.now(tz=timezone.utc),
            ordc_price_adder=5000.0,
        )
        assert state.compute_stress_level() == StressLevel.EMERGENCY
