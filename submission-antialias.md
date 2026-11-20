# Project 4: Antialias

Please fill this out for Antialias only. The project handout can be found [here](https://cs1230.graphics/projects/ray/3).

## Output Comparison
Run the program with the specified `.ini` file to compare your output (it should automatically save to the correct path).
> If your program can't find certain files or you aren't seeing your output images appear, make sure to:<br/>
> 1. Set your working directory to the project directory
> 2. Set the command-line argument in Qt Creator to `template_inis/antialias/<ini_file_name>.ini`
> 3. Clone the `scenefiles` submodule. If you forgot to do this when initially cloning this repository, run `git submodule update --init --recursive` in the project directory

> Note: Once all images are filled in, the images should be the same size in the expected and student outputs. However, if the images are not the same size, the aliasing may appear different in the markdown preview, even if your outputs are correct. 

| File/Method To Produce Output | Expected Output | Your Output |
| :---------------------------------------: | :--------------------------------------------------: | :-------------------------------------------------: | 
| shadow_test_4spp_grid.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/shadow_test_4spp_grid.png) | ![Place shadow_test_4spp_grid.png in student_outputs/antialias/required folder](student_outputs/antialias/required/shadow_test_4spp_grid.png) |
| shadow_test_4spp_rand.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/shadow_test_4spp_rand.png) | ![Place shadow_test_4spp_rand.png in student_outputs/antialias/required folder](student_outputs/antialias/required/shadow_test_4spp_rand.png) |
| shadow_test_4spp_strat.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/shadow_test_4spp_strat.png) | ![Place shadow_test_4spp_strat.png in student_outputs/antialias/required folder](student_outputs/antialias/required/shadow_test_4spp_strat.png) |
| mirror_primitives_64spp_strat.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/mirror_primitives_64spp_strat.png) | ![Place mirror_primitives_64spp_strat.png in student_outputs/antialias/required folder](student_outputs/antialias/required/mirror_primitives_64spp_strat.png) |
| mirror_primitives_colordebug.ini | ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/mirror_primitives_colordebug.png) | ![Place mirror_primitives_colordebug.png in student_outputs/antialias/required folder](student_outputs/antialias/required/mirror_primitives_colordebug.png) |
| cube_bilinear.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/cube_bilinear.png) | ![Place cube_bilinear.png in student_outputs/antialias/required folder](student_outputs/antialias/required/cube_bilinear.png) |
| unit_checkerboard_bilinear.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/unit_checkerboard_bilinear.png) | ![Place unit_checkerboard_bilinear.png in student_outputs/antialias/required folder](student_outputs/antialias/required/unit_checkerboard_bilinear.png) |
| sphere_checkerboard_bilinear.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/sphere_checkerboard_bilinear.png) | ![Place sphere_checkerboard_bilinear.png in student_outputs/antialias/required folder](student_outputs/antialias/required/sphere_checkerboard_bilinear.png) |
| unit_checkerboard_mipmap_bilinear.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/unit_checkerboard_mipmap_bilinear.png) | ![Place unit_checkerboard_mipmap_bilinear.png in student_outputs/antialias/required folder](student_outputs/antialias/required/unit_checkerboard_mipmap_bilinear.png) |
| sphere_checkerboard_mipmap_bilinear.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/sphere_checkerboard_mipmap_bilinear.png) | ![Place sphere_checkerboard_mipmap_bilinear.png in student_outputs/antialias/required folder](student_outputs/antialias/required/sphere_checkerboard_mipmap_bilinear.png) |
| cone_checkerboard_mipmap_bilinear.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/cone_checkerboard_mipmap_bilinear.png) | ![Place cone_checkerboard_mipmap_bilinear.png in student_outputs/antialias/required folder](student_outputs/antialias/required/cone_checkerboard_mipmap_bilinear.png) |
| cylinder_checkerboard_mipmap_bilinear.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/cylinder_checkerboard_mipmap_bilinear.png) | ![Place cylinder_checkerboard_mipmap_bilinear.png in student_outputs/antialias/required folder](student_outputs/antialias/required/cylinder_checkerboard_mipmap_bilinear.png) |
| moire_checkerboard_mipmap_bilinear.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/moire_checkerboard_mipmap_bilinear.png) | ![Place moire_checkerboard_mipmap_bilinear.png in student_outputs/antialias/required folder](student_outputs/antialias/required/moire_checkerboard_mipmap_bilinear.png) |
| moire_checkerboard_colordebug_bilinear.ini | ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/moire_checkerboard_colordebug_bilinear.png) | ![Place moire_checkerboard_colordebug_bilinear.png in student_outputs/antialias/required folder](student_outputs/antialias/required/moire_checkerboard_colordebug_bilinear.png) |
| unit_checkerboard_trilinear.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/unit_checkerboard_trilinear.png) | ![Place unit_checkerboard_trilinear.png in student_outputs/antialias/required folder](student_outputs/antialias/required/unit_checkerboard_trilinear.png) |
| sphere_checkerboard_trilinear.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/sphere_checkerboard_trilinear.png) | ![Place sphere_checkerboard_trilinear.png in student_outputs/antialias/required folder](student_outputs/antialias/required/sphere_checkerboard_trilinear.png) |
| cone_checkerboard_trilinear.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/cone_checkerboard_trilinear.png) | ![Place cone_checkerboard_trilinear.png in student_outputs/antialias/required folder](student_outputs/antialias/required/cone_checkerboard_trilinear.png) |
| cylinder_checkerboard_trilinear.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/cylinder_checkerboard_trilinear.png) | ![Place cylinder_checkerboard_trilinear.png in student_outputs/antialias/required folder](student_outputs/antialias/required/cylinder_checkerboard_trilinear.png) |
| moire_checkerboard_trilinear.ini |  ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/moire_checkerboard_trilinear.png) | ![Place moire_checkerboard_trilinear.png in student_outputs/antialias/required folder](student_outputs/antialias/required/moire_checkerboard_trilinear.png) |
| moire_checkerboard_colordebug_trilinear.ini | ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/antialias/required_outputs/moire_checkerboard_colordebug_trilinear.png) | ![Place moire_checkerboard_colordebug_trilinear.png in student_outputs/antialias/required folder](student_outputs/antialias/required/moire_checkerboard_colordebug_trilinear.png) |


