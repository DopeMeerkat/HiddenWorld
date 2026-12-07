import tempfile
import unittest
from pathlib import Path

import cv2
import numpy as np

from scripts.hdr_capture.equirectangular import mirror_ball_to_equirectangular, save_hdr
from scripts.hdr_capture.raw_pipeline import confidence_for_linear, radiometric_normalize
from scripts.hdr_capture.sphere_geometry import mirror_ball_directions


class HDRCaptureTest(unittest.TestCase):
    def test_exposure_normalization(self):
        image = np.full((2, 2, 3), 0.25, dtype=np.float32)
        long = radiometric_normalize(image, 0.5, 64.0, 64.0)
        short = radiometric_normalize(image, 0.125, 64.0, 64.0)
        self.assertTrue(np.allclose(short, long * 4.0))

    def test_saturated_pixels_are_rejected(self):
        image = np.array([[[0.5, 0.5, 0.5], [1.0, 0.2, 0.2]]], dtype=np.float32)
        usable, confidence = confidence_for_linear(image)
        self.assertTrue(np.all(usable[0, 0]))
        self.assertFalse(usable[0, 1, 0])
        self.assertEqual(confidence[0, 1, 0], 0.0)

    def test_mirror_ball_center_and_rim_directions(self):
        directions, valid = mirror_ball_directions((101, 101), (50.0, 50.0, 50.0), rim=0.01)
        self.assertTrue(valid[50, 50])
        self.assertTrue(np.allclose(directions[50, 50], [0.0, 0.0, -1.0]))
        self.assertFalse(valid[50, 0])

    def test_equirectangular_seam_wraps(self):
        rgb = np.ones((3, 3, 3), dtype=np.float32)
        directions = np.zeros((3, 3, 3), dtype=np.float32)
        directions[..., 0] = -1.0
        directions[:, 0, 2] = 1e-4
        directions[:, -1, 2] = -1e-4
        valid = np.ones((3, 3), dtype=bool)
        environment, coverage = mirror_ball_to_equirectangular(rgb, directions, valid, 8, 4)
        self.assertGreater(coverage[:, 0].max(), 0.0)
        self.assertGreater(coverage[:, -1].max(), 0.0)
        self.assertTrue(np.all(np.isfinite(environment)))

    def test_hdr_round_trip_preserves_values_above_one(self):
        image = np.array([[[2.0, 0.5, 4.0]]], dtype=np.float32)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "round_trip.hdr"
            save_hdr(path, image)
            loaded = cv2.cvtColor(cv2.imread(str(path), cv2.IMREAD_ANYDEPTH | cv2.IMREAD_COLOR), cv2.COLOR_BGR2RGB)
        self.assertTrue(np.allclose(loaded[0, 0], image[0, 0], rtol=0.02, atol=0.02))


if __name__ == "__main__":
    unittest.main()
