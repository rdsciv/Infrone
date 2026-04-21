#!/usr/bin/env python3
"""Snapshot current ERCOT state for replay testing.

Fetches real-time data from ERCOT public API and saves it as JSON files
that can be loaded by the ercot_replay_server.
"""

from __future__ import annotations

import argparse
import asyncio
import json
import sys
from datetime import datetime, timezone
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent.parent / "py"))

from grid_sentinel.ercot.client import ErcotClient


async def snapshot(api_key: str, output_dir: str, settlement_points: list[str]) -> None:
    client = ErcotClient(api_key=api_key)
    out = Path(output_dir)
    out.mkdir(parents=True, exist_ok=True)

    timestamp = datetime.now(tz=timezone.utc).strftime("%Y%m%d_%H%M%S")

    try:
        lmp = await client.get_lmp(settlement_points)
        with open(out / f"lmp_{timestamp}.json", "w") as f:
            json.dump([r.model_dump(mode="json") for r in lmp], f, indent=2, default=str)
        print(f"Saved {len(lmp)} LMP readings")

        ordc = await client.get_ordc_adders()
        if ordc:
            with open(out / f"ordc_{timestamp}.json", "w") as f:
                json.dump(ordc.model_dump(mode="json"), f, indent=2, default=str)
            print(f"Saved ORDC adder: ${ordc.rt_ordc_adder:.2f}")

        demand = await client.get_system_demand()
        if demand:
            with open(out / f"demand_{timestamp}.json", "w") as f:
                json.dump(demand.model_dump(mode="json"), f, indent=2, default=str)
            print(f"Saved demand: {demand.demand_mw:.0f} MW")

    finally:
        await client.close()


def main() -> None:
    parser = argparse.ArgumentParser(description="Snapshot ERCOT data for replay testing")
    parser.add_argument("--api-key", required=True, help="ERCOT API subscription key")
    parser.add_argument("--output-dir", default="tests/simulation/ercot_data",
                        help="Output directory")
    parser.add_argument("--settlement-points", nargs="+",
                        default=["TEMPLE_RN", "KILLEEN_RN", "RRCK_ALL"],
                        help="Settlement points to query")
    args = parser.parse_args()

    asyncio.run(snapshot(args.api_key, args.output_dir, args.settlement_points))


if __name__ == "__main__":
    main()
