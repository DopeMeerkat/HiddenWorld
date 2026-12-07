# Forest generator 

A procedurally generated fantasy forest for the final project ("peeking into a
hidden world"). A Python generator writes a **scene file** (the Project 2 JSON
format) and the Project 2 **C++ ray tracer** renders it.

My parts: **Wave Function Collapse** (forest layout), **L-Systems** (trees) and
**Scrolling Textures** (animated pond water). Everything runs from the project
root folder (`proj6-suesuee`). The generator uses only the Python standard
library; only the test that reads render images needs Pillow.

## The pipeline

```
example_map.txt --> wfc.py --> tile grid --> forest.py --> scene .json --> ray tracer --> PNG
 (hand-made          (WFC)    (T . = ~ ...)     ^            (scenefiles/       (projects_ray)
  example)                                      |             forest/)
                                           lsystem.py
                                           (trees)
```

## Files

| File | What it does |
|---|---|
| `example_map.txt` | A small hand-made map (16 x 14) that the WFC solver learns its rules from |
| `wfc.py` | Wave Function Collapse: learns 2x2 patterns from the example, then generates a new grid |
| `lsystem.py` | L-System: rewrites a string, walks it with a 3D turtle, returns branches and leaves |
| `forest.py` | Builds the whole scene: turns the WFC grid into objects, places trees, pond, path, props, camera, lights |
| `make_water_texture.py` | Draws the tileable water image (`scenefiles/forest/textures/water.png`) |
| `make_scroll_test.py` | Builds the small stripe scene used to test scrolling in the C++ tracer |
| `test_wfc.py` | 14 unit tests for WFC |
| `test_lsystem.py` | 22 tests for the L-System |
| `test_forest.py` | 19 tests for the forest scene |
| `test_scroll.py` | 7 tests for scrolling textures (3 of them run the real tracer) |
| `../run-scroll.sh` | Renders the 12-frame water animation |

Also in the project: `scenefiles/forest/` (generated scenes, `textures/`),
`template_inis/forest/` (render settings), `student_outputs/forest/` and
`student_outputs/scroll/` (rendered images).

## Quick start

```bash
python3 generator/forest.py # writes scenefiles/forest/forest.json
build/build-projects_ray-Qt_6_9_2_for_macOS-Release/projects_ray template_inis/forest/forest.ini
# image: student_outputs/forest/forest.png
```

`forest.py` also rewrites `test.json`, `tree.json`, `tree_bark.json` and
`forest_ponds.json` every time it runs. Rebuild the tracer after changing C++
(`cmake --build` in the build folder, or build in Qt Creator).

### Options (`python3 generator/forest.py ...`)

| Option | Default | Meaning |
|---|---|---|
| `--seed N` | 4 | Seed for the WFC layout and for tree placement. Same seed = same forest |
| `--size N` | 20 | The forest is N x N cells. Below about 12 fails (the forced pond and path need room) |
| `--camera low\|high` | low | `low`: near the ground looking along the path. `high`: above, looking down |
| `--mood bright\|night` | bright | Sunny green, or darker with glowing mushrooms and fireflies |
| `--detail high\|low` | high | `low`: one fewer branching level and thicker trunks (about a third of the primitives) |
| `--density D` | 1.0 | Fraction of trees kept, 0 to 1 (see below) |
| `--out FILE` | `scenefiles/forest/forest.json` | Where to write the scene |
| `--ponds FILE` | `scenefiles/forest/forest_ponds.json` | Where to write the pond centre and radii (the same for every variant of one seed) |
| `--example FILE` | `example_map.txt` | Another example map for WFC |
| `--print` | off | Prints the tile grid |

### Ready-made variants (generated files)

