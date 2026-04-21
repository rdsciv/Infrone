"""Tests for the stochastic risk scoring engine."""

from datetime import datetime, timezone

from grid_sentinel.ercot.models import GridStressState, StressLevel
from grid_sentinel.risk.scoring_engine import RiskLevel, RiskScoringEngine


def _make_grid_state(**kwargs) -> GridStressState:
    defaults = {
        "timestamp": datetime.now(tz=timezone.utc),
        "system_demand_mw": 50000.0,
        "capacity_mw": 80000.0,
        "operating_reserve_mw": 30000.0,
        "ordc_price_adder": 0.0,
        "lmp_at_corridor": 30.0,
        "settlement_point": "TEST_RN",
        "stress_level": StressLevel.NORMAL,
        "grid_stress_index": 0.0,
    }
    defaults.update(kwargs)
    return GridStressState(**defaults)


class TestThermalScore:
    def test_high_confidence_high_delta_critical_class(self) -> None:
        engine = RiskScoringEngine()
        score = engine.compute_thermal_score(
            confidence=0.95,
            thermal_delta_celsius=55.0,
            anomaly_class="damaged_insulator",
            bbox_area_ratio=0.1,
        )
        assert score > 0.7

    def test_low_confidence_low_delta(self) -> None:
        engine = RiskScoringEngine()
        score = engine.compute_thermal_score(
            confidence=0.3,
            thermal_delta_celsius=3.0,
            anomaly_class="vegetation_encroachment",
        )
        assert score < 0.3

    def test_score_bounded(self) -> None:
        engine = RiskScoringEngine()
        score = engine.compute_thermal_score(
            confidence=1.0, thermal_delta_celsius=100.0, anomaly_class="damaged_insulator",
            bbox_area_ratio=1.0,
        )
        assert 0.0 <= score <= 1.0


class TestGridScore:
    def test_normal_conditions(self) -> None:
        engine = RiskScoringEngine()
        state = _make_grid_state(grid_stress_index=0.1)
        assert engine.compute_grid_score(state) == 0.1

    def test_emergency_conditions(self) -> None:
        engine = RiskScoringEngine()
        state = _make_grid_state(grid_stress_index=0.95)
        assert engine.compute_grid_score(state) == 0.95


class TestCompositeScore:
    def test_all_low(self) -> None:
        engine = RiskScoringEngine()
        state = _make_grid_state(grid_stress_index=0.0)
        result = engine.score(
            confidence=0.3,
            thermal_delta_celsius=2.0,
            anomaly_class="vegetation_encroachment",
            grid_state=state,
        )
        assert result.level == RiskLevel.LOW
        assert result.composite < 0.3

    def test_high_thermal_high_grid(self) -> None:
        engine = RiskScoringEngine()
        state = _make_grid_state(grid_stress_index=0.8)
        result = engine.score(
            confidence=0.95,
            thermal_delta_celsius=40.0,
            anomaly_class="damaged_insulator",
            grid_state=state,
        )
        assert result.level in (RiskLevel.HIGH, RiskLevel.CRITICAL)
        assert result.composite >= 0.6

    def test_weights_sum(self) -> None:
        engine = RiskScoringEngine(w_thermal=0.5, w_grid=0.3, w_historical=0.2)
        # Weights should sum to 1.0
        assert abs(engine._w_thermal + engine._w_grid + engine._w_historical - 1.0) < 0.001

    def test_risk_levels(self) -> None:
        from grid_sentinel.risk.scoring_engine import RiskScore

        assert RiskScore.level_from_score(0.0) == RiskLevel.LOW
        assert RiskScore.level_from_score(0.29) == RiskLevel.LOW
        assert RiskScore.level_from_score(0.3) == RiskLevel.MODERATE
        assert RiskScore.level_from_score(0.59) == RiskLevel.MODERATE
        assert RiskScore.level_from_score(0.6) == RiskLevel.HIGH
        assert RiskScore.level_from_score(0.79) == RiskLevel.HIGH
        assert RiskScore.level_from_score(0.8) == RiskLevel.CRITICAL
        assert RiskScore.level_from_score(1.0) == RiskLevel.CRITICAL
