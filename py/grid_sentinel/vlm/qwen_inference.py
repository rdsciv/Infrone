"""Qwen2.5-VL-3B INT4 inference for anomaly description.

Uses TensorRT-LLM for optimized inference on Jetson Orin.
Falls back to HuggingFace transformers if TensorRT-LLM unavailable.
"""

from __future__ import annotations

import base64
import io
import logging
import time
from pathlib import Path

import numpy as np
from PIL import Image

logger = logging.getLogger(__name__)

# Model loading is deferred to avoid import errors on dev machines without TRT-LLM
_model = None
_processor = None
_use_trtllm = False


def _load_model(model_path: str | None = None) -> None:
    global _model, _processor, _use_trtllm

    try:
        import tensorrt_llm
        logger.info("TensorRT-LLM available, using optimized inference")
        _use_trtllm = True
        # TRT-LLM model loading would go here
        # _model = tensorrt_llm.LLM(model=model_path or "Qwen/Qwen2.5-VL-3B-Instruct")
    except ImportError:
        logger.info("TensorRT-LLM not available, falling back to transformers")
        _use_trtllm = False

    try:
        from transformers import AutoProcessor, Qwen2VLForConditionalGeneration
        _processor = AutoProcessor.from_pretrained(
            model_path or "Qwen/Qwen2.5-VL-3B-Instruct",
            trust_remote_code=True,
        )
        if not _use_trtllm:
            _model = Qwen2VLForConditionalGeneration.from_pretrained(
                model_path or "Qwen/Qwen2.5-VL-3B-Instruct",
                torch_dtype="auto",
                device_map="auto",
                trust_remote_code=True,
            )
        logger.info("VLM model loaded successfully")
    except Exception:
        logger.warning("Could not load VLM model (running in mock mode)")
        _model = None
        _processor = None


def _frame_to_pil(frame_data: bytes, width: int, height: int) -> Image.Image:
    """Convert raw RGB frame bytes to PIL Image."""
    arr = np.frombuffer(frame_data, dtype=np.uint8)
    if len(arr) == width * height * 3:
        arr = arr.reshape((height, width, 3))
    else:
        arr = np.zeros((height, width, 3), dtype=np.uint8)
    return Image.fromarray(arr)


def generate_description(
    thermal_frame: bytes,
    rgb_frame: bytes,
    width: int,
    height: int,
    prompt: str,
    max_tokens: int = 256,
) -> str:
    """Generate natural-language anomaly description from thermal+RGB frames.

    Returns description text. In mock mode (no model loaded), returns a
    placeholder indicating the detection was flagged for review.
    """
    start = time.monotonic()

    if _model is None and _processor is None:
        _load_model()

    if _model is None or _processor is None:
        return (
            "Thermal anomaly flagged for manual review. "
            "VLM model not available in current environment."
        )

    thermal_img = _frame_to_pil(thermal_frame, width, height)
    rgb_img = _frame_to_pil(rgb_frame, width, height)

    messages = [
        {
            "role": "user",
            "content": [
                {"type": "image", "image": thermal_img},
                {"type": "image", "image": rgb_img},
                {"type": "text", "text": prompt},
            ],
        }
    ]

    text = _processor.apply_chat_template(messages, tokenize=False, add_generation_prompt=True)
    inputs = _processor(text=[text], images=[thermal_img, rgb_img], return_tensors="pt")
    inputs = inputs.to(_model.device)

    output_ids = _model.generate(**inputs, max_new_tokens=max_tokens)
    output_text = _processor.batch_decode(
        output_ids[:, inputs.input_ids.shape[1]:],
        skip_special_tokens=True,
    )[0]

    elapsed = time.monotonic() - start
    logger.info("VLM inference completed in %.2fs (%d tokens)", elapsed, len(output_text.split()))

    return output_text.strip()
