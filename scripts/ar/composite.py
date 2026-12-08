import cv2
import numpy as np


def composite(background_path, foreground_path, mask_path, output_path):
    background = background_path if isinstance(background_path, np.ndarray) else cv2.imread(str(background_path), cv2.IMREAD_COLOR)
    foreground = cv2.imread(str(foreground_path), cv2.IMREAD_COLOR)
    mask = cv2.imread(str(mask_path), cv2.IMREAD_GRAYSCALE)
    if background is None or foreground is None or mask is None:
        raise RuntimeError("failed to load one of the AR composite images")
    if foreground.shape[:2] != background.shape[:2] or mask.shape != background.shape[:2]:
        raise RuntimeError("AR foreground, mask, and photograph dimensions differ")
    alpha = mask.astype(np.float32)[..., None] / 255.0
    result = foreground.astype(np.float32) * alpha + background.astype(np.float32) * (1.0 - alpha)
    cv2.imwrite(str(output_path), np.clip(result, 0, 255).astype(np.uint8))
