# Project 3: Illuminate

Please fill this out for Illuminate only. The project handout can be found [here](https://cs1230.graphics/projects/ray/2).

## Output Comparison
Run the program with the specified `.ini` file to compare your output (it should automatically save to the correct path).
> If your program can't find certain files or you aren't seeing your output images appear, make sure to:<br/>
> 1. Set your working directory to the project directory
> 2. Set the command-line argument in Qt Creator to `template_inis/illuminate/<ini_file_name>.ini`
> 3. Clone the `scenefiles` submodule. If you forgot to do this when initially cloning this repository, run `git submodule update --init --recursive` in the project directory

> Note: once all images are filled in, the images will be the same size in the expected and student outputs.

| File/Method To Produce Output | Expected Output | Your Output |
| :---------------------------------------: | :--------------------------------------------------: | :-------------------------------------------------: | 
| ambient_total.ini | ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/phong/ambient_total.png) | ![Place ambient_total.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/ambient_total.png) |
| diffuse_total.ini | ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/phong/diffuse_total.png) | ![Place diffuse_total.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/diffuse_total.png) |
| specular_total.ini | ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/phong/specular_total.png) | ![Place specular_total.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/specular_total.png) |
| phong_total.ini | ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/phong/phong_total.png) | ![Place phong_total.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/phong_total.png) |
| directional_light_1.ini | ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/directional/directional_light_1.png) | ![Place directional_light_1.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/directional_light_1.png) |
| point_light_1.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/point_light/point_light_1.png) | ![Place point_light_1.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/point_light_1.png) |
| spot_light_1.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/spot_light/spot_light_1.png) | ![Place spot_light_1.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/spot_light_1.png) |
| spot_light_2.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/spot_light/spot_light_2.png) | ![Place spot_light_2.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/spot_light_2.png) |
| simple_shadow.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/shadow/simple_shadow.png) | ![Place simple_shadow.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/simple_shadow.png) |
| shadow_test.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/shadow/shadow_test.png) | ![Place shadow_test.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/shadow_test.png) |
| shadow_special_case.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/shadow/shadow_special_case.png) | ![Place shadow_special_case.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/shadow_special_case.png) |
| reflections_basic.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/reflection/reflections_basic.png) | ![Place reflections_basic.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/reflections_basic.png) |
| reflections_complex.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/reflection/reflections_complex.png) | ![Place reflections_complex.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/reflections_complex.png) |
| texture_cone.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/texture_tests/texture_cone.png) | ![Place texture_cone.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/texture_cone.png) |
| texture_cone2.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/texture_tests/texture_cone2.png) | ![Place texture_cone2.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/texture_cone2.png) |
| texture_cube.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/texture_tests/texture_cube.png) | ![Place texture_cube.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/texture_cube.png) |
| texture_cube2.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/texture_tests/texture_cube2.png) | ![Place texture_cube2.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/texture_cube2.png) |
| texture_cyl.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/texture_tests/texture_cyl.png) | ![Place texture_cyl.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/texture_cyl.png) |
| texture_cyl2.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/texture_tests/texture_cyl2.png) | ![Place texture_cyl2.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/texture_cyl2.png) |
| texture_sphere.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/texture_tests/texture_sphere.png) | ![Place texture_sphere.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/texture_sphere.png) |
| texture_sphere2.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/required_outputs/texture_tests/texture_sphere2.png) | ![Place texture_sphere2.png in student_outputs/illuminate/required folder](student_outputs/illuminate/required/texture_sphere2.png) |


## Design Choices
**Structure.** `RayTracer::traceRay(scene, ray, depth)` returns the color seen along a ray and is called once per pixel with `depth = 0`. It follows the recursive pseudocode from lecture 7: it finds the closest hit, adds the Phong color, then adds a reflected ray and a refracted ray (each recursive, capped by `maximum-recursive-depth`). The feature toggles (`shadows`, `reflect`, `refract`, `texture`) are read from the `.ini` into `RayTracer::Config`, and every feature respects its toggle.

