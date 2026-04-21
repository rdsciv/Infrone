"""Grid Stress Index computation from ERCOT data.

GSI = 0.4 * norm_lmp + 0.3 * (1 - reserve_margin) + 0.2 * ordc_adder_norm + 0.1 * demand_ratio

All components normalized to [0, 1].
"""

from __future__ import annotations

import math

from grid_sentinel.ercot.cache import ErcotCache
from grid_sentinel.ercot.models import GridStressState

# Component weights (configurable via scoring_weights.yaml)
LMP_WEIGHT = 0.4
RESERVE_MARGIN_WEIGHT = 0.3
ORDC_ADDER_WEIGHT = 0.2
DEMAND_RATIO_WEIGHT = 0.1


async def compute_grid_stress_index(
    state: GridStressState,
    cache: ErcotCache,
    lmp_90th_percentile: float | None = None,
    max_historical_ordc: float = 9000.0,
) -> float:
    """Compute composite Grid Stress Index (0-1)."""

    # Normalized LMP: current / 90th-percentile historical
    if lmp_90th_percentile is None and state.settlement_point:
        lmp_90th_percentile = await cache.get_lmp_percentile(state.settlement_point, 0.9)
    if lmp_90th_percentile and lmp_90th_percentile > 0:
        norm_lmp = min(state.lmp_at_corridor / lmp_90th_percentile, 1.0)
    else:
        norm_lmp = 0.0

    # Reserve margin: (capacity - demand) / capacity → invert so high = stressed
    if state.capacity_mw > 0:
        reserve_margin = state.operating_reserve_mw / state.capacity_mw
        reserve_stress = 1.0 - min(max(reserve_margin, 0.0), 1.0)
    else:
        reserve_stress = 1.0

    # ORDC adder: log-scaled normalization
    if state.ordc_price_adder > 0 and max_historical_ordc > 0:
        ordc_norm = math.log(1.0 + state.ordc_price_adder) / math.log(1.0 + max_historical_ordc)
        ordc_norm = min(ordc_norm, 1.0)
    else:
        ordc_norm = 0.0

    # Demand ratio: current demand / peak capacity
    if state.capacity_mw > 0:
        demand_ratio = min(state.system_demand_mw / state.capacity_mw, 1.0)
    else:
        demand_ratio = 0.0

    gsi = (
        LMP_WEIGHT * norm_lmp
        + RESERVE_MARGIN_WEIGHT * reserve_stress
        + ORDC_ADDER_WEIGHT * ordc_norm
        + DEMAND_RATIO_WEIGHT * demand_ratio
    )

    return min(max(gsi, 0.0), 1.0)
