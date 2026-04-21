"""Replay recorded ERCOT data via a local HTTP server for testing.

Serves mock ERCOT API responses so the full pipeline can be tested
without a live internet connection or real API key.
"""

from __future__ import annotations

import json
import logging
from datetime import datetime, timezone
from http.server import BaseHTTPRequestHandler, HTTPServer

logger = logging.getLogger(__name__)

MOCK_LMP_DATA = {
    "data": [
        {
            "SCEDTimestamp": datetime.now(tz=timezone.utc).isoformat(),
            "LMP": "48.50",
            "congestionComponent": "3.20",
            "lossComponent": "0.80",
            "energyComponent": "44.50",
        }
    ]
}

MOCK_ORDC_DATA = {
    "data": [
        {
            "SCEDTimestamp": datetime.now(tz=timezone.utc).isoformat(),
            "rtORDCPriceAdder": "0.0",
            "rtOnLineReservePrice": "0.0",
            "rtOffLineReservePrice": "0.0",
        }
    ]
}

MOCK_DEMAND_DATA = {
    "data": [
        {
            "timestamp": datetime.now(tz=timezone.utc).isoformat(),
            "demand": "52000",
            "hourEnding": str(datetime.now(tz=timezone.utc).hour),
        }
    ]
}

# Stress scenario: simulates grid emergency conditions
STRESS_LMP_DATA = {
    "data": [
        {
            "SCEDTimestamp": datetime.now(tz=timezone.utc).isoformat(),
            "LMP": "4500.00",
            "congestionComponent": "3800.00",
            "lossComponent": "50.00",
            "energyComponent": "650.00",
        }
    ]
}

STRESS_ORDC_DATA = {
    "data": [
        {
            "SCEDTimestamp": datetime.now(tz=timezone.utc).isoformat(),
            "rtORDCPriceAdder": "5000.0",
            "rtOnLineReservePrice": "3000.0",
            "rtOffLineReservePrice": "2000.0",
        }
    ]
}


class ErcotReplayHandler(BaseHTTPRequestHandler):
    stress_mode = False

    def do_GET(self) -> None:
        path = self.path.split("?")[0]

        if "np6-788-cd" in path or "lmp" in path:
            data = STRESS_LMP_DATA if self.stress_mode else MOCK_LMP_DATA
        elif "np6-323-cd" in path or "price_adders" in path:
            data = STRESS_ORDC_DATA if self.stress_mode else MOCK_ORDC_DATA
        elif "np6-235-cd" in path or "load" in path:
            data = MOCK_DEMAND_DATA
        else:
            self.send_response(404)
            self.end_headers()
            return

        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.end_headers()
        self.wfile.write(json.dumps(data).encode())

    def log_message(self, fmt: str, *args: object) -> None:
        logger.debug(fmt, *args)


def main() -> None:
    logging.basicConfig(level=logging.INFO, format="[%(asctime)s] [ercot-replay] %(message)s")
    port = 8089
    server = HTTPServer(("0.0.0.0", port), ErcotReplayHandler)
    logger.info("ERCOT replay server listening on port %d", port)
    logger.info("Set stress_mode=True on handler for emergency scenario testing")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    server.server_close()


if __name__ == "__main__":
    main()