**Lighting (`phong()` in `raytracer.cpp`).** Ambient is added once. Each light then adds diffuse `kd * cDiffuse * I * max(0, n.l)` and specular `ks * cSpecular * I * max(0, r.v)^shininess`, both multiplied by an attenuation factor. Point and spot lights use `min(1, 1 / (c1 + c2 d + c3 d^2))`; directional lights have no attenuation. Spot lights use the point-light path and add the cone: full intensity inside `angle - penumbra`, zero outside `angle`, and the smooth falloff `-2t^3 + 3t^2` in between. The normal is flipped to face the viewer so the inside of a shape is lit correctly. `glm::reflect`, `glm::mix` and `glm::distance` are not used; `reflectDir` and `refractDir` are written by hand.

**Shadows.** A shadow ray starts at the hit point pushed `1e-3` along the light direction (to avoid self-intersection) and a light is skipped if anything is hit closer than the light. A directional light is treated as infinitely far away. `RayTraceScene::occluded()` returns as soon as any shape blocks the ray, so a shadow ray does not need the closest hit.

**Reflection.** At a hit with a nonzero `cReflective`, the mirror ray `d - 2(d.n)n` is traced and added with weight `ks * cReflective`. It is not distance-attenuated (lecture 7, slide 17).

**Textures.** Each primitive implements `Primitive::uv(objectPoint, objectNormal)` in its own object space. `SurfaceHit` carries the object-space point and normal so UVs are computed only for the visible hit. Sphere, cylinder and cone use `u = -atan2(z, x) / 2pi` wrapped into [0, 1]; the sphere uses `v = asin(y / r) / pi + 0.5` with `u = 0.5` at the poles; cylinder and cone use `v = y + 0.5`; caps and cube faces are mapped as planes. The cube and cap orientations were chosen so the `topleft.png` test image appears upright on every face. Texture lookup is nearest-neighbor: `u` and `v` are scaled by `textureU` and `textureV`, `v` is flipped (image rows start at the top), and indices wrap with a modulus. The result is blended into the diffuse color: `(1 - blend) * kd * cDiffuse + blend * texel`. Each image file is loaded once at scene construction (only if `texture = true`) and shared by every shape that uses it.

## Collaboration/References
- Course lectures: Material & Illumination Models (Phong, attenuation), Raytracing II (shadow rays, recursive ray tracing), and Surface Parameterization & Texture Mapping (UV mapping, tiling).
- The Illuminate handout and the algorithm answers page (reflection, shadow ray offset, texture lookup).
- Lab 4 (Phong lighting model).
- Snell's law for the refraction extra credit.
- Claude was used as a tutor to talk through the lecture material when I'm confused and the design process and to review and debug my code.

## Known Bugs
No known crashes or incorrect required outputs. 

## Extra Credit
**Refraction (up to 10 pts).** Enabled with `refract = true` in the `.ini` (the existing `RayTracer::Config::enableRefraction`; no new flag). At a hit whose material has a nonzero `cTransparent`, `traceRay` computes a refracted ray with Snell's law and traces it recursively, sharing the `maximum-recursive-depth` limit with reflection. The direction comes from `refractDir`, which returns false on total internal reflection. The code checks `d . n` to tell whether the ray is entering the object (index ratio `1/ior`) or leaving it (`ior`, with the normal flipped). The refracted color is weighted by `kt * cTransparent` once, when the ray enters the object, and by 1 when it leaves, so the object's tint is not applied twice. As with reflection, the refracted term is not distance-attenuated.

Files: `src/raytracer/raytracer.cpp` (`refractDir` and the refraction block in `traceRay`).

Test cases (inis in `template_inis/illuminate/extra_credit/`, outputs in `student_outputs/illuminate/extra_credit/`):

| Scene | Description | Expected Output | My Output |
| :---: | :---: | :---: | :---: |
| refract1.ini | Four tinted spheres, `ior = 1.01`, wood floor | ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/extra_credit_outputs/refract1.png) | ![](student_outputs/illuminate/extra_credit/refract1.png) |
| refract2.ini | Spheres with `ior` 1.08 to 1.6, checkerboard floor | ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/illuminate/extra_credit_outputs/refract2.png) | ![](student_outputs/illuminate/extra_credit/refract2.png) |

Earlier extra credit: the BVH acceleration structure and the custom scene are described in `submission-intersect.md`.
