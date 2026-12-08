#!/usr/bin/env python3
import argparse
import json
import subprocess
import tempfile
from pathlib import Path

import cv2
import numpy as np

from aruco_pose import (detect_marker, estimate_pose, load_calibration,
                        make_intrinsics, save_pose_axes, save_pose_debug,
                        save_projected_corners)
from camera_conversion import camera_to_world_from_marker_pose, project_hidden_points
from composite import composite
from scene_transform import wrap_scene


def args():
    parser = argparse.ArgumentParser(description="Render a HiddenWorld scene into an ArUco photograph")
    parser.add_argument("--photo", required=True)
    parser.add_argument("--scene", required=True)
    parser.add_argument("--renderer", required=True)
    parser.add_argument("--output", required=True)
    parser.add_argument("--marker-id", type=int, default=0)
    parser.add_argument("--marker-size", type=float, default=0.10)
    parser.add_argument("--dictionary", default="DICT_4X4_50")
    parser.add_argument("--calibration", choices=("approximate", "calibrated"), default="approximate")
    parser.add_argument("--calibration-file")
    parser.add_argument("--fov-degrees", type=float, default=60.0)
    parser.add_argument("--scene-scale", type=float, default=1.0)
    parser.add_argument("--scene-translate", nargs=3, type=float, default=(0.0, 0.0, 0.0))
    parser.add_argument("--scene-rotate-y", type=float, default=0.0)
    parser.add_argument("--samples-per-pixel", type=int, default=1)
    parser.add_argument("--super-sample", action="store_true")
    parser.add_argument("--textures", action=argparse.BooleanOptionalAction, default=True)
    parser.add_argument("--normal-mapping", action=argparse.BooleanOptionalAction, default=True)
    parser.add_argument("--fog", action=argparse.BooleanOptionalAction, default=True)
    parser.add_argument("--shadows", action=argparse.BooleanOptionalAction, default=False)
    parser.add_argument("--ambient-occlusion", action=argparse.BooleanOptionalAction, default=True)
    parser.add_argument("--ray-differentials", action=argparse.BooleanOptionalAction, default=True)
    parser.add_argument("--environment-lighting", action=argparse.BooleanOptionalAction, default=True)
    parser.add_argument("--environment-hdr")
    parser.add_argument("--environment-rotation", type=float, default=0.0)
    parser.add_argument("--environment-intensity", type=float, default=1.0)
    parser.add_argument("--fog-density", type=float, default=0.12)
    parser.add_argument("--fog-density-freq", type=float, default=1.0)
    parser.add_argument("--fog-g", type=float, default=0.35)
    parser.add_argument("--fog-sigma-a", type=float, default=0.05)
    parser.add_argument("--fog-sigma-s", type=float, default=0.8)
    parser.add_argument("--fog-radius", type=float, default=8.0)
    parser.add_argument("--fog-center", nargs=3, type=float, default=(0.0, 1.0, -4.0))
    return parser.parse_args()


