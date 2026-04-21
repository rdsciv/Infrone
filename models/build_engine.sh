#!/bin/bash
# Build TensorRT engine from ONNX model on target hardware (Jetson Orin)
# Engine files are architecture-specific and must be built on the target device.
#
# Usage: ./build_engine.sh [--fp16] [--int8]

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ONNX_MODEL="${SCRIPT_DIR}/yolov8_thermal.onnx"
OUTPUT_ENGINE="${SCRIPT_DIR}/yolov8_thermal.engine"
PRECISION="--fp16"

while [[ $# -gt 0 ]]; do
    case $1 in
        --fp16) PRECISION="--fp16"; shift ;;
        --int8) PRECISION="--int8"; shift ;;
        --fp32) PRECISION=""; shift ;;
        *) echo "Unknown option: $1"; exit 1 ;;
    esac
done

if [ ! -f "${ONNX_MODEL}" ]; then
    echo "Error: ONNX model not found at ${ONNX_MODEL}"
    echo "Export from ultralytics: yolo export model=yolov8s.pt format=onnx imgsz=640"
    exit 1
fi

echo "Building TensorRT engine..."
echo "  ONNX:   ${ONNX_MODEL}"
echo "  Output: ${OUTPUT_ENGINE}"
echo "  Precision: ${PRECISION:-fp32}"

/usr/src/tensorrt/bin/trtexec \
    --onnx="${ONNX_MODEL}" \
    --saveEngine="${OUTPUT_ENGINE}" \
    ${PRECISION} \
    --workspace=4096 \
    --minShapes=images:1x3x640x640 \
    --optShapes=images:1x3x640x640 \
    --maxShapes=images:1x3x640x640 \
    --verbose

echo "Engine built successfully: ${OUTPUT_ENGINE}"
echo "Size: $(du -h "${OUTPUT_ENGINE}" | cut -f1)"
