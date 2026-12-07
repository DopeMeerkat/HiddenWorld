"""Forest scene generator: writes scene JSON files for the C++ ray tracer.

    example_map.txt -> wfc.py (layout grid) -> forest.py (tiles become objects,
    trees from lsystem.py) -> scene .json -> ray tracer -> PNG

Run from the project root folder. This only WRITES the scene files in
scenefiles/forest/; the ray tracer draws them afterwards.

    python3 generator/forest.py                 # default forest (seed 4, low camera, bright)
    python3 generator/forest.py --camera high   # camera above, looking down
    python3 generator/forest.py --mood night    # darker, glowing version
    python3 generator/forest.py --density 0.5   # about half the trees, lighter around the path
    python3 generator/forest.py --detail low --out scenefiles/forest/forest_light.json
                                                # fewer branches, thicker trunks (faster)
    python3 generator/forest.py --seed 7 --size 24 --print

Render the scene it wrote:
    build/build-projects_ray-Qt_6_9_2_for_macOS-Release/projects_ray template_inis/forest/forest.ini
The image is saved to student_outputs/forest/forest.png.
"""
import argparse
import json
import os
import random
import sys

# lsystem.py and wfc.py live next to this file
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import lsystem
import wfc

CELL = 2.0 # world size of one grid cell
BARK_TEXTURE = "forest/textures/bark.jpg" # resolved from the scenefiles/ folder
# Height of the top of a path tile: a hair above the grass (grass is at 0).
MUD_TOP = 0.003
RIM_WIDTH = 1.4 # how far the round mud rim reaches past the water's edge
RIM_TOP = 0.006 # the rim is a hair above the grass tiles so it shows
WATER_Y = -0.23 # center of the water disc (0.5 tall): its top is at y = 0.02
WATER_TEXTURE = "forest/textures/water.png" # made by make_water_texture.py
WATER_TILES = 3 # the water image repeats 3 x 3 times across the pond
# Scroll speed per unit of time. One tile is 1 / WATER_TILES of the surface, and
# the animation script renders 12 frames, so this speed moves the ripples exactly
# one tile over the loop: frame 12 looks like frame 0 and the video can repeat.
WATER_SCROLL = 1.0 / (WATER_TILES * 12)

# Tile characters (same as example_map.txt)
TREE, ROCK, MUSHROOM = "T", "R", "M"
GRASS, PATH, WATER, SHORE = ".", "=", "~", ","

# Colors and lighting. "bright" is a sunny forest; "night" is moonlit, with
# glowing lights and fireflies. Chosen with --mood.
MOODS = {
    "bright": dict(
        grass=(0.30, 0.70, 0.16), grass_jitter=0.04,
        shore=(0.70, 0.62, 0.38), path=(0.80, 0.64, 0.40),
        water=(0.20, 0.58, 0.88), water_glow=(0.10, 0.30, 0.45),
        round_leaves=[(0.30, 0.72, 0.20), (0.45, 0.80, 0.25)],
        pine=[(0.06, 0.42, 0.20), (0.10, 0.50, 0.24)],
        caps=[[0.92, 0.45, 0.12], [0.85, 0.20, 0.20], [0.97, 0.70, 0.35]],
        ambient=0.55, light=(1.0, 0.97, 0.88), glow_lights=False, fireflies=0),
    "night": dict(
        grass=(0.12, 0.42, 0.24), grass_jitter=0.02,
        shore=(0.26, 0.30, 0.24), path=(0.36, 0.30, 0.22),
        water=(0.05, 0.32, 0.50), water_glow=(0.04, 0.30, 0.45),
        round_leaves=[(0.10, 0.55, 0.40), (0.45, 0.25, 0.70)],
        pine=[(0.08, 0.40, 0.45), (0.20, 0.35, 0.65)],
        caps=[[0.65, 0.25, 0.85], [0.2, 0.8, 0.85], [0.9, 0.4, 0.7]],
        ambient=0.6, light=(0.75, 0.82, 1.0), glow_lights=True, fireflies=40),
}
MOOD = MOODS["bright"] # replaced by build_forest()


