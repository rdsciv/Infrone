"""Map GPS coordinates to ERCOT settlement points and transmission corridors."""

from __future__ import annotations

import logging
from dataclasses import dataclass
from pathlib import Path

import yaml

logger = logging.getLogger(__name__)


@dataclass
class Corridor:
    name: str
    settlement_points: list[str]
    min_lat: float
    min_lon: float
    max_lat: float
    max_lon: float
    voltage_kv: int = 0
    owner: str = ""


class CorridorMapper:
    def __init__(self) -> None:
        self._corridors: list[Corridor] = []
        self._weather_zone: str = "SOUTH_CENTRAL"

    def load(self, config_path: str | Path) -> None:
        with open(config_path) as f:
            data = yaml.safe_load(f)

        self._weather_zone = data.get("weather_zone", "SOUTH_CENTRAL")

        for entry in data.get("corridors", []):
            bbox = entry.get("gps_bbox", {})
            self._corridors.append(
                Corridor(
                    name=entry["name"],
                    settlement_points=entry.get("settlement_points", []),
                    min_lat=bbox.get("min_lat", 0),
                    min_lon=bbox.get("min_lon", 0),
                    max_lat=bbox.get("max_lat", 0),
                    max_lon=bbox.get("max_lon", 0),
                    voltage_kv=entry.get("voltage_kv", 0),
                    owner=entry.get("owner", ""),
                )
            )

        logger.info("Loaded %d corridors from %s", len(self._corridors), config_path)

    @property
    def weather_zone(self) -> str:
        return self._weather_zone

    def find_corridor(self, lat: float, lon: float) -> Corridor | None:
        """Find the corridor containing the given GPS coordinate."""
        for corridor in self._corridors:
            if (
                corridor.min_lat <= lat <= corridor.max_lat
                and corridor.min_lon <= lon <= corridor.max_lon
            ):
                return corridor
        return None

    def get_settlement_points(self, lat: float, lon: float) -> list[str]:
        """Get ERCOT settlement points relevant to the given position."""
        corridor = self.find_corridor(lat, lon)
        if corridor:
            return corridor.settlement_points
        # Find nearest corridor by centroid distance
        return self._nearest_corridor_points(lat, lon)

    def _nearest_corridor_points(self, lat: float, lon: float) -> list[str]:
        if not self._corridors:
            return []

        best_dist = float("inf")
        best_corridor = self._corridors[0]
        for corridor in self._corridors:
            center_lat = (corridor.min_lat + corridor.max_lat) / 2
            center_lon = (corridor.min_lon + corridor.max_lon) / 2
            dist = (lat - center_lat) ** 2 + (lon - center_lon) ** 2
            if dist < best_dist:
                best_dist = dist
                best_corridor = corridor

        return best_corridor.settlement_points
