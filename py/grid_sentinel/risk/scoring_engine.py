"""Composite risk scoring engine.

Combines three evidence streams:
  R = w_thermal * S_thermal + w_grid * S_grid + w_history * S_history

Risk levels: LOW (<0.3), MODERATE (0.3-0.6), HIGH (0.6-0.8), CRITICAL (>=0.8)
"""

from __future__ import annotations

import logging
from dataclasses import dataclass
from enum import Enum
from pathlib import Path

import yaml

from grid_sentinel.ercot.models import GridStressState
from grid_sentinel.risk.prior_models import get_component_prior

logger = logging.getLogger(__name__)


class RiskLevel(str, Enum):
    LOW = "LOW"
    MODERATE = "MODERATE"
    HIGH = "HIGH"
    CRITICAL = "CRITICAL"


@dataclass
class RiskScore:
    composite: float
    thermal_component: float
    grid_component: float
    historical_component: float
    level: RiskLevel

    @staticmethod
    def level_from_score(score: float) -> RiskLevel:
        if score >= 0.8:
            return RiskLevel.CRITICAL
        if score >= 0.6:
            return RiskLevel.HIGH
        if score >= 0.3:
            return RiskLevel.MODERATE
        return RiskLevel.LOW


# Anomaly class severity weights
ANOMALY_SEVERITY: dict[str, float] = {
    "hotspot": 0.7,
    "damaged_insulator": 0.9,
    "oil_leak": 0.85,
    "vegetation_encroachment": 0.4,
    "conductor_sag": 0.75,
    "corona_discharge": 0.8,
}

# Thermal delta severity thresholds
DELTA_THRESHOLDS = [
    (50.0, 1.0),   # critical
    (30.0, 0.8),   # severe
    (15.0, 0.5),   # moderate
    (5.0, 0.2),    # minor
]


class RiskScoringEngine:
    def __init__(
        self,
        w_thermal: float = 0.5,
        w_grid: float = 0.3,
        w_historical: float = 0.2,
    ) -> None:
        self._w_thermal = w_thermal
        self._w_grid = w_grid
        self._w_historical = w_historical

    def load_weights(self, config_path: str | Path) -> None:
        with open(config_path) as f:
            data = yaml.safe_load(f)
        if "anomaly_class_weights" in data:
            ANOMALY_SEVERITY.update(data["anomaly_class_weights"])

    def compute_thermal_score(
        self,
        confidence: float,
        thermal_delta_celsius: float,
        anomaly_class: str,
        bbox_area_ratio: float = 0.05,
    ) -> float:
        """Thermal anomaly score (0-1)."""
        # Class severity
        class_weight = ANOMALY_SEVERITY.get(anomaly_class, 0.5)

        # Thermal delta severity
        delta_score = 0.0
        for threshold, score in DELTA_THRESHOLDS:
            if thermal_delta_celsius >= threshold:
                delta_score = score
                break

        # Spatial extent (larger anomalies are more concerning)
        extent_score = min(bbox_area_ratio * 10.0, 1.0)

        thermal = (
            0.3 * confidence
            + 0.3 * delta_score
            + 0.25 * class_weight
            + 0.15 * extent_score
        )
        return min(max(thermal, 0.0), 1.0)

    def compute_grid_score(self, grid_state: GridStressState) -> float:
        """Grid stress contribution to risk (0-1)."""
        return grid_state.grid_stress_index

    def compute_historical_score(
        self,
        component_type: str = "unknown",
        age_years: float = 20.0,
        previous_anomalies: int = 0,
    ) -> float:
        """Historical/prior contribution to risk (0-1)."""
        prior = get_component_prior(
            component_type=component_type,
            age_years=age_years,
            previous_anomalies=previous_anomalies,
        )
        # Scale prior into 0-1 range (priors are typically very small)
        return min(prior * 100.0, 1.0)

    def score(
        self,
        confidence: float,
        thermal_delta_celsius: float,
        anomaly_class: str,
        grid_state: GridStressState,
        component_type: str = "unknown",
        age_years: float = 20.0,
        previous_anomalies: int = 0,
        bbox_area_ratio: float = 0.05,
    ) -> RiskScore:
        """Compute composite risk score from all evidence streams."""
        s_thermal = self.compute_thermal_score(
            confidence, thermal_delta_celsius, anomaly_class, bbox_area_ratio
        )
        s_grid = self.compute_grid_score(grid_state)
        s_historical = self.compute_historical_score(
            component_type, age_years, previous_anomalies
        )

        composite = (
            self._w_thermal * s_thermal
            + self._w_grid * s_grid
            + self._w_historical * s_historical
        )
        composite = min(max(composite, 0.0), 1.0)

        return RiskScore(
            composite=composite,
            thermal_component=s_thermal,
            grid_component=s_grid,
            historical_component=s_historical,
            level=RiskScore.level_from_score(composite),
        )
