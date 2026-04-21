"""Infrastructure failure prior distributions for Bayesian risk assessment."""

from __future__ import annotations

import math
from dataclasses import dataclass, field
from datetime import datetime, timezone


@dataclass
class ComponentPrior:
    """Prior failure probability for an infrastructure component."""

    component_type: str
    base_failure_rate_per_year: float = 0.002
    age_years: float = 20.0
    age_multiplier_per_decade: float = 1.5
    last_inspection_date: datetime | None = None
    days_since_inspection_halflife: float = 365.0
    previous_anomaly_count: int = 0
    previous_anomaly_multiplier: float = 3.0

    def compute_prior(self) -> float:
        """Compute the prior failure probability (0-1 scale)."""
        # Base rate adjusted for age
        age_decades = self.age_years / 10.0
        age_adjusted = self.base_failure_rate_per_year * (
            self.age_multiplier_per_decade ** age_decades
        )

        # Inspection recency: probability increases as time since last inspection grows
        inspection_factor = 1.0
        if self.last_inspection_date:
            days_since = (datetime.now(tz=timezone.utc) - self.last_inspection_date).days
            inspection_factor = 1.0 + (
                1.0 - math.exp(-0.693 * days_since / self.days_since_inspection_halflife)
            )

        # Previous anomalies increase suspicion
        anomaly_factor = 1.0 + (
            self.previous_anomaly_count * (self.previous_anomaly_multiplier - 1.0)
        )

        # Combine factors, cap at 1.0
        prior = age_adjusted * inspection_factor * anomaly_factor
        return min(prior, 1.0)


# Default base failure rates by component type (per year)
DEFAULT_FAILURE_RATES: dict[str, float] = {
    "insulator": 0.002,
    "conductor": 0.001,
    "transformer": 0.003,
    "switchgear": 0.0025,
    "busbar": 0.0015,
    "arrester": 0.002,
    "unknown": 0.002,
}


def get_component_prior(
    component_type: str = "unknown",
    age_years: float = 20.0,
    last_inspection_date: datetime | None = None,
    previous_anomalies: int = 0,
) -> float:
    """Convenience function to compute a component failure prior."""
    base_rate = DEFAULT_FAILURE_RATES.get(component_type, 0.002)
    prior = ComponentPrior(
        component_type=component_type,
        base_failure_rate_per_year=base_rate,
        age_years=age_years,
        last_inspection_date=last_inspection_date,
        previous_anomaly_count=previous_anomalies,
    )
    return prior.compute_prior()
