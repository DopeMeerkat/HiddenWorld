# ArUco AR test

The photograph `tests/assets/ar/ar_library.jpg` contains a `DICT_4X4_50`
marker with ID 0. The Python wrapper detects the marker and estimates its pose,
then passes the resulting calibrated camera matrix to the C++ renderer. The
renderer writes the scene RGB image and a foreground visibility mask. The
wrapper uses the photograph wherever the renderer has no visible scene hit,
producing the final composite.

The Python dependencies are `numpy`, `opencv-python`, and
`opencv-contrib-python` (the latter provides `cv2.aruco`). From the repository
root, an approximate-intrinsics run is:

```bash
python3 scripts/ar/render_ar.py \
  --photo tests/assets/ar/ar_library.jpg \
  --scene tests/assets/ar/sample_cube.json \
  --marker-id 0 --marker-size 0.10 --dictionary DICT_4X4_50 \
  --renderer build-env/projects_ray \
  --output tests/assets/ar/ar_cube_result.png \
  --environment-hdr assets/hdr/poly_haven_studio_1k.hdr
```

The command creates an adjacent `_debug` directory containing the detected
marker, generated scene and INI, render RGB/mask images, composite, and pose
metadata. Approximate intrinsics are only a first test; calibrated mode uses a
JSON file with `fx`, `fy`, `cx`, `cy`, optional `distortion`, and optional
`image_width`/`image_height`.

Qt Creator builds can be used with the executable path from the Run Settings
or the generated build tree, for example
`build/build-projects_ray-Release/projects_ray`.
