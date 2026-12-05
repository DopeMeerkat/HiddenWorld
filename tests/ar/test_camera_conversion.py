import unittest

import numpy as np
import cv2

from scripts.ar.camera_conversion import camera_to_world_from_marker_pose, project_hidden_points


class CameraConversionTest(unittest.TestCase):
    def test_synthetic_solvepnp_reprojects_marker(self):
        K = np.array([[500.0, 0.0, 320.0], [0.0, 500.0, 240.0], [0.0, 0.0, 1.0]])
        points = np.array([[-0.05, 0.05, 0.0], [0.05, 0.05, 0.0],
                           [0.05, -0.05, 0.0], [-0.05, -0.05, 0.0]])
        rvec = np.array([[0.1], [0.2], [-0.05]])
        tvec = np.array([[0.1], [-0.05], [0.8]])
        image, _ = cv2.projectPoints(points, rvec, tvec, K, None)
        ok, recovered_rvec, recovered_tvec = cv2.solvePnP(
            points, image.reshape(-1, 2), K, None, flags=cv2.SOLVEPNP_IPPE_SQUARE)
        self.assertTrue(ok)
        reprojection, _ = cv2.projectPoints(points, recovered_rvec, recovered_tvec, K, None)
        self.assertLess(float(np.max(np.abs(reprojection.reshape(-1, 2) - image.reshape(-1, 2)))), 1e-4)

    def test_identity_marker_pose_uses_selected_marker_normal(self):
        camera_to_world = camera_to_world_from_marker_pose(np.eye(3), np.array([0.0, 0.0, 1.0]))
        position = camera_to_world[:3, 3]
        self.assertTrue(np.allclose(position, [0.0, -1.0, 0.0]))

    def test_projection_uses_hiddenworld_forward_axis(self):
        camera_to_world = np.eye(4)
        K = np.array([[100.0, 0.0, 50.0], [0.0, 100.0, 50.0], [0.0, 0.0, 1.0]])
        pixels = project_hidden_points(np.array([[0.0, 0.0, -1.0], [0.1, 0.0, -1.0]]), camera_to_world, K)
        self.assertTrue(np.allclose(pixels, [[50.0, 50.0], [60.0, 50.0]]))


if __name__ == "__main__":
    unittest.main()
