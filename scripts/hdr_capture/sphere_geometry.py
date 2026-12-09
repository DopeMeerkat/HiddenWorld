#!/usr/bin/env python3
"""Mirror-ball geometry in the camera coordinate convention."""

from __future__ import annotations

import json
from pathlib import Path

import cv2
import numpy as np


def load_circle(path: Path) -> tuple[float, float, float]:
    data = json.loads(path.read_text())
    center = data["center"]
    return float(center[0]), float(center[1]), float(data["radius"])


def save_circle_debug(image: np.ndarray, circle: tuple[float, float, float], path: Path) -> None:
    debug = cv2.cvtColor(image, cv2.COLOR_RGB2BGR)
    x, y, radius = circle
    cv2.circle(debug, (round(x), round(y)), round(radius), (0, 255, 255), 4)
    cv2.drawMarker(debug, (round(x), round(y)), (0, 0, 255), cv2.MARKER_CROSS, 30, 3)
    path.parent.mkdir(parents=True, exist_ok=True)
    cv2.imwrite(str(path), debug)


def mirror_ball_directions(shape: tuple[int, int], circle: tuple[float, float, float], rim: float = 0.04):
    height, width = shape
    cx, cy, radius = circle
    ys, xs = np.indices((height, width), dtype=np.float32)
    x = (xs - cx) / radius
    y = (ys - cy) / radius
    radial2 = x * x + y * y
    valid = radial2 < (1.0 - rim) ** 2
    z = np.sqrt(np.maximum(1.0 - radial2, 0.0))

    # The visible mirror-ball normal points toward the camera. Image +Y points
    # down, so this is a camera-space normal with +Z toward the scene.
    normal = np.stack((x, y, -z), axis=-1)
    view = np.array([0.0, 0.0, -1.0], dtype=np.float32)
    reflected = 2.0 * np.sum(normal * view, axis=-1, keepdims=True) * normal - view

    # Convert OpenCV-like camera axes (right, down, forward) to a Y-up map.
    world = np.stack((reflected[..., 0], -reflected[..., 1], reflected[..., 2]), axis=-1)
    return world, valid
