# Mirror ball RAW exposure captures for HiddenWorld

These are original uploaded DNG images, grouped into two camera viewpoints. Treat each viewpoint as its own exposure stack. DO NOT HDR-merge different viewpoints directly.

View A: APC_0015, 0016, 0017, 0018 (4 files).
View B: APC_0023, 0025, 0026, 0027, 0028, 0029 (6 files).

User reports the brightest capture was 1/2 second. Exact shutter/ISO/aperture metadata for each frame MUST be read directly from the DNG (and independently checked); not all intended exposures were supplied in this chat. Previous conversational shutter mapping is NOT authoritative metadata.

Preserve linear RAW data (black level, white level, color calibration, response), and use true exposure durations and ISO values. Inspect whether capture sets are registered and estimate geometry separately per view. Capture with one approximately spherical reflective ball on a table; a camera/person reflection, table occlusion and a visible ball seam may require masking. View orientations are not calibrated; do not stitch with an assumed yaw difference. Start with a one-view HDR map, then register/reconcile the second view.

Target output: a float 2:1 equirectangular Radiance .hdr for HiddenWorld's stb_image-based EnvironmentMap; include a coverage/confidence mask and tone-mapped previews. Record assumptions and missing data.

No ArUco pose is supplied here. World orientation requires explicit calibration or manual alignment.
