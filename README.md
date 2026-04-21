# ERCOT Grid Sentinel

Autonomous adaptive power infrastructure inspection system that fuses real-time thermal anomaly detection with live ERCOT energy market data to dynamically prioritize inspection targets based on grid stress conditions.

## Architecture

**C++/Python hybrid** running on NVIDIA Jetson Orin, mounted on DJI Matrice drone with H30T thermal+RGB camera.

```
H30T Thermal Stream -> PSDK Liveview -> NVDEC Decode -> YOLOv8 TRT @30FPS
                                                              |
                                                        [detection]
                                                              |
                                        +--------------------+--------------------+
                                        v                    v                    v
                                  Qwen2.5-VL          Risk Scoring          Orbit Planner
                                  (NL desc)       (thermal+ERCOT+hist)    (investigation)
                                        |                    |                    |
                                        +--------+---------+                    |
                                                 v                               v
                                          AR Widget Overlay              PSDK Flight Control
                                          (Pilot 2 HUD)                (pause/orbit/resume)
                                                 |
                                                 v
                                        FlightHub 2 Cloud Sync
```

## Key Capabilities

- **TensorRT YOLOv8** thermal anomaly detection at 30 FPS on edge GPU
- **ERCOT API integration** - real-time LMP, ORDC price adders, system demand
- **Stochastic risk scoring** combining thermal + grid stress + historical priors
- **Adaptive flight control** - autonomous investigation orbits on anomaly detection
- **Qwen2.5-VL-3B** natural-language anomaly descriptions
- **DJI Pilot 2 AR overlay** with risk scores and grid stress indicators
- **FlightHub 2 cloud sync** with offline-first SQLite queue

## Project Structure

```
src/           C++ core (PSDK integration, vision, inference, flight control)
py/            Python services (ERCOT client, risk scoring, VLM, cloud sync)
config/        YAML configuration (thresholds, ERCOT node mapping, weights)
tests/         C++ unit tests, Python tests, simulation mocks
models/        ONNX models and TensorRT build scripts
docker/        Jetson production and x86 dev Dockerfiles
tools/         ERCOT data snapshot, thermal annotation utilities
```

## Build

### Development (x86, mock PSDK)

```bash
mkdir build && cd build
cmake .. -DUSE_MOCK_PSDK=ON -DBUILD_TESTS=ON
make -j$(nproc)
ctest --output-on-failure
```

### Python tests

```bash
pip install -e "py/.[dev]"
pytest tests/py/ -v
```

### Production (Jetson Orin)

```bash
docker build -f docker/Dockerfile.jetson -t grid-sentinel .
```

## Configuration

- `config/default.yaml` - runtime parameters
- `config/ercot_nodes.yaml` - GPS corridor to ERCOT settlement point mapping
- `config/scoring_weights.yaml` - risk scoring parameters

Set `ERCOT_API_KEY` environment variable with your ERCOT Public API subscription key.

## ERCOT Data Products

| Product | ID | Refresh | Purpose |
|---|---|---|---|
| Real-time LMP | NP6-788-CD | 5 min | Locational Marginal Pricing at corridor nodes |
| ORDC Adders | NP6-323-CD | 5 min | Operating reserve demand curve signal |
| System Demand | NP6-235-CD | Hourly | System-wide load by weather zone |
| Indicative ORDC | NP6-325-CD | Real-time | Reliability deployment price |

## Detection Classes

`hotspot` | `damaged_insulator` | `oil_leak` | `vegetation_encroachment` | `conductor_sag` | `corona_discharge`

## Risk Scoring

`R = 0.5 * thermal + 0.3 * grid_stress + 0.2 * historical`

Levels: LOW (<0.3) | MODERATE (0.3-0.6) | HIGH (0.6-0.8) | CRITICAL (>=0.8)

Investigation orbit triggers at risk >= 0.6 (HIGH).
