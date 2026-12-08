# Captured HDR Environment Outputs

The capture was decoded from the original DNG sensor data with rawpy. The
archive contains four exposures for View A and six for View B. All frames report
ISO 64 and aperture 1.5; shutter times and saturation statistics are in
`exposure_report.csv` and `exposure_report.md`.

The current reconstruction produces independent per-view environments:

- `view_A/environment.hdr`
- `view_B/environment.hdr`

Each view also contains a merged camera-view HDR, tone-mapped previews, a
circle diagnostic, exposure-stack coverage, equirectangular coverage, and
alignment estimates.

The DNGs report an empty camera XYZ matrix. The reconstruction therefore uses
the actual Bayer pattern (`BGGR`) and camera white-balance gains, without
pretending that a missing color matrix is available. The outputs are linear
relative radiance maps; the PNG files are previews only.

The central camera/person reflection and saturated highlights leave a visible
unmeasured region in the coverage masks. Those regions are preserved as zero
radiance rather than silently filled. The two camera viewpoints have not yet
been merged because their relative orientation is not calibrated.

Validation renders are in `validation/` and use the existing HiddenWorld
environment-map implementation:

- `classroom_view_A.png`: matte sphere.
- `classroom_mirror_view_A.png`: perfect mirror sphere.

Reproduce the reconstruction with:

```bash
python3 scripts/hdr_capture/reconstruct.py \
  --input tests/assets/hdr_capture/input/hiddenworld_chrome_ball_dng.zip \
  --output output/hdr_capture \
  --view both
```

The circle annotations are in
`tests/assets/hdr_capture/annotations/`. They are initial Hough-assisted
annotations and should be refined if higher geometric accuracy is needed.
