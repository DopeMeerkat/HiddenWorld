import numpy as np


def camera_to_world_from_marker_pose(R_marker_to_cv, t_marker_to_cv):
    """Convert OpenCV marker pose to HiddenWorld Y-up camera-to-world.

    OpenCV camera coordinates are (+X right, +Y down, +Z forward).
    HiddenWorld camera coordinates are (+X right, +Y up, -Z forward).
    Marker coordinates use (+X right, +Y down on the paper, +Z out of paper).
    The marker-world frame is Y-up with the camera on +Y: world X = marker X,
    world Y = marker Z, world Z = -marker Y.
    """
    cv_to_hidden_camera = np.diag([1.0, -1.0, -1.0])
    marker_to_world = np.array([[1.0, 0.0, 0.0],
                                [0.0, 0.0, 1.0],
                                [0.0, -1.0, 0.0]])
    marker_to_cv = np.eye(4)
    marker_to_cv[:3, :3] = R_marker_to_cv
    marker_to_cv[:3, 3] = t_marker_to_cv
    camera_from_world = np.eye(4)
    camera_from_world[:3, :3] = cv_to_hidden_camera @ marker_to_cv[:3, :3] @ marker_to_world.T
    camera_from_world[:3, 3] = cv_to_hidden_camera @ marker_to_cv[:3, 3]
    return np.linalg.inv(camera_from_world)


def project_hidden_points(points, camera_to_world, K):
    points = np.asarray(points, dtype=np.float64)
    world_to_camera = np.linalg.inv(camera_to_world)
    camera = (world_to_camera[:3, :3] @ points.T + world_to_camera[:3, 3:4]).T
    pixels = np.empty((len(points), 2), dtype=np.float64)
    pixels[:, 0] = K[0, 0] * camera[:, 0] / -camera[:, 2] + K[0, 2]
    pixels[:, 1] = K[1, 1] * camera[:, 1] / camera[:, 2] + K[1, 2]
    return pixels
