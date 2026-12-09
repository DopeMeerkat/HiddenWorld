# AR Feature Comparisons

All images use the same photograph, marker pose, textured forest scene, HDR environment,
and enlarged scene scale of `0.05`. They use one sample per pixel so the variants can be
rendered in a practical amount of time.

| Image | Feature change |
| --- | --- |
| `all_features.png` | Textures, normal mapping, AO, HDR lighting, fog, and ray differentials enabled |
| `no_normal_mapping.png` | Normal mapping disabled |
| `no_fog.png` | Volumetric fog disabled |
| `no_textures.png` | Textures and normal mapping disabled |
| `no_ambient_occlusion.png` | Ambient occlusion disabled |
| `no_environment_lighting.png` | HDR environment lighting disabled |
| `no_ray_differentials.png` | Ray differentials disabled |
| `godrays_shadows.png` | Fog plus shadows enabled to show volumetric light shafts |

The images were generated with:

```bash
python3 scripts/ar/render_ar.py \
  --photo tests/assets/ar/ar_library.jpg \
  --scene scenefiles/forest/forest_texture.json \
  --renderer build/build-projects_ray-Desktop_Qt_6_9_2-Release/projects_ray \
  --output tests/comparisons/all_features.png \
  --scene-scale 0.05 \
  --environment-hdr assets/hdr/poly_haven_studio_1k.hdr \
  --samples-per-pixel 1
```

The renderer writes per-image camera, mask, generated scene, and INI diagnostics into
matching `*_debug` directories.
