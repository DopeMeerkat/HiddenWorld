## Project 2: Intersect

Please fill this out for Intersect only. The project handout can be found [here](https://cs1230.graphics/projects/ray/1).

### Output Comparison

Run the program with the specified `.ini` file to compare your output (it should automatically save to the correct path).

> If your program can't find certain files or you aren't seeing your output images appear, make sure to:<br/>
>
> 1. Set your working directory to the project directory
> 2. Set the command-line argument in Qt Creator to `template_inis/intersect/<ini_file_name>.ini`
> 3. Clone the `scenefiles` submodule. If you forgot to do this when initially cloning this repository, run `git submodule update --init --recursive` in the project directory

> Note: once all images are filled in, the images will be the same size in the expected and student outputs.

| File/Method To Produce Output |                                                           Expected Output                                                            |                                                             Your Output                                                              |
| :---------------------------: | :----------------------------------------------------------------------------------------------------------------------------------: | :----------------------------------------------------------------------------------------------------------------------------------: |
|         unit_cone.ini         |      ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/intersect/required_outputs/unit_cone.png)       |        ![Place unit_cone.png in student_outputs/intersect/required folder](student_outputs/intersect/required/unit_cone.png)         |
|       unit_cone_cap.ini       |    ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/intersect/required_outputs/unit_cone_cap.png)     |    ![Place unit_cone_cap.png in student_outputs/intersect/required folder](student_outputs/intersect/required/unit_cone_cap.png)     |
|       unit_cone_top.ini       |    ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/intersect/required_outputs/unit_cone_top.png)     |    ![Place unit_cone_top.png in student_outputs/intersect/required folder](student_outputs/intersect/required/unit_cone_top.png)     |
|         unit_cube.ini         |      ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/intersect/required_outputs/unit_cube.png)       |        ![Place unit_cube.png in student_outputs/intersect/required folder](student_outputs/intersect/required/unit_cube.png)         |
|       unit_cylinder.ini       |    ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/intersect/required_outputs/unit_cylinder.png)     |    ![Place unit_cylinder.png in student_outputs/intersect/required folder](student_outputs/intersect/required/unit_cylinder.png)     |
|   unit_cylinder_bottom.ini    | ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/intersect/required_outputs/unit_cylinder_bottom.png) | ![Place unit_cylinder.png in student_outputs/intersect/required folder](student_outputs/intersect/required/unit_cylinder_bottom.png) |
|        unit_sphere.ini        |     ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/intersect/required_outputs/unit_sphere.png)      |      ![Place unit_sphere.png in student_outputs/intersect/required folder](student_outputs/intersect/required/unit_sphere.png)       |
|        unit_sphere_inside.ini        |     ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/intersect/required_outputs/unit_sphere_inside.png)      |      ![Place unit_sphere_inside.png in student_outputs/intersect/required folder](student_outputs/intersect/required/unit_sphere_inside.png)       |
|       parse_matrix.ini        |     ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/intersect/required_outputs/parse_matrix.png)     |     ![Place parse_matrix.png in student_outputs/intersect/required folder](student_outputs/intersect/required/parse_matrix.png)      |
|           normal_total.ini           |     ![](https://raw.githubusercontent.com/BrownCSCI1230/scenefiles/main/intersect/required_outputs/normal_total.png)     |         ![Place normal_total.png in student_outputs/intersect/required folder](student_outputs/intersect/required/normal_total.png)         |



### Design Choices
- **Scene parsing:** SceneParser walks the scene graph depth-first, passing the CTM by value to each child so siblings don't share transforms.
- **Camera:** Camera builds the view matrix (rotation × translation) from the camera's position, look and up vectors, and stores its inverse. generateRay(u, v) takes fractions across the image so it can support super-sampling later.
- **Primitives:** an abstract Primitive class with Sphere, Cube, Cylinder and Cone subclasses. Each intersects a ray in object space only, so a shape never needs to know about transforms.
- **Scene:** RayTraceScene precomputes each shape's inverse CTM and normal matrix once. RayTraceScene::intersect converts the world ray to object space, finds the closest hit, and converts the normal back with the inverse transpose.
- **Shared helpers:** `solveQuadratic` (sphere, cylinder, cone) holds the quadratic formula in one place. `ClosestHit` (cylinder, cone) keeps the closest valid hit among a shape's surfaces, such as a side and its caps. The cube checks its six planes directly.
- **Rendering:** `RayTracer::renderRows` renders a band of rows, and `render` runs it either once or on one thread per band (see Extra Credit).
- **Normals:** each primitive returns its object-space normal; the scene converts it with the inverse transpose, because multiplying a normal by the CTM breaks under non-uniform scaling.

### Collaboration/References

- Lecture slides 04 (Viewing) and 05 (Raytracing 1), Lab 3, algo and the project handouts.
- AI assistance (Claude) for explanations of concepts in more details, confirming the formulae used, and code review.
  It also suggested the certain software designs. (The precomputed transform in `RayTraceScene`, `solveQuadratic` and `ClosestHit` helpers.)
  
### Known Bugs
- None known. A few edge-pixel differences vs. the reference images from rounding 

### Extra Credit

**Acceleration structure: BVH (up to 10 pts):**
A top-down bounding volume hierarchy over the scene's shapes. Each shape gets a world-space
axis-aligned bounding box (the unit cube's 8 corners transformed by the shape's CTM, slightly
enlarged to cover the shapes' epsilon tolerances). `BVH::build` recursively splits the shapes at the
median of their centers along the longest axis (leaves hold at most 2 shapes). `RayTraceScene::traverse`
skips a node if the ray misses its box (ray/AABB test) or if the box starts beyond the
closest hit found so far. Enabled by `acceleration = true` in the `.ini`: `main.cpp` passes
`RayTracer::Config::enableAcceleration` to the `RayTraceScene` constructor, which builds the tree.
Files: `aabb.h`, `bvh.h/.cpp`, `raytracescene.h/.cpp`, `main.cpp`.

| Config | Scene | Time |
| :--- | :--- | :--- |
| `bvh_off.ini` | `recursive_sphere_6.json` | 22.0 s |
| `bvh_on.ini` | `recursive_sphere_6.json` | 1.4 s faster|

The two images are pixel-for-pixel identical. Scenes with only a handful of shapes show no speedup,
as expected.

| `bvh_off.png` | `bvh_on.png` |
| :---: | :---: |
| ![](student_outputs/intersect/extra_credit/bvh_off.png) | ![](student_outputs/intersect/extra_credit/bvh_on.png) |

**Custom scene (up to 3 pts):** a cat-eared snowman with a face (eyes, carrot nose, smile), stick arms, and two pine trees on a ground plane.

- Scene: `student_outputs/intersect/extra_credit/snowman.json`
- Config: `template_inis/intersect/extra_credit/snowman.ini`

![](student_outputs/intersect/extra_credit/snowman.png)

**Parallelization, Level 2: thread-based, simple (up to 3 pts):**
`RayTracer::render` splits the image into one contiguous band of rows per hardware thread
(`std::thread::hardware_concurrency()`, 8 on my machine) and renders the bands concurrently
with `std::thread`, then `join()`s them. Threads only read the scene and write to disjoint rows
of the image, so no locking is needed. Enabled by `parallel = true` in the `.ini`
(`RayTracer::Config::enableParallelism`).

| Config | Scene | Time |
| :--- | :--- | :--- |
| `parallel_off.ini` | `recursive_sphere_5.json` | 4.344 s |
| `parallel_on.ini` | `recursive_sphere_5.json` | 0.851 s (5.1x faster) |

The output images are byte-for-byte identical.
Limitation: static equal-sized bands cause load imbalance (~6.4 of 8 cores busy on average).

| `parallel_off.png` | `parallel_on.png` |
| :---: | :---: |
| ![](student_outputs/intersect/extra_credit/parallel_off.png) | ![](student_outputs/intersect/extra_credit/parallel_on.png) |
