"""ZMQ server that receives flagged frames from C++ and runs VLM inference.

Runs as a separate process to isolate Python GIL from the C++ real-time pipeline.
Protocol:
  PULL socket receives: [metadata_json, thermal_bytes, rgb_bytes]
  PUB socket publishes: [result_json]
"""

from __future__ import annotations

import json
import logging
import signal
import sys

import zmq

from grid_sentinel.vlm.prompt_templates import format_anomaly_prompt
from grid_sentinel.vlm.qwen_inference import generate_description

logger = logging.getLogger(__name__)

DEFAULT_PULL_ENDPOINT = "ipc:///tmp/grid_sentinel_vlm.sock"
DEFAULT_PUB_ENDPOINT = "ipc:///tmp/grid_sentinel_vlm_result.sock"


class VlmServer:
    def __init__(
        self,
        pull_endpoint: str = DEFAULT_PULL_ENDPOINT,
        pub_endpoint: str = DEFAULT_PUB_ENDPOINT,
    ) -> None:
        self._pull_endpoint = pull_endpoint
        self._pub_endpoint = pub_endpoint
        self._running = False
        self._ctx: zmq.Context | None = None
        self._pull: zmq.Socket | None = None
        self._pub: zmq.Socket | None = None

    def _setup_sockets(self) -> None:
        self._ctx = zmq.Context()
        self._pull = self._ctx.socket(zmq.PULL)
        self._pull.connect(self._pull_endpoint)

        self._pub = self._ctx.socket(zmq.PUB)
        self._pub.bind(self._pub_endpoint)

        logger.info("VLM server sockets ready (pull=%s, pub=%s)",
                     self._pull_endpoint, self._pub_endpoint)

    def run(self) -> None:
        self._setup_sockets()
        self._running = True
        logger.info("VLM server started, waiting for flagged frames...")

        while self._running:
            try:
                if not self._pull.poll(timeout=1000):
                    continue

                # Receive multipart: [metadata, thermal_bytes, rgb_bytes]
                parts = self._pull.recv_multipart()
                if len(parts) < 3:
                    logger.warning("Received incomplete message (%d parts)", len(parts))
                    continue

                metadata = json.loads(parts[0])
                thermal_bytes = parts[1]
                rgb_bytes = parts[2]

                frame_id = metadata.get("frame_id", 0)
                width = metadata.get("width", 640)
                height = metadata.get("height", 512)
                location = metadata.get("location", {})
                detections = metadata.get("detections", [])

                if not detections:
                    continue

                # Use the highest-confidence detection for the prompt
                best_det = max(detections, key=lambda d: d.get("confidence", 0))

                prompt = format_anomaly_prompt(
                    lat=location.get("lat", 0.0),
                    lon=location.get("lon", 0.0),
                    alt=location.get("alt", 0.0),
                    class_name=best_det.get("class", "unknown"),
                    confidence=best_det.get("confidence", 0.0),
                    delta_t=best_det.get("thermal_delta", 0.0),
                    settlement_point=metadata.get("settlement_point", "N/A"),
                    lmp=metadata.get("lmp", 0.0),
                    stress_level=metadata.get("stress_level", "NORMAL"),
                )

                description = generate_description(
                    thermal_frame=thermal_bytes,
                    rgb_frame=rgb_bytes,
                    width=width,
                    height=height,
                    prompt=prompt,
                )

                result = json.dumps({
                    "frame_id": frame_id,
                    "description": description,
                })
                self._pub.send_string(result)
                logger.info("Published VLM result for frame %d", frame_id)

            except zmq.ZMQError as e:
                if e.errno == zmq.ETERM:
                    break
                logger.exception("ZMQ error in VLM server")
            except Exception:
                logger.exception("Error processing frame in VLM server")

    def stop(self) -> None:
        self._running = False
        if self._pull:
            self._pull.close()
        if self._pub:
            self._pub.close()
        if self._ctx:
            self._ctx.term()
        logger.info("VLM server stopped")


def main() -> None:
    logging.basicConfig(
        level=logging.INFO,
        format="[%(asctime)s] [%(levelname)s] [vlm] %(message)s",
    )

    server = VlmServer()

    def handle_signal(sig: int, frame: object) -> None:
        logger.info("Received signal %d, shutting down", sig)
        server.stop()
        sys.exit(0)

    signal.signal(signal.SIGINT, handle_signal)
    signal.signal(signal.SIGTERM, handle_signal)

    server.run()


if __name__ == "__main__":
    main()
