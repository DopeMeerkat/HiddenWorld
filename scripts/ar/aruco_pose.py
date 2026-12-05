import json
from pathlib import Path

import cv2
import numpy as np


def make_intrinsics(width, height, fov_degrees=60.0):
    focal = 0.5 * width / np.tan(np.deg2rad(fov_degrees) * 0.5)
    return np.array([[focal, 0.0, width * 0.5],
                     [0.0, focal, height * 0.5],
                     [0.0, 0.0, 1.0]], dtype=np.float64)


def load_calibration(path, image_size):
    data = json.loads(Path(path).read_text())
    width, height = image_size
    calibration_width = data.get("image_width", width)
    calibration_height = data.get("image_height", height)
    sx = width / calibration_width
    sy = height / calibration_height
    K = np.array([[data["fx"] * sx, 0.0, data["cx"] * sx],
                  [0.0, data["fy"] * sy, data["cy"] * sy],
                  [0.0, 0.0, 1.0]], dtype=np.float64)
    distortion = np.asarray(data.get("distortion", data.get("dist_coeffs", [])), dtype=np.float64)
    return K, distortion.reshape(-1, 1)


def detect_marker(image, marker_id, dictionary_name="DICT_4X4_50"):
    if not hasattr(cv2, "aruco"):
        raise RuntimeError("OpenCV was installed without the aruco module; install opencv-contrib-python")
    dictionary_id = getattr(cv2.aruco, dictionary_name, None)
    if dictionary_id is None:
        raise ValueError(f"unknown ArUco dictionary: {dictionary_name}")
    dictionary = cv2.aruco.getPredefinedDictionary(dictionary_id)
    # The marker in a phone photograph can be small after perspective foreshortening.
    # Upscaling improves contour detection without changing the recovered coordinates.
    scale = 3.0
    work = cv2.resize(image, None, fx=scale, fy=scale, interpolation=cv2.INTER_LINEAR)
    work = cv2.cvtColor(work, cv2.COLOR_BGR2GRAY) if work.ndim == 3 else work
    parameters = cv2.aruco.DetectorParameters()
    parameters.minMarkerPerimeterRate = 0.01
    if hasattr(cv2.aruco, "ArucoDetector"):
        detector = cv2.aruco.ArucoDetector(dictionary, parameters)
        corners, ids, rejected = detector.detectMarkers(work)
    else:
        corners, ids, rejected = cv2.aruco.detectMarkers(work, dictionary)
    if corners:
        corners = [corner / scale for corner in corners]
    if ids is None:
        raise RuntimeError(f"no ArUco markers detected; requested marker id {marker_id}")
    matches = [i for i, value in enumerate(ids.reshape(-1)) if int(value) == marker_id]
    if not matches:
        found = ", ".join(str(int(value)) for value in ids.reshape(-1))
        raise RuntimeError(f"marker id {marker_id} was not detected; detected ids: {found or 'none'}")
    return corners[matches[0]].reshape(4, 2).astype(np.float64), dictionary_name, rejected


def estimate_pose(corners, K, distortion, marker_size):
    half = marker_size * 0.5
    object_points = np.array([
        [-half, half, 0.0],
        [half, half, 0.0],
        [half, -half, 0.0],
        [-half, -half, 0.0],
    ], dtype=np.float64)
    flags = getattr(cv2, "SOLVEPNP_IPPE_SQUARE", cv2.SOLVEPNP_ITERATIVE)
    ok, rvec, tvec = cv2.solvePnP(object_points, corners, K, distortion, flags=flags)
    if not ok:
        raise RuntimeError("solvePnP failed for the requested marker")
    R, _ = cv2.Rodrigues(rvec)
    projected, _ = cv2.projectPoints(object_points, rvec, tvec, K, distortion)
    error = float(np.sqrt(np.mean(np.sum((projected.reshape(-1, 2) - corners) ** 2, axis=1))))
    return object_points, R, tvec.reshape(3), error


def save_pose_debug(image, corners, marker_id, object_points, rvec, tvec, K, distortion, path):
    debug = image.copy()
    cv2.aruco.drawDetectedMarkers(debug, [corners.reshape(1, 4, 2).astype(np.float32)],
                                  np.array([[marker_id]], dtype=np.int32))
    cv2.drawFrameAxes(debug, K, distortion, rvec, tvec, 0.05, 2)
    projected, _ = cv2.projectPoints(object_points, rvec, tvec, K, distortion)
    for point in projected.reshape(-1, 2):
        cv2.circle(debug, tuple(np.round(point).astype(int)), 4, (255, 0, 255), -1)
    cv2.imwrite(str(path), debug)


def save_pose_axes(image, rvec, tvec, K, distortion, path):
    debug = image.copy()
    cv2.drawFrameAxes(debug, K, distortion, rvec, tvec, 0.05, 2)
    cv2.imwrite(str(path), debug)


def save_projected_corners(image, projected, path):
    debug = image.copy()
    for point in np.asarray(projected).reshape(-1, 2):
        cv2.circle(debug, tuple(np.round(point).astype(int)), 5, (255, 0, 255), -1)
    cv2.imwrite(str(path), debug)
