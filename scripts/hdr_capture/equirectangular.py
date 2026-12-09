#!/usr/bin/env python3
"""Convert mirror-ball observations to HiddenWorld equirectangular maps."""

from __future__ import annotations

import cv2
import numpy as np


def mirror_ball_to_equirectangular(rgb: np.ndarray, directions: np.ndarray, valid: np.ndarray,
                                   width: int = 1024, height: int = 512):
    directions = directions / np.maximum(np.linalg.norm(directions, axis=-1, keepdims=True), 1e-8)
    theta = np.arccos(np.clip(directions[..., 1], -1.0, 1.0))
    phi = np.arctan2(directions[..., 2], directions[..., 0])
    u = (phi / (2.0 * np.pi) + 0.5) % 1.0
    v = np.clip(theta / np.pi, 0.0, 1.0)

    valid &= np.isfinite(rgb).all(axis=-1)
    rows, cols = np.nonzero(valid)
    px = u[valid] * width - 0.5
    py = v[valid] * height - 0.5
    x0 = np.floor(px).astype(np.int64)
    y0 = np.floor(py).astype(np.int64)
    tx = px - x0
    ty = py - y0

    accum = np.zeros((height, width, 3), dtype=np.float64)
    weights = np.zeros((height, width), dtype=np.float64)
    samples = rgb[valid]
    for dx, wx in ((0, 1.0 - tx), (1, tx)):
        for dy, wy in ((0, 1.0 - ty), (1, ty)):
            xx = (x0 + dx) % width
            yy = np.clip(y0 + dy, 0, height - 1)
            weight = wx * wy
            np.add.at(accum, (yy, xx), samples * weight[:, None])
            np.add.at(weights, (yy, xx), weight)

    result = np.divide(accum, weights[..., None], out=np.zeros_like(accum), where=weights[..., None] > 0)
    coverage = np.clip(weights, 0.0, 1.0).astype(np.float32)
    return result.astype(np.float32), coverage


def fill_preview(hdr: np.ndarray) -> np.ndarray:
    mapped = np.maximum(hdr, 0.0)
    mapped = mapped / (1.0 + mapped)
    mapped = np.power(np.clip(mapped, 0.0, 1.0), 1.0 / 2.2)
    return np.rint(mapped * 255.0).astype(np.uint8)


def save_hdr(path, rgb: np.ndarray) -> None:
    if not cv2.imwrite(str(path), cv2.cvtColor(rgb, cv2.COLOR_RGB2BGR)):
        raise RuntimeError(f"failed to write HDR image: {path}")