| Scene | How it was made | Trees / primitives | Use |
|---|---|---|---|
| `forest.json` | default | 452 / about 58k | Stills, the full look |
| `forest_light.json` | `--detail low` | 452 / about 21k | Lighter, thick trunks |
| `forest_open.json` | `--detail low --density 0.5` | 356 / about 16k | **Recommended for the combined scene**: gaps for light, visible bark |
| `*_high.json` | `--camera high` | | Top-down view of the same layout |

## How each part works

### Wave Function Collapse (`wfc.py`)
Makes a tile grid that is locally similar to the example map. Tiles: `T` tree,
`.` grass, `=` path, `~` water, `,` shore, `R` rocks, `M` mushrooms.

1. **Learn.** Cut the example (and its rotated and mirrored copies, 8 in all) into
   every 2x2 window. How often a window appears is its weight. Two windows may be
   neighbors only if they agree on the cells they share.
2. **Start undecided.** Every output cell may be any pattern. A cell's options are
   one integer bitmask.
3. **Collapse.** Pick the undecided cell with the lowest entropy and choose one of
   its patterns, weighted by frequency.
4. **Propagate.** Remove neighbor options that lost their support, and keep going.
5. **Contradiction.** If a cell runs out of options, discard the attempt and restart
   (up to 100 attempts).

Extras: `fixed` cells (force a tile), `min_counts` (at least N of a tile),
`scaled()` (change tile weights without changing the rules), and a fallback to
single-tile rules for grids smaller than 2x2. Propagation results are cached per
bitmask, which made generation about 20x faster.

