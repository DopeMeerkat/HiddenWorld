# Final Project Test Cases

These cases document the evidence for the features currently implemented in
the repository. Run commands from the repository root.

## Common Setup

Build the C++ renderer and tests:

```bash
cmake --build build-env -j2
ctest --test-dir build-env --output-on-failure
```

Run the Python AR tests:

```bash
python3 -m unittest discover -s tests/ar -p 'test_*.py'
```

## Image-Based Lighting

### IBL-01: Environment Disabled

Command:

```bash
build-env/projects_ray tests/environment_disabled.ini
```

Expected:

- No HDR environment is loaded.
- No environment background appears.
- No environment diffuse lighting appears.
- The result provides the baseline for comparison with the enabled cases.

Output: `tests/assets/matte_sphere_disabled.png`

### IBL-02: Environment Background and Diffuse Lighting

Command:

```bash
build-env/projects_ray tests/environment_studio.ini
```

Expected:

- The HDR environment is visible behind the sphere.
- The sphere receives diffuse illumination from the HDR environment.
- The render differs from `IBL-01` in both the background and sphere shading.

Output: `tests/assets/matte_sphere_studio.png`

### IBL-03: Environment Rotation

Command:

```bash
build-env/projects_ray tests/environment_studio_rotated.ini
```

Expected:

- The environment lighting direction changes when rotation changes from `0`
  degrees to `180` degrees.
- The environment remains continuous at the horizontal wrap boundary.

Output: `tests/assets/matte_sphere_studio_rotated.png`

### IBL-04: Environment Reflections

Command:

```bash
build-env/projects_ray tests/environment_studio_reflection.ini
```

Expected:

- The reflective sphere shows the HDR environment.
- Reflection sampling uses environment radiance rather than the diffuse
  irradiance cache.

Output: `tests/assets/reflective_sphere_studio.png`

### IBL-05: Constant Environment Invariant

Command:

```bash
build-env/environmentmap_tests
```

Expected:

- Raw radiance remains constant for different sample directions.
- Irradiance is approximately `pi * radiance` for every normal direction.

This is covered by `tests/environmentmap_tests.cpp`.

### IBL-06: Directional Environment Response

Command:

```bash
build-env/environmentmap_tests
```

Expected:

- A normal facing the bright lobe receives more irradiance than the opposite
  normal.
- Rotating the environment changes which normal receives the bright lobe.

This is covered by `tests/environmentmap_tests.cpp` using
`tests/assets/directional.hdr`.

### IBL-07: Invalid Configuration

Test cases:

- Missing HDR file.
- Non-positive environment intensity.
- Non-positive irradiance width or height.

Expected:

- The environment reports an invalid state.
- The renderer does not silently treat a malformed environment as valid.

The validation paths are implemented in `src/raytracer/environmentmap.cpp`.

## ArUco AR Scene Compositing

### AR-01: Marker Detection

Command:

```bash
python3 scripts/ar/render_ar.py \
  --photo tests/assets/ar/ar_library.jpg \
  --scene tests/assets/ar/sample_cube.json \
  --renderer build-env/projects_ray \
  --output tests/assets/ar/ar_cube_result.png
```

Expected:

- `DICT_4X4_50` marker ID `0` is detected.
- `detected_marker.png` overlays the correct marker.
- `pose_axes.png` and `projected_corners.png` align with the marker.

### AR-02: Pose Reprojection

Command:

```bash
python3 -m unittest tests/ar/test_camera_conversion.py
```

Expected:

- Synthetic marker points can be recovered with `solvePnP`.
- Reprojected corners remain within the test tolerance.
- The coordinate conversion preserves the HiddenWorld forward axis.

### AR-03: Scene Transform

Command:

```bash
python3 -m unittest tests/ar/test_scene_transform.py
```

Expected:

- An input JSON scene can be wrapped without losing its scene data.
- Scale, translation, and rotation are represented by the generated wrapper
  group.

### AR-04: Cube Composite

Command:

```bash
python3 scripts/ar/render_ar.py \
  --photo tests/assets/ar/ar_library.jpg \
  --scene tests/assets/ar/sample_cube.json \
  --renderer build-env/projects_ray \
  --output tests/assets/ar/ar_cube_result.png \
  --environment-hdr assets/hdr/poly_haven_studio_1k.hdr
```

Expected:

- The cube is rendered using the marker-derived camera matrix.
- `render_mask.png` contains the cube silhouette.
- The final composite preserves the photograph outside the cube mask.

### AR-05: Forest Scene Composite

Command:

```bash
python3 scripts/ar/render_ar.py \
  --photo tests/assets/ar/ar_library.jpg \
  --scene tests/assets/forests/forest.json \
  --renderer build-env/projects_ray \
  --output tests/assets/ar/forest_ar_result.png \
  --scene-scale 0.0075 \
  --environment-hdr assets/hdr/poly_haven_studio_1k.hdr
```

Expected:

- The forest is rendered upright on the marker plane.
- The forest is approximately three times the physical marker size.
- The photograph remains visible outside the forest geometry.
- The debug directory contains the generated scene, renderer configuration,
  RGB render, mask, pose, and composite inputs.

### AR-06: Mask and Background Behavior

Inspect:

- `forest_ar_result_debug/render_rgb.png`
- `forest_ar_result_debug/render_mask.png`
- `forest_ar_result.png`

Expected:

- The standalone raytracer RGB image is black where no scene geometry is hit.
- The mask is nonzero only where scene geometry is visible.
- The final composite uses the original photograph where the mask is zero.

### AR-07: Marker Failure Handling

Run the pipeline with an incorrect marker ID or dictionary, for example:

```bash
python3 scripts/ar/render_ar.py \
  --photo tests/assets/ar/ar_library.jpg \
  --scene tests/assets/ar/sample_cube.json \
  --renderer build-env/projects_ray \
  --output /tmp/ar_failure.png \
  --marker-id 99
```

Expected:

- The command fails with a clear marker-detection error.
- No invalid camera matrix or misleading composite is produced.

## Deferred HDR Rendering Tests

These are placeholders for the later HDR-rendering feature:

- Compare linear HDR values before tone mapping.
- Test exposure changes on the same scene.
- Test bright values above `1.0` without premature clamping.
- Compare tone-mapping output against a known reference.
- Verify that reflections, diffuse lighting, and background radiance all use
  consistent physical intensity units.