# ---------- Scene file helpers ----------
def prim(kind, diffuse, texture=None, extra=None):
    """One primitive (cube / sphere / cylinder / cone) with a material. The
    keys are the ones the Project 2 scene reader understands."""
    p = {
        "type": kind,
        "ambient": [c * 0.4 for c in diffuse],
        "diffuse": diffuse,
        "specular": [0.1, 0.1, 0.1],
        "shininess": 10.0,
    }
    if texture:
        p["textureFile"] = texture
        p["blend"] = 1.0 # 1 = texture only; the default 0 would hide it
    if extra:
        p.update(extra) # e.g. a bright ambient for glowing things
    return p


def group(kind, diffuse, translate=None, rotate=None, scale=None, texture=None,
          extra=None):
    """A group wrapping one primitive. The tracer applies scale, then rotate,
    then translate."""
    g = {"primitives": [prim(kind, diffuse, texture, extra)]}
    if translate:
        g["translate"] = translate
    if rotate:
        g["rotate"] = rotate # [x, y, z, degrees]
    if scale:
        g["scale"] = scale
    return g


def point_light(x, y, z, color, falloff=(1.0, 0.35, 0.12)):
    return {"translate": [x, y, z],
            "lights": [{"type": "point", "color": list(color),
                        "attenuationCoeff": list(falloff)}]}


def make_scene(object_groups, cam_pos=(0.0, 2.0, 8.0), cam_focus=(0.0, 1.0, 0.0),
               templates=None, ambient=0.5, light_color=(1, 1, 1)):
    """The whole scene: global coefficients, camera, one directional light and
    the objects. `templates` are named groups the objects can reference."""
    scene = {
        "name": "root",
        "globalData": {
            "ambientCoeff": ambient,
            "diffuseCoeff": 0.8,
            "specularCoeff": 0.2,
            "transparentCoeff": 0,
        },
        "cameraData": {
            "position": list(cam_pos),
            "up": [0.0, 1.0, 0.0],
            "heightAngle": 45.0,
            "focus": list(cam_focus),
        },
        "groups": [
            {"lights": [{"type": "directional", "color": list(light_color),
                         "direction": [-1.0, -2.0, -1.5]}]},
            *object_groups,
        ],
    }
    if templates:
        scene["templateGroups"] = templates
    return scene