## Design Choices

- **Supersampling:** the samples per axis is the smallest `side` with `side*side >= spp`, so spp = 10 renders 16 samples. Grid puts a sample at each cell centre, random picks anywhere in the pixel, and stratified picks randomly inside each cell. Each sample is clamped to [0, 1] before averaging. With supersampling off, one grid sample at the pixel centre is used. Each thread has its own RNG seeded by its first row, so renders are repeatable for a given thread count.
- **Texture addressing:** bilinear uses texel-centre sampling (`x = u*W - 0.5`, `y = (1-v)*H - 0.5`) with wrap-around at the edges, following the lecture, as it says that each pixel owns a unit interval around it. The same convention is used for every mip level, so bilinear and mipmapped output agree. Nearest is unchanged. I wrote my own `lerpColor` instead of `glm::mix`.
- **Image resizing:** a separable triangle filter (horizontal pass, then vertical) from lecture 11, with weights normalised over in-bounds taps and float intermediates. Each mip level is built from the original image, not the previous level, and level L has size max(1, W >> L).
- **Footprint and mip level:** each primitive provides the gradient of (u, v) with respect to position. The camera ray's direction change per sample step is transferred onto the surface (`dp/dx = q - (n.q)/(n.d) d`). Then `s = u*repeatU*W`, `t = v*repeatV*H`, and level = log2 of the larger of the two derivative lengths, clamped to [0, maxLevel]. Bilinear + mipmap uses `ceil(level)`; trilinear blends `floor(level)` and `floor(level)+1` by the fractional part.
- **Recursive rays:** by default, reflected and refracted rays reuse the eye ray's footprint, as the handout allows. With `Feature/ray-differentials` on, they get their own footprint (see Extra Credit).
- **Debug colours:** `mip-debug-colors` replaces the texel with a palette colour per level (`src/utils/mippalette.h`); in trilinear mode the two level colours are blended.
  
## Collaboration/References

- **Lecture 10, "Sampling, Reconstruction, & Antialiasing I"**: regular grid, random and stratified supersampling.
- **Lecture 11, "Sampling, Reconstruction, & Antialiasing II"**: bilinear filtering, image downsampling, and the separable triangle filter used for resizing.
- **Lecture 12, "Sampling, Reconstruction, & Antialiasing III"**: mipmaps, computing pixel-to-texel coverage with ray differentials, choosing the mip level, and trilinear filtering.
- **Lecture 9, "Texture Mapping"**: (u, v) mapping on each primitive.
- Algo Handout
- Igehy, "Tracing Ray Differentials" (SIGGRAPH 1999): the ray differential equations for reflection and refraction (extra credit).
- Halton, "On the efficiency of certain quasi-random sequences of points in evaluating multi-dimensional integrals" (Numerische Mathematik, 1960): the radical inverse for Halton sampling (extra credit).
- I used Claude as a learning and debugging aid, mainly to help me understand the mathematical concepts from lectures and translate them into implementation steps. One concept I found challenging was understanding how ray differentials estimate a pixel's footprint in texture space and how that determines the appropriate mipmap level. Claude helped me break down the equations and connect them to the lecture explanations.
I also used Claude to brainstorm test cases and to analyze pixel-level differences between my renders and
the reference outputs (for example, locating where sampling or filtering results were wrong). This helped me understand the underlying algorithms and debug my implementation more systematically. I wrote and tested the code myself.