def main():
    options = args()
    root = Path(options.output).resolve().parent
    debug = root / (Path(options.output).stem + "_debug")
    debug.mkdir(parents=True, exist_ok=True)
    photo = cv2.imread(options.photo, cv2.IMREAD_COLOR)
    if photo is None:
        raise SystemExit(f"failed to load photograph: {options.photo}")
    height, width = photo.shape[:2]

    if options.calibration == "calibrated":
        if not options.calibration_file:
            raise SystemExit("--calibration-file is required for calibrated mode")
        K, distortion = load_calibration(options.calibration_file, (width, height))
        effective_photo = cv2.undistort(photo, K, distortion)
    else:
        K, distortion = make_intrinsics(width, height, options.fov_degrees), np.zeros((0, 1))
        effective_photo = photo
        print("WARNING: using approximate camera intrinsics; calibrate the camera for accurate alignment")

    corners, dictionary_name, _ = detect_marker(effective_photo, options.marker_id, options.dictionary)
    object_points, R, tvec, reprojection_error = estimate_pose(
        corners, K, distortion, options.marker_size)
    camera_to_world = camera_to_world_from_marker_pose(R, tvec)
    rvec = cv2.Rodrigues(R)[0]
    save_pose_debug(effective_photo, corners, options.marker_id, object_points,
                    rvec, tvec, K, distortion, debug / "detected_marker.png")
    projected, _ = cv2.projectPoints(object_points, rvec, tvec, K, distortion)
    save_pose_axes(effective_photo, rvec, tvec, K, distortion, debug / "pose_axes.png")
    save_projected_corners(effective_photo, projected, debug / "projected_corners.png")

    generated_scene = debug / "generated_scene.json"
    wrap_scene(options.scene, generated_scene, options.scene_scale,
               options.scene_translate, options.scene_rotate_y)
    render_rgb = debug / "render_rgb.png"
    render_mask = debug / "render_mask.png"
    render_ini = debug / "generated_render.ini"
    matrix = " ".join(f"{value:.10g}" for value in camera_to_world.flatten(order="F"))
    environment = options.environment_hdr if options.environment_lighting else None
    lines = [
        "[IO]", f"scene = {generated_scene}", f"output = {render_rgb}", f"mask = {render_mask}",
        "", "[Canvas]", f"width = {width}", f"height = {height}",
        "", "[Feature]", "shadows = " + ("true" if options.shadows else "false"), "reflect = true", "refract = false",
        "texture = " + ("true" if options.textures else "false"),
        "normal-mapping = " + ("true" if options.normal_mapping else "false"),
        "ambient-occlusion = " + ("true" if options.ambient_occlusion else "false"),
        "reflection-ambient-occlusion = false", "mipmapping = true",
        "texture-filter = trilinear",
        "ray-differentials = " + ("true" if options.ray_differentials else "false"),
        "parallel = true", "super-sample = " + ("true" if options.super_sample else "false"),
        "acceleration = true",
        "depthoffield = false", "ar-foreground = true", "calibrated-camera = true",
        "volume = " + ("true" if options.fog else "false"),
        "environment-mapping = " + ("true" if environment else "false"),
        "environment-background = false", "environment-diffuse = " + ("true" if environment else "false"),
        "hdr-tone-mapping = true", "", "[Settings]", "maximum-recursive-depth = 4",
        f"samples-per-pixel = {options.samples_per_pixel}", f"camera-fx = {K[0, 0]}", f"camera-fy = {K[1, 1]}",
        f"camera-cx = {K[0, 2]}", f"camera-cy = {K[1, 2]}",
        f"camera-world-matrix = {matrix}", "hdr-exposure = 1.0",
        f"fog-density = {options.fog_density}",
        f"fog-density-freq = {options.fog_density_freq}",
        f"fog-g = {options.fog_g}",
        f"fog-sigma-a = {options.fog_sigma_a}",
        f"fog-sigma-s = {options.fog_sigma_s}",
        f"fog-radius = {options.fog_radius}",
        f"fog-center-x = {options.fog_center[0]}",
        f"fog-center-y = {options.fog_center[1]}",
        f"fog-center-z = {options.fog_center[2]}",
    ]
    if environment:
        lines += [f"environment-hdr-path = {Path(environment).resolve()}",
                  f"environment-rotation = {options.environment_rotation}",
                  f"environment-intensity = {options.environment_intensity}",
                  "irradiance-width = 32", "irradiance-height = 16"]
    render_ini.write_text("\n".join(lines) + "\n")
    subprocess.run([str(Path(options.renderer).resolve()), str(render_ini)], check=True)

    pose = {
        "image_size": [width, height], "marker_dictionary": dictionary_name,
        "marker_id": options.marker_id, "marker_size": options.marker_size,
        "intrinsics": K.tolist(), "distortion": distortion.reshape(-1).tolist(),
        "rvec": rvec.reshape(-1).tolist(), "tvec": tvec.tolist(),
        "camera_to_world": camera_to_world.tolist(), "reprojection_error_pixels": reprojection_error,
         "coordinate_conversion": "OpenCV camera (x right, y down, z forward) to HiddenWorld camera (x right, y up, -z forward); marker +Z maps to world +Y and marker +Y maps to world -Z.",
    }
    (debug / "pose.json").write_text(json.dumps(pose, indent=2) + "\n")
    composite(effective_photo, render_rgb, render_mask, options.output)
    print(f"saved AR composite to {options.output}")


if __name__ == "__main__":
    main()
