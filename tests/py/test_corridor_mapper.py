"""Tests for GPS -> ERCOT settlement point corridor mapping."""

import tempfile
from pathlib import Path

import yaml

from grid_sentinel.risk.corridor_mapper import CorridorMapper

SAMPLE_CONFIG = {
    "weather_zone": "SOUTH_CENTRAL",
    "corridors": [
        {
            "name": "Temple-Killeen 345kV",
            "settlement_points": ["TEMPLE_RN", "KILLEEN_RN"],
            "gps_bbox": {
                "min_lat": 31.05,
                "min_lon": -97.45,
                "max_lat": 31.15,
                "max_lon": -97.30,
            },
            "voltage_kv": 345,
            "owner": "Oncor",
        },
        {
            "name": "Round Rock Sub",
            "settlement_points": ["RRCK_ALL"],
            "gps_bbox": {
                "min_lat": 30.50,
                "min_lon": -97.70,
                "max_lat": 30.52,
                "max_lon": -97.68,
            },
            "voltage_kv": 138,
            "owner": "Oncor",
        },
    ],
}


def _write_config(tmp_path: Path) -> Path:
    config_file = tmp_path / "ercot_nodes.yaml"
    config_file.write_text(yaml.dump(SAMPLE_CONFIG))
    return config_file


class TestCorridorMapper:
    def test_load(self, tmp_path: Path) -> None:
        mapper = CorridorMapper()
        mapper.load(_write_config(tmp_path))
        assert mapper.weather_zone == "SOUTH_CENTRAL"

    def test_find_corridor_inside_bbox(self, tmp_path: Path) -> None:
        mapper = CorridorMapper()
        mapper.load(_write_config(tmp_path))
        corridor = mapper.find_corridor(31.10, -97.40)
        assert corridor is not None
        assert corridor.name == "Temple-Killeen 345kV"

    def test_find_corridor_outside_bbox(self, tmp_path: Path) -> None:
        mapper = CorridorMapper()
        mapper.load(_write_config(tmp_path))
        corridor = mapper.find_corridor(29.0, -95.0)
        assert corridor is None

    def test_get_settlement_points_inside(self, tmp_path: Path) -> None:
        mapper = CorridorMapper()
        mapper.load(_write_config(tmp_path))
        points = mapper.get_settlement_points(30.51, -97.69)
        assert "RRCK_ALL" in points

    def test_get_settlement_points_outside_returns_nearest(self, tmp_path: Path) -> None:
        mapper = CorridorMapper()
        mapper.load(_write_config(tmp_path))
        points = mapper.get_settlement_points(30.0, -97.0)
        assert len(points) > 0

    def test_corridor_voltage(self, tmp_path: Path) -> None:
        mapper = CorridorMapper()
        mapper.load(_write_config(tmp_path))
        corridor = mapper.find_corridor(31.10, -97.40)
        assert corridor is not None
        assert corridor.voltage_kv == 345