## Known Bugs

- `mirror_primitives_colordebug`: the TA reference for this scene was made with the ray differentials extra credit, so the reflections in my required output have different mip colours. I kept the required render at the baseline (recursive rays reuse the eye ray's footprint), as the handout allows. In Extra Credit I rendered the same scene with `ray-differentials = true`, which corrects the reflections (`student_outputs/antialias/extra_credit/mirror_primitives_colordebug_raydiff.png`).
  
## Extra Credit

### 1. Full ray differentials for reflection and refraction (10 pts)
- **Flag:** `Feature/ray-differentials = true` in the ini (`RayTracer::Config::enableRayDifferentials`, read in `src/main.cpp:77`). Default is false.
- **What it does:** each recursive ray carries its own footprint (`Footprint` in `src/raytracer/raytracer.h`) instead of the eye ray's. At each bounce the transfer step (`raytracer.cpp:371`) computes how the hit point moves. The reflected or refracted ray then starts at the hit point, and its direction change follows Igehy 1999: reflection (eq. 13-15, `reflectedDirectionChange`, `raytracer.cpp:275`) and refraction (eq. 16-19, `refractedDirectionChange`, `raytracer.cpp:284`).
- **Normal derivative:** `Primitive::normalChange` (`src/raytracer/primitive.h:58`) is overridden for the sphere, cylinder and cone, and `normalChangeWorld` (`raytracer.cpp:257`) converts it to world space. The cube and flat caps have zero change. I checked the formulas against finite differences.

| Scene | Flag off | Flag on |
| :--- | :---: | :---: |
| mirror_primitives_colordebug (TA reference: <link>) | ![](student_outputs/antialias/required/mirror_primitives_colordebug.png) | ![](student_outputs/antialias/extra_credit/mirror_primitives_colordebug_raydiff.png) |
| reflected_sphere_trilinear | ![](student_outputs/antialias/required/reflected_sphere_trilinear.png) | ![](student_outputs/antialias/extra_credit/reflected_sphere_trilinear_raydiff.png) |
| reflected_cylinder_trilinear | ![](student_outputs/antialias/required/reflected_cylinder_trilinear.png) | ![](student_outputs/antialias/extra_credit/reflected_cylinder_trilinear_raydiff.png) |
| reflected_cone_trilinear | ![](student_outputs/antialias/required/reflected_cone_trilinear.png) | ![](student_outputs/antialias/extra_credit/reflected_cone_trilinear_raydiff.png) |
| refract1 with mipmapping | ![](student_outputs/antialias/extra_credit/refract1_mip_off.png) | ![](student_outputs/antialias/extra_credit/refract1_mip_on.png) |

Notes: non-reflective regions are identical with the flag on or off. The reflected objects get different, more accurate mip levels. The refract1 pair is a stability test (no crash, no NaNs).

### 2. Halton sampling (up to 5 pts)
- **Flag:** `Settings/super-sampler-pattern = "halton"` (new `SuperSamplerPattern::Halton`, `src/utils/ini_utils.h`, parsed in `ini_utils.cpp:21`).
- **What it does:** sample k of a pixel is at (radicalInverse(k, 2), radicalInverse(k, 3)) (`radicalInverse` at `raytracer.cpp:297`, case at `raytracer.cpp:318`). It is a low-discrepancy sequence: points fill the pixel evenly with no clumps, and there is no randomness, so the output is identical every run.

Comparison at 4 spp on the moiré scene:

| Grid | Random | Stratified | Halton |
| :---: | :---: | :---: | :---: |
| ![](student_outputs/antialias/extra_credit/moire_4spp_grid.png) | ![](student_outputs/antialias/extra_credit/moire_4spp_random.png) | ![](student_outputs/antialias/extra_credit/moire_4spp_stratified.png) | ![](student_outputs/antialias/extra_credit/moire_4spp_halton.png) |

Parameter values (spp) and edge cases:

| 4 spp | 16 spp | 64 spp | 10 spp (rounds up to 16) | 1 spp |
| :---: | :---: | :---: | :---: | :---: |
| ![](student_outputs/antialias/extra_credit/moire_4spp_halton.png) | ![](student_outputs/antialias/extra_credit/moire_16spp_halton.png) | ![](student_outputs/antialias/extra_credit/moire_64spp_halton.png) | ![](student_outputs/antialias/extra_credit/moire_10spp_halton.png) | ![](student_outputs/antialias/extra_credit/moire_1spp_halton.png) |

The 10 spp and 16 spp images are byte-identical because 10 rounds up to a 4x4 grid and Halton is deterministic.
At 1 spp the single Halton sample is at (0.5, 0.333) rather than the pixel centre, so the image is shifted by about a sixth of a pixel. This is expected for a Halton sequence.
