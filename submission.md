
# Final Project Submission

## Feature Summary

| Feature | Points |
| --- | ---: |
| Image-Based Lighting | X points | 
| HDR Rendering and RAW Environment Capture | X points | 
| ArUco AR Scene Compositing | X points | 


## 1. Image-Based Lighting

Implemented image-based lighting using HDR environment maps. The renderer samples the environment for backgrounds and reflections, and precomputes diffuse irradiance by integrating incoming light over the hemisphere for different surface normals.

During rendering, the irradiance map is sampled using the surface normal to calculate diffuse lighting. Environment rotation, intensity, irradiance resolution, and lighting options can be configured through the INI file.

**Implementation files:**
- `src/raytracer/environmentmap.h/.cpp`
- `src/raytracer/raytracer.cpp`
- `src/raytracer/raytracescene.cpp`
- `src/main.cpp`

### Tests

Tested constant and directional HDR maps, irradiance correctness, environment rotation and intensity, background and diffuse lighting toggles, reflections, and invalid configuration handling.

Automated test:
- `tests/environmentmap_tests.cpp`

Visual test configurations:
- `tests/environment_disabled.ini`
- `tests/environment_studio.ini`
- `tests/environment_studio_rotated.ini`
- `tests/environment_studio_reflection.ini`

### Results

| Environment disabled | Studio environment | Rotated environment | Reflective sphere |
| --- | --- | --- | --- |
| ![Environment disabled](tests/assets/matte_sphere_disabled.png) | ![Studio environment](tests/assets/matte_sphere_studio.png) | ![Rotated environment](tests/assets/matte_sphere_studio_rotated.png) | ![Reflective sphere](tests/assets/reflective_sphere_studio.png) |

The disabled scene shows the original lighting behavior. The other renders demonstrate HDR environment lighting, rotation, and reflections.

## 2. HDR Rendering and RAW Environment Capture

Built a Python pipeline to reconstruct HDR environment maps from photographs of a real chrome sphere.

The pipeline reads DNG RAW sensor data, performs black-level correction, demosaicing, white balancing, and exposure normalization, then merges the images while rejecting saturated pixels.

The mirror-ball reflections are converted into equirectangular HDR maps using sphere normals and reflection directions. The resulting `.hdr` files can be loaded directly into the existing C++ environment-mapping implementation.

### Capture

Captured using an iPhone 14 at ISO 64 and f/1.5:

- View A: 4 exposures, from 1/2 s to 1/160 s
- View B: 6 exposures, from 1/2 s to 1/3200 s
- RAW image resolution: 4032 × 3024

Exposure metadata and statistics:
- `output/hdr_capture/exposure_report.csv`
- `output/hdr_capture/exposure_report.md`

**Implementation files:**
- `scripts/hdr_capture/inspect_metadata.py`
- `scripts/hdr_capture/raw_pipeline.py`
- `scripts/hdr_capture/sphere_geometry.py`
- `scripts/hdr_capture/equirectangular.py`
- `scripts/hdr_capture/reconstruct.py`

### Reproduction

```bash
python3 scripts/hdr_capture/reconstruct.py \
  --input tests/assets/hdr_capture/input/hiddenworld_chrome_ball_dng.zip \
  --output output/hdr_capture \
  --view both
```

### Captured Environment Maps

| View A | View B |
| --- | --- |
| ![View A environment](output/hdr_capture/view_A/environment_preview.png) | ![View B environment](output/hdr_capture/view_B/environment_preview.png) |

Sphere annotation and coverage mask:

| View A sphere annotation | View A coverage |
| --- | --- |
| ![View A sphere annotation](output/hdr_capture/view_A/sphere_circle.png) | ![View A coverage](output/hdr_capture/view_A/coverage.png) |

### HiddenWorld Validation Renders

Loaded the captured HDR map into HiddenWorld to test diffuse illumination, environment backgrounds, and mirror reflections.

| Matte sphere | Perfect mirror sphere |
| --- | --- |
| ![Captured HDR matte sphere](output/hdr_capture/validation/classroom_view_A.png) | ![Captured HDR mirror sphere](output/hdr_capture/validation/classroom_mirror_view_A.png) |

Render configurations:
- `output/hdr_capture/classroom_environment.ini`
- `output/hdr_capture/classroom_mirror_environment.ini`

### Tests

Tested exposure normalization, saturated-pixel rejection, mirror-ball geometry, equirectangular wrapping, and HDR save/load.

```bash
python3 -m unittest discover -s tests/hdr_capture -p 'test_*.py'
```

Additional test details are in `tests/hdr_capture/README.md`.

## 3. ArUco AR Scene Compositing (Custom Feature)

Implemented an AR compositing pipeline that places existing HiddenWorld JSON scenes into real photographs using ArUco markers.

Python/OpenCV detects the marker and estimates the camera pose. The resulting camera transform and intrinsics are passed to the C++ ray tracer, which renders the scene from the matching perspective.

The renderer also outputs a visibility mask, allowing Python to composite the rendered objects over the photograph without replacing the original background.

The pipeline works with existing JSON scenes, including our forest scene.

**Implementation files:**
- `scripts/ar/aruco_pose.py`
- `scripts/ar/camera_conversion.py`
- `scripts/ar/scene_transform.py`
- `scripts/ar/composite.py`
- `scripts/ar/render_ar.py`
- `src/camera/camera.h/.cpp`
- `src/raytracer/raytracer.cpp`
- `src/raytracer/raytracescene.cpp`
- `src/main.cpp`

### Reproduction

```bash
python3 scripts/ar/render_ar.py \
  --photo tests/assets/ar/ar_library.jpg \
  --scene tests/assets/forests/forest.json \
  --renderer build-env/projects_ray \
  --output tests/assets/ar/forest_ar_result.png \
  --scene-scale 0.0075 \
  --environment-hdr assets/hdr/poly_haven_studio_1k.hdr
```

### Results

| ArUco detection | Cube composite | Visibility mask | Forest composite |
| --- | --- | --- | --- |
| ![Detected ArUco marker](tests/assets/ar/ar_cube_result_debug/detected_marker.png) | ![Cube AR composite](tests/assets/ar/ar_cube_result.png) | ![Cube visibility mask](tests/assets/ar/ar_cube_result_debug/render_mask.png) | ![Forest AR composite](tests/assets/ar/forest_ar_result_3x_marker_corrected.png) |

Additional debug outputs include projected marker corners, camera axes, generated JSON and INI files, and camera pose metadata.

### Tests

Tested marker detection, `solvePnP` reprojection, coordinate conversion, scene transformations, cube and forest compositing, visibility masks, and error handling for missing or incorrect markers.

Detailed tests and reproduction instructions are in `tests/final/README.md`.

## 4. Known Limitations

- AR pose estimation uses approximate camera intrinsics unless a calibration file is provided.
- The two chrome-ball viewpoints are reconstructed separately because their relative orientations were not calibrated.
- Some directions in the captured environment remain unobserved or saturated.
- The DNG files do not provide a usable camera color matrix, so the reconstruction applies white-balance gains without full color calibration.

## Test Documentation

- `tests/final/README.md`
- `tests/hdr_capture/README.md`

Previous ray tracer features, including primitive intersections, Phong shading, reflections, refraction, textures, antialiasing, parallel rendering, and BVH acceleration, are reused but are not counted as new final-project features.