def write(scene, path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        json.dump(scene, f, indent=1)
    print("wrote", path)


# ---------- Trees ----------
def tree_inner(seed=0, texture=None, iterations=4, angle=30, shrink=0.78,
               leaf_color=(0.2, 0.65, 0.2), leaf_size=0.35, rule=None,
               radius=0.1, step=1.0):
    """An L-System tree at the origin: branches are cylinders, leaves spheres."""
    segments, leaves = lsystem.tree_data(seed=seed, iterations=iterations,
                                         angle=angle, shrink=shrink, radius=radius,
                                         step=step, leaf_size=leaf_size, rule=rule)
    inner = []
    for p0, p1, rad in segments:
        t, r, sc = lsystem.segment_to_group_args(p0, p1, rad)
        inner.append(group("cylinder", [0.45, 0.3, 0.15], t, r, sc, texture))
    for pos, size in leaves:
        inner.append(group("sphere", list(leaf_color), pos, None, [size] * 3))
    return inner


def tree_groups(seed=0, at=(0.0, 0.0, 0.0), texture=None):
    """One tree inside a single parent group, so it moves with one translate."""
    return [{"translate": list(at), "groups": tree_inner(seed, texture)}]


def pine_inner(tiers, height, color, texture=None, trunk_width=0.28):
    """A pine: bark trunk plus stacked cones that narrow toward the top."""
    trunk_h = 1.2 * height
    inner = [group("cylinder", [0.45, 0.3, 0.15], [0, trunk_h / 2, 0], None,
                   [trunk_width, trunk_h, trunk_width], texture)]
    tier_h, step = 1.5 * height, 0.95 * height
    for i in range(tiers):
        width = 2.3 * (1 - 0.75 * i / tiers)
        y0 = trunk_h * 0.6 + i * step
        shade = 1.0 + 0.08 * i  # a bit lighter toward the top
        col = [min(1.0, c * shade) for c in color]
        inner.append(group("cone", col, [0, y0 + tier_h / 2, 0], None,
                           [width, tier_h, width]))
    return inner


# Two kinds of trees, two variants each:
#   round - L-System tree with sphere leaves; the variants differ in angle,
#           shrink and seed
#   pine  - trunk with stacked cones
ROUND_RULE = "F[&FA]////[&FA]////[&FA]"
TREE_VARIANTS = [
    dict(kind="round", seed=101, iterations=4, angle=26, shrink=0.78, leaf=0, size=0.65),
    dict(kind="round", seed=202, iterations=4, angle=38, shrink=0.74, leaf=1, size=0.65),
    dict(kind="pine", tiers=4, height=1.0, color=0),
    dict(kind="pine", tiers=5, height=1.2, color=1),
]


# "low" drops one level of branching (about 5x fewer primitives per round tree,
# so shadows and fog are cheaper) and makes the trunk thicker so the bark
# texture and its normal map are easier to see. step is a bit longer so the
# shorter recursion still gives a tree of similar height.
DETAIL = {
    "high": dict(max_iterations=4, radius=0.1, step=1.0, pine_trunk=0.28),
    "low": dict(max_iterations=3, radius=0.17, step=1.3, pine_trunk=0.4),
}


def tree_templates(texture, detail="high"):
    """Each variant as a named template, so a tree on the map is just a short
    reference to one of these (keeps the scene file small)."""
    d = DETAIL[detail]
    out = []
    for k, v in enumerate(TREE_VARIANTS):
        if v["kind"] == "round":
            inner = tree_inner(v["seed"], texture,
                               min(v["iterations"], d["max_iterations"]),
                               v["angle"], v["shrink"],
                               MOOD["round_leaves"][v["leaf"]], v["size"],
                               ROUND_RULE, d["radius"], d["step"])
        else:
            inner = pine_inner(v["tiers"], v["height"], MOOD["pine"][v["color"]],
                               texture, d["pine_trunk"])
        out.append({"name": "tree_%d" % k, "groups": inner})
    return out


def tree_placement(rng, x, z):
    """A tree in a cell: random variant, size and spin, slightly off center."""
    k = rng.randrange(len(TREE_VARIANTS))
    s = rng.uniform(0.5, 0.72)
    return {"translate": [x + rng.uniform(-0.3, 0.3), 0, z + rng.uniform(-0.3, 0.3)],
            "rotate": [0, 1, 0, rng.uniform(0, 360)],
            "scale": [s, s, s],
            "groups": [{"name": "tree_%d" % k}]}


# ---------- Ground and props ----------
def jitter(color, rng, amount=0.03):
    """Small random color change so the ground is not perfectly flat."""
    return [max(0.0, min(1.0, c + rng.uniform(-amount, amount))) for c in color]


def ground_cell(tile, x, z, rng):
    """The flat slab under one cell, with its top at y = 0 unless noted."""
    m = MOOD
    if tile == PATH:
        color, top = jitter(list(m["path"]), rng), MUD_TOP
    else:
        # Grass, also under the pond and its shore: the round muddy rim and the
        # water are drawn on top of these tiles by water_discs(), so the rim is
        # a smooth ring instead of square blocks.
        color, top = jitter(list(m["grass"]), rng, m["grass_jitter"]), 0.0
    return group("cube", color, [x, top - 0.25, z], None,
                 [CELL + 0.01, 0.5, CELL + 0.01])


def rock_groups(rng, cx, cz):
    """1-3 squashed gray spheres, partly buried."""
    out = []
    for _ in range(rng.randint(1, 3)):
        ox, oz = rng.uniform(-0.5, 0.5), rng.uniform(-0.5, 0.5)
        sx = rng.uniform(0.4, 0.8)
        sy = sx * rng.uniform(0.5, 0.8)
        sz = sx * rng.uniform(0.7, 1.1)
        g = rng.uniform(0.33, 0.5)
        out.append(group("sphere", [g, g, g * 1.05], [cx + ox, sy * 0.25, cz + oz],
                         [0, 1, 0, rng.uniform(0, 180)], [sx, sy, sz]))
    return out


def mushroom_groups(rng, cx, cz):
    """3-6 small mushrooms. The caps get ambient = diffuse so they glow a bit."""
    out = []
    for _ in range(rng.randint(3, 6)):
        ox, oz = rng.uniform(-0.8, 0.8), rng.uniform(-0.8, 0.8)
        h = rng.uniform(0.18, 0.32)
        r = rng.uniform(0.12, 0.2)
        cap = rng.choice(MOOD["caps"])
        out.append(group("cylinder", [0.85, 0.82, 0.7], [cx + ox, h / 2, cz + oz],
                         None, [0.07, h, 0.07]))
        out.append(group("sphere", cap, [cx + ox, h + 0.02, cz + oz], None,
                         [r * 2, r, r * 2], extra={"ambient": cap}))
    return out


def firefly_groups(rng, count, half):
    """Tiny glowing balls floating between the trees."""
    out = []
    for _ in range(count):
        c = rng.choice([[1.0, 0.95, 0.5], [0.5, 1.0, 0.9], [0.8, 0.6, 1.0]])
        out.append(group("sphere", c, [rng.uniform(-half, half), rng.uniform(0.5, 2.4),
                                       rng.uniform(-half, half)], None, [0.09] * 3,
                         extra={"ambient": c}))
    return out


def undergrowth_groups(rng, cx, cz):
    """Plants for a bare grass cell: tufts, bushes, flowers, sometimes a log."""
    g = MOOD["grass"]
    out = []
    for _ in range(rng.randint(3, 7)):  # grass tufts: thin tilted cones
        col = [min(1.0, c * rng.uniform(1.0, 1.35)) for c in g]
        out.append(group("cone", col, [cx + rng.uniform(-0.9, 0.9), 0.2,
                                       cz + rng.uniform(-0.9, 0.9)],
                         [rng.uniform(-1, 1), 0, rng.uniform(-1, 1), rng.uniform(0, 25)],
                         [0.12, 0.45, 0.12]))
    if rng.random() < 0.55:  # bushes: squashed spheres
        for _ in range(rng.randint(1, 2)):
            r = rng.uniform(0.5, 0.9)
            col = [c * rng.uniform(0.65, 0.9) for c in g]
            out.append(group("sphere", col, [cx + rng.uniform(-0.7, 0.7), r * 0.28,
                                             cz + rng.uniform(-0.7, 0.7)],
                             None, [r, r * 0.6, r * 0.9]))
    if rng.random() < 0.5:  # flowers on thin stems
        colors = [[0.97, 0.97, 0.9], [0.98, 0.85, 0.2], [0.95, 0.5, 0.7], [0.7, 0.5, 0.9]]
        for _ in range(rng.randint(3, 6)):
            fx, fz = cx + rng.uniform(-0.9, 0.9), cz + rng.uniform(-0.9, 0.9)
            col = rng.choice(colors)
            out.append(group("cylinder", [0.2, 0.55, 0.2], [fx, 0.1, fz], None,
                             [0.03, 0.2, 0.03]))
            out.append(group("sphere", col, [fx, 0.24, fz], None, [0.13] * 3,
                             extra={"ambient": col}))
    if rng.random() < 0.07:  # a fallen log
        out.append({"translate": [cx + rng.uniform(-0.4, 0.4), 0.14,
                                  cz + rng.uniform(-0.4, 0.4)],
                    "rotate": [0, 1, 0, rng.uniform(0, 180)],
                    "groups": [group("cylinder", [0.45, 0.3, 0.15], None,
                                     [0, 0, 1, 90], [0.28, 1.5, 0.28],
                                     texture=BARK_TEXTURE)]})
    return out


# ---------- Putting the forest together ----------
PONDS = [] # filled by water_discs(): name, center (x, z) and radii of each pond


def water_discs(grid, ox, oz):
    """A round (elliptical) water surface for every pond.

    Flood fill each group of water cells, take the ellipse that fits its
    bounding box, and shrink it until no non-water cell center is inside, so
    the water never covers shore, path or trees. The disc sits above the mud
    basin, which leaves a rim of mud around the water."""
    H, W = len(grid), len(grid[0])
    seen, out = set(), []
    PONDS.clear()
    for sy in range(H):
        for sx in range(W):
            if grid[sy][sx] != WATER or (sx, sy) in seen:
                continue
            comp, stack = [], [(sx, sy)]
            seen.add((sx, sy))
            while stack:
                x, y = stack.pop()
                comp.append((x, y))
                for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                    if 0 <= nx < W and 0 <= ny < H and grid[ny][nx] == WATER \
                            and (nx, ny) not in seen:
                        seen.add((nx, ny))
                        stack.append((nx, ny))
            xs, ys = [c[0] for c in comp], [c[1] for c in comp]
            cx = ox + (min(xs) + max(xs)) / 2 * CELL
            cz = oz + (min(ys) + max(ys)) / 2 * CELL
            a = (max(xs) - min(xs) + 1) * CELL / 2
            axis = (W - 1) / 2  # the path's center line (and the camera's)
            if min(xs) <= axis <= max(xs):
                # keep the pond on the path's center line even when WFC grew
                # one side more; the shrink loop below keeps it off the shore
                cx = ox + axis * CELL
                a = (max(max(xs) - axis, axis - min(xs)) + 0.5) * CELL
            b = (max(ys) - min(ys) + 1) * CELL / 2
            others = [(ox + x * CELL, oz + y * CELL) for y in range(H) for x in range(W)
                      if (x, y) not in comp]
            k = 1.0
            while k > 0.3 and any(((px - cx) / (k * a)) ** 2 + ((pz - cz) / (k * b)) ** 2 < 1
                                  for px, pz in others):
                k *= 0.97
            k *= 0.93  # leave a rim of mud
            # the muddy rim: a round disc a bit wider than the water
            rim = group("cylinder", list(MOOD["shore"]), [cx, RIM_TOP - 0.25, cz], None,
                        [2 * (k * a + RIM_WIDTH), 0.5, 2 * (k * b + RIM_WIDTH)])
            rim["name"] = "rim_%d" % len(PONDS)
            out.append(rim)
            disc = group("cylinder", list(MOOD["water"]), [cx, WATER_Y, cz], None,
                         [2 * k * a, 0.5, 2 * k * b], WATER_TEXTURE,
                         extra={"reflective": [0.3, 0.35, 0.4],
                                "specular": [0.6, 0.6, 0.7], "shininess": 60.0,
                                "ambient": list(MOOD["water_glow"]),
                                # scrolling texture: the ripples drift diagonally
                                "textureU": WATER_TILES, "textureV": WATER_TILES,
                                "scrollU": WATER_SCROLL, "scrollV": WATER_SCROLL})
            # the name lets other code (e.g. terrain) find the pond in the JSON
            disc["name"] = "pond_%d" % len(PONDS)
            out.append(disc)
            PONDS.append({"name": disc["name"], "center": [cx, cz],
                          "radius_x": k * a, "radius_z": k * b, "water_y": WATER_Y,
                          "rim_radius_x": k * a + RIM_WIDTH,
                          "rim_radius_z": k * b + RIM_WIDTH})
    return out


def trail_groups(grid, ox, oz):
    """A strip of path from the end of the path tiles up to the pond's mud rim,
    so the path reaches the water. (The shore tiles that used to fill this gap
    are drawn as grass now.)"""
    H, W = len(grid), len(grid[0])
    axis = (W - 1) / 2
    cols = [x for x in range(W) if any(grid[y][x] == PATH for y in range(H))]
    if not PONDS or not cols:
        return []
    top_row = min(y for y in range(H) for x in cols if grid[y][x] == PATH)
    pond = PONDS[0]
    z_end = oz + top_row * CELL - CELL / 2              # where the path tiles start
    z_start = pond["center"][1] + 0.8 * pond["rim_radius_z"]  # inside the rim
    if z_end <= z_start:
        return []
    width = (max(cols) - min(cols) + 1) * CELL
    x_mid = ox + (max(cols) + min(cols)) / 2 * CELL
    return [group("cube", list(MOOD["path"]), [x_mid, 0.004 - 0.25, (z_start + z_end) / 2],
                  None, [width, 0.5, z_end - z_start])]


def ring_groups(rng, W, H, ox, oz, width=3):
    """A band of forest around the back and sides of the map (not the front,
    where the camera is) so the edge of the ground never shows."""
    out = []
    for gy in range(-width, H):
        for gx in range(-width, W + width):
            if 0 <= gx < W and 0 <= gy < H:
                continue
            x, z = ox + gx * CELL, oz + gy * CELL
            out.append(ground_cell(GRASS, x, z, rng))
            out.append(tree_placement(rng, x, z))
    return out


def beside_path(gx, W, reach=3.5):
    """True for columns close to the path's center line (the path and the strip
    next to it). Rocks and mushrooms stay there; farther out the open grass is
    filled with trees instead."""
    return abs(gx - (W - 1) / 2) <= reach


def forest_groups(grid, seed, density=1.0):
    """Turn the WFC grid into scene objects.

    The main loop uses one random generator, so changing something that has
    its own generator (undergrowth, ring, replaced props, thinning) does not
    move anything else."""
    rng = random.Random(seed + 1000)
    frng = random.Random(seed + 6000)  # trees that replace rocks and mushrooms
    drng = random.Random(seed + 7000)  # which trees to drop when density < 1
    H, W = len(grid), len(grid[0])

    ox, oz = -W * CELL / 2 + CELL / 2, -H * CELL / 2 + CELL / 2
    pond_parts = water_discs(grid, ox, oz)  # also fills PONDS, used by keep()

    def keep(tree, gx, gy):
        """Decide if a tree stays. Trees never stand on the pond's mud rim. For
        density < 1 the forest is thinned: pines (cheap and good for contrast)
        are kept more often than the round L-System trees, and the corridor
        around the path and pond is thinned further so the light and the
        bark are easier to see. The back rows stay dense as a backdrop."""
        tx, tz = tree["translate"][0], tree["translate"][2]
        for pond in PONDS:
            dx, dz = tx - pond["center"][0], tz - pond["center"][1]
            if (dx / (pond["rim_radius_x"] + 0.6)) ** 2 + (dz / (pond["rim_radius_z"] + 0.6)) ** 2 < 1:
                return False
        if density >= 1.0:
            return True
        k = int(tree["groups"][0]["name"].split("_")[1])
        p = density if TREE_VARIANTS[k]["kind"] == "round" else min(1.0, density + 0.3)
        if gy >= 4 and abs(gx - (W - 1) / 2) <= 5:
            p *= 0.6
        return drng.random() < p

    out = []
    mushroom_lights = 0
    water = []
    for gy in range(H):
        for gx in range(W):
            tile = grid[gy][gx]
            x, z = ox + gx * CELL, oz + gy * CELL
            out.append(ground_cell(tile, x, z, rng))
            if tile == TREE:
                tree = tree_placement(rng, x, z)
                if keep(tree, gx, gy):
                    out.append(tree)
            elif tile == ROCK:
                props = rock_groups(rng, x, z) # always drawn from rng (keeps the stream)
                if beside_path(gx, W):
                    out += props
                else:
                    tree = tree_placement(frng, x, z)
                    if keep(tree, gx, gy):
                        out.append(tree)
            elif tile == MUSHROOM:
                props = mushroom_groups(rng, x, z)
                if beside_path(gx, W) or gy >= H - 4:
                    out += props  # the mushrooms along the path stay
                    if MOOD["glow_lights"] and mushroom_lights < 5:  # lights are costly
                        out.append(point_light(x, 0.6, z, [0.55, 0.3, 0.8]))
                        mushroom_lights += 1
                else:
                    tree = tree_placement(frng, x, z)
                    if keep(tree, gx, gy):
                        out.append(tree)
            elif tile == WATER:
                water.append((x, z))
    out += pond_parts
    out += trail_groups(grid, ox, oz)

    urng = random.Random(seed + 5000)
    for gy in range(H):
        for gx in range(W):
            if grid[gy][gx] == GRASS:
                out += undergrowth_groups(urng, ox + gx * CELL, oz + gy * CELL)

    out += ring_groups(random.Random(seed + 4000), W, H, ox, oz)

    # Open grass away from the path gets some trees too (not in the front rows,
    # where they would block the camera, and not near the pond's rim).
    pond_rim = PONDS[0] if PONDS else None
    for gy in range(H - 4):
        for gx in range(W):
            if grid[gy][gx] != GRASS or beside_path(gx, W):
                continue
            x, z = ox + gx * CELL, oz + gy * CELL
            if pond_rim and (x - pond_rim["center"][0]) ** 2 + (z - pond_rim["center"][1]) ** 2 \
                    < (pond_rim["rim_radius_x"] + 2.0) ** 2:
                continue
            if frng.random() < 0.6:
                tree = tree_placement(frng, x + frng.uniform(-0.5, 0.5),
                                      z + frng.uniform(-0.5, 0.5))
                if keep(tree, gx, gy):
                    out.append(tree)

    if water and MOOD["glow_lights"]: # one soft light over the pond
        wx = sum(p[0] for p in water) / len(water)
        wz = sum(p[1] for p in water) / len(water)
        out.append(point_light(wx, 1.2, wz, [0.15, 0.5, 0.65], (1.0, 0.15, 0.05)))
    out += firefly_groups(rng, MOOD["fireflies"], W * CELL / 2)
    return out


# ---------- Layout ----------
def clean_ground(grid, min_cells=6):
    """Tidy the WFC layout before building the scene.

    1. WFC sometimes leaves a 1-5 cell patch of water by itself. Turn those
       into grass so the forest has one real pond.
    2. Muddy shore is only wanted right around the pond. Shore tiles anywhere
       else (WFC scatters a few, e.g. around the tiny puddles) become grass, so
       the brown ground is just the pond's rim and the path.
    This only changes what is drawn; the layout itself still came from WFC."""
    H, W = len(grid), len(grid[0])
    rows = [list(r) for r in grid]
    seen = set()
    for sy in range(H):
        for sx in range(W):
            if rows[sy][sx] != WATER or (sx, sy) in seen:
                continue
            comp, stack = [], [(sx, sy)]
            seen.add((sx, sy))
            while stack:
                x, y = stack.pop()
                comp.append((x, y))
                for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                    if 0 <= nx < W and 0 <= ny < H and rows[ny][nx] == WATER \
                            and (nx, ny) not in seen:
                        seen.add((nx, ny))
                        stack.append((nx, ny))
            if len(comp) < min_cells:
                for x, y in comp:
                    rows[y][x] = GRASS
    for y in range(H):
        for x in range(W):
            if rows[y][x] != SHORE:
                continue
            near_water = any(0 <= x + dx < W and 0 <= y + dy < H
                             and rows[y + dy][x + dx] == WATER
                             for dx in (-1, 0, 1) for dy in (-1, 0, 1))
            if not near_water:
                rows[y][x] = GRASS
    return ["".join(r) for r in rows]


def build_forest(seed=4, size=20, example=None, texture=BARK_TEXTURE,
                 camera="low", mood="bright", detail="high", density=1.0):
    """Return (scene, grid).

    Most of the map comes from WFC, but some cells are forced to get the
    composition: a round pond in the middle and a 2-wide path from the front
    edge to the pond with mushrooms on both sides."""
    global MOOD
    MOOD = MOODS[mood]
    example = example or os.path.join(HERE, "example_map.txt")
    rules = wfc.learn_patterns(wfc.load_example(example))
    # tile weights: more trees and mushrooms, less water and path
    rules = rules.scaled({"T": 1.8, "M": 1.2, "~": 0.2, "=": 0.4})

    c = size // 2
    pond_y = c - 2
    fixed = {}
    # The path is columns c-1 and c, so its center line is c - 0.5. The pond and
    # the mushrooms are placed symmetrically around the same line, so the pond
    # sits in the middle of the path (and of the camera, which looks along x = 0).
    axis = c - 0.5
    for x in range(c - 4, c + 4):  # pond
        for dy in range(-3, 4):
            if (x - axis) ** 2 + dy * dy <= 10:
                fixed[(x, pond_y + dy)] = WATER
    for y in range(pond_y + 5, size):  # path, 2 tiles wide, grass on both sides
        fixed[(c - 1, y)] = PATH
        fixed[(c, y)] = PATH
        fixed[(c - 2, y)] = GRASS # without these WFC may widen the path to 3
        fixed[(c + 1, y)] = GRASS
    for y in (c + 5, c + 7, c + 9): # mushrooms along both sides
        if y < size:
            fixed[(c - 3, y)] = MUSHROOM
            fixed[(c + 2, y)] = MUSHROOM

    grid, _ = wfc.generate(rules, size, size, seed=seed, fixed=fixed,
                           min_counts={WATER: 24, PATH: 8})
    if grid is None:
        raise RuntimeError("WFC could not make a valid forest (try another seed)")

    grid = clean_ground(grid)

    extent = size * CELL
    if camera == "high": # above the forest, looking down at the layout
        cam_pos, cam_focus = (0, extent * 0.62, extent * 0.72), (0, 0, extent * 0.05)
    else: # near the ground at the front, looking toward the pond
        cam_pos, cam_focus = (0, 4.2, extent * 0.5 + 3), (0, 0.2, -4)
    scene = make_scene(forest_groups(grid, seed, density),
                       cam_pos=cam_pos, cam_focus=cam_focus,
                       templates=tree_templates(texture, detail),
                       ambient=MOOD["ambient"], light_color=MOOD["light"])
    return scene, grid


# ---------- Command line ----------
def write_test_scenes():
    """Small scenes used to check the tracer and the tree code."""
    ground = group("cube", [0.2, 0.5, 0.2], translate=[0, -0.5, 0], scale=[12, 1, 12])

    # an upright cylinder and a cylinder tilted 45 degrees about z, to check the
    # unit size, the rotation direction and the scale -> rotate -> translate order
    objs = [
        ground,
        group("cylinder", [0.6, 0.4, 0.2], translate=[-2, 0.5, 0]),
        group("cylinder", [0.8, 0.2, 0.2], translate=[2, 0.5, 0],
              rotate=[0, 0, 1, 45], scale=[0.3, 2, 0.3]),
    ]
    write(make_scene(objs), "scenefiles/forest/test.json")

    # one L-System tree, then the same tree with the bark texture
    write(make_scene([ground] + tree_groups(seed=1), (0, 3, 11), (0, 3, 0)),
          "scenefiles/forest/tree.json")
    write(make_scene([ground] + tree_groups(seed=1, texture=BARK_TEXTURE),
                     (0, 3, 11), (0, 3, 0)),
          "scenefiles/forest/tree_bark.json")


def main():
    ap = argparse.ArgumentParser(description="Generate forest scenes.")
    ap.add_argument("--seed", type=int, default=4, help="WFC / placement seed")
    ap.add_argument("--size", type=int, default=20, help="forest is size x size cells")
    ap.add_argument("--camera", choices=["low", "high"], default="low",
                    help="low = look into the forest, high = look down at it")
    ap.add_argument("--mood", choices=list(MOODS), default="bright",
                    help="bright = sunny green, night = moonlit and glowing")
    ap.add_argument("--detail", choices=list(DETAIL), default="high",
                    help="low = fewer branches and thicker trunks (faster renders)")
    ap.add_argument("--density", type=float, default=1.0,
                    help="fraction of trees to keep, 0 to 1 (1 = the full forest)")
    ap.add_argument("--out", default="scenefiles/forest/forest.json")
    ap.add_argument("--ponds", default="scenefiles/forest/forest_ponds.json",
                    help="where to write the pond centers and radii (the same for every "
                         "variant of one seed)")
    ap.add_argument("--example", default=None, help="example map text file")
    ap.add_argument("--print", action="store_true", help="print the tile grid")
    args = ap.parse_args()

    write_test_scenes()
    scene, grid = build_forest(args.seed, args.size, args.example, camera=args.camera,
                               mood=args.mood, detail=args.detail,
                               density=args.density)
    if args.print:
        print("\n".join(grid))
    write(scene, args.out)
    # pond centers and radii, for terrain code that needs to flatten them
    write({"ponds": PONDS}, args.ponds)


if __name__ == "__main__":
    main()