### L-System trees (`lsystem.py`)
Axiom `FA`, rule `A -> F[&FA]////[&FA]////[&FA]`, expanded 4 times (3 with
`--detail low`). A 3D turtle (heading, left, up vectors, rotated with Rodrigues'
formula) reads the string: `F` draws a branch, `[ ]` save/restore (side branches),
`& ^` pitch, `/ \` roll, `A` becomes a leaf. Side branches shrink, angles get
seeded random jitter. Each branch becomes a cylinder
(scale, then rotate, then translate); leaves are spheres.
There are 4 tree templates (2 round trees, 2 pines made from stacked cones) that
the map refers to by name, so the scene file stays small.

### The forest (`forest.py`)
- Each grid cell is 2.0 units wide. WFC gives the layout, with a few forced cells:
  a pond in the middle, a 2-wide path from the front to the pond (with grass on both
  sides) and mushrooms along the path.
- `clean_ground()` turns stray 1-5 cell puddles and stray shore tiles into grass.
- Trees are never placed on the pond's mud rim.
- Ground is grass tiles and path tiles. The pond is drawn on top: a round muddy
  **rim** disc, a round **water** disc, and a **trail** strip that joins the path to
  the rim. (The WFC shore tiles only decide where the pond goes.)
- Rocks and mushrooms far from the path become trees, and open grass away from the
  path gets some trees. Rocks, mushrooms, flowers, bushes, logs and grass tufts stay
  near the path.
- A 3-cell ring of trees around the back and sides hides the edge of the ground.
- Random numbers come from separate streams (`seed+1000` main, `+4000` ring, `+5000` undergrowth, `+6000` replaced props, `+7000` thinning), so
  adding a feature does not move the trees you already approved.
- `--density D` drops trees at random: round trees are kept with probability D, pines
  with D + 0.3, and the corridor around the path and pond is thinned a further 40%.
  The back rows and the outer ring stay dense as a backdrop. `--density 1` is
  identical to the full forest.

### Scrolling textures
A **scrolling texture** slides an image across a surface as time passes (here the
pond's ripples).

- **Scene file:** a material may have `scrollU` and `scrollV`, in surface-widths
  per unit of time (1.0 = once across the whole surface). Default 0 (still).
- **Render settings:** `[Settings] time = N` in the ini says which moment to render
  (default 0). One frame is one value of `time`.
- **Tracer (`raytracer.cpp`, in `phong`):** `uv += (scrollU, scrollV) * time` right
  after the uv lookup. The texture wraps (modulo), so it loops forever. Mip-mapping
  and filtering are unaffected. C++ files changed: `scenedata.h`,
  `scenefilereader.cpp`, `raytracer.h`, `raytracer.cpp`, `main.cpp`.
- **Water:** `make_water_texture.py` sums sine waves with whole-number frequencies so
  the image tiles seamlessly. The pond repeats it 3 x 3 times and scrolls at
  1/(3 x 12) per unit of time, so 12 frames move it exactly one tile and the
  animation loops (frame 12 = frame 0).
- **Animation:** `./run-scroll.sh` renders 12 frames to `student_outputs/scroll/`
  (`water_00.png` ... `water_11.png`; `water.gif` is the loop).
- **Tracer test:** `make_scroll_test.py` builds a cube with a 4-stripe texture
  scrolling at 0.25. At `time = 1` the stripes are shifted by exactly one place
  (red, green, blue, yellow becomes green, blue, yellow, red). See
  `student_outputs/scroll/test_t0.png` and `test_t1.png`.

## what is in the scene file

- **Names:** the pond water is a group named `pond_0`, the mud rim `rim_0`. Trees
  are references to the template groups `tree_0` ... `tree_3`.
- **`forest_ponds.json`** (the same for every variant of one seed): for each pond, its `center` `[x, z]`,
  `radius_x`, `radius_z`, `water_y`, and `rim_radius_x` / `rim_radius_z`. Terrain
  should be flat out to the rim, at about y = 0, with the water at `water_y`.
- **Heights:** ground is flat at y = 0; trees, rocks and mushrooms sit at y = 0. If a
  height function is used for terrain, every object's y changes by it.
- **Bark:** `scenefiles/forest/textures/bark.jpg` is the Bark012 colour map from
  ambientCG (CC0). The matching NormalGL map is in the original download.
- **Camera:** `low` is at (0, 4.2, extent/2 + 3) looking at (0, 0.2, -4); `high`
  looks down from above. The path and pond are centred on x = 0.
- **Primitives used:** cylinders (branches, trunks, stems, water, rim), spheres
  (leaves, rocks, caps, bushes, fireflies), cones (pines, grass tufts), cubes (ground).

## Tests

```bash
python3 generator/test_wfc.py       # 14 tests
python3 generator/test_lsystem.py   # 22 tests
python3 generator/test_forest.py    # 19 tests
python3 generator/test_scroll.py    # 7 tests (3 need the built tracer and Pillow)
```

- **WFC:** no dead ends, symmetric rules, valid output over many seeds, same seed =
  same map, tiny and large grids, fixed cells, minimum counts, scaled weights,
  unsolvable rules return `None`, unknown fixed tile raises `ValueError`.
- **L-System:** rewriting rules, the turtle (branch count, length, direction, shrinking,
  save/restore with brackets), rotation direction, same seed = same tree, and that every
  branch's translate/rotate/scale puts the unit cylinder exactly between its two end
  points (including straight up and straight down).
- **Forest:** detail levels, density, pond names and exported data, pond centred on
  the path, 2-wide path, one pond, too-small size fails cleanly, determinism.
- **Scrolling:** seamless texture, colours in range, pond material, 12 frames = one
  tile, and the real tracer shifts the stripe cube by exactly one stripe.

## Performance

About 3.5 s per 1024 x 768 frame without fog (full forest), 2.9 s (`--detail low`),
2.2 s (`forest_open`). Fog and god rays trace many more rays, so use
`forest_open.json` or `forest_light.json` for the combined scene.

## Known limitations

- `--size` below about 12 fails (the forced pond and path need room).
- Ground is flat; there is no terrain yet.
- The sky is black (no environment map in my scene; that is Kevin's part).
- The water only slides (no wave shape change); close-up views show the image repeat.
- `--detail low` canopies are sparser (fewer leaf spheres).
- WFC and L-Systems run in Python and write scene files, rather than inside the C++
  renderer.
