"""Wave Function Collapse for the forest layout.

Makes a grid of tiles (tree, rock, pond, path, ...) that is "locally similar"
to a small hand-made example map.

Two ways of learning the rules from the example:
  * learn_rules()     simple tiled model: which single tile may sit next to
                      which single tile. It only looks at one neighbor at a
                      time, so ponds and paths come out broken up.
  * learn_patterns()  overlapping model: cut the example into N x N patterns
                      (default 2 x 2). Two patterns may be neighbors if they
                      agree where they overlap, so bigger structures (a pond
                      ringed by shore, a path) survive. The forest uses this.

The solver:
  1. Learn the patterns, how often each appears (its weight) and which
     patterns may touch.
  2. Every output cell starts with every pattern possible.
  3. Collapse: pick the undecided cell with the lowest entropy and choose one
     of its patterns at random, weighted by frequency.
  4. Propagate: remove neighbor options that no longer have support, and keep
     pushing the change outward.
  5. Repeat 3-4 until every cell is decided. If a cell runs out of options
     (a contradiction), throw the attempt away and restart.

A cell's options are one integer bitmask (bit i set = pattern i is still
possible), which makes the set operations fast.
"""
import math
import random
from collections import Counter

# direction name -> (dx, dy). y grows downward, like rows in the text map.
DIRS = {"N": (0, -1), "E": (1, 0), "S": (0, 1), "W": (-1, 0)}


class Contradiction(Exception):
    """A cell ran out of possible patterns, so this attempt failed."""


# ---------- 1. Learning the rules from an example map ----------
def load_example(path):
    """Read a text map: one character per tile, '#' lines are comments."""
    rows = []
    with open(path) as f:
        for line in f:
            line = line.strip()
            if line == "" or line.startswith("#"):
                continue
            rows.append(line)
    if len({len(r) for r in rows}) != 1:
        raise ValueError("example map rows must all be the same length")
    return rows


class Rules:
    def __init__(self, patterns, weights, allowed, n, fallback=None):
        self.patterns = patterns  # each pattern is n strings of n tiles
        self.weights = weights    # how common each pattern was (>0)
        self.allowed = allowed    # allowed[dir][i] = bitmask of patterns that
        #                           may sit in direction `dir` of pattern i
        self.n = n                # pattern size (1 = simple tiled model)
        self.fallback = fallback  # simple rules, for grids smaller than n x n
        self.cache = {}           # (mask, dir) -> allowed mask, speeds up propagate
        self.entropy_cache = {}   # mask -> entropy, speeds up cell selection

    @property
    def tiles(self):
        return sorted({t for p in self.patterns for row in p for t in row})

    def scaled(self, factors):
        """Copy of the rules where each pattern's weight is multiplied by the
        factor of every tile inside it (e.g. {"T": 0.75} for fewer trees). The
        adjacency rules stay exactly the same."""
        weights = []
        for p, w in zip(self.patterns, self.weights):
            for row in p:
                for t in row:
                    w *= factors.get(t, 1.0)
            weights.append(w)
        fb = self.fallback.scaled(factors) if self.fallback else None
        return Rules(self.patterns, weights, self.allowed, self.n, fb)


def learn_rules(example):
    """Simple tiled model: single-tile adjacency read straight off the map."""
    tiles = sorted(set("".join(example)))
    index = {t: i for i, t in enumerate(tiles)}
    weights = [0] * len(tiles)
    allowed = {d: [0] * len(tiles) for d in DIRS}
    h, w = len(example), len(example[0])
    for y in range(h):
        for x in range(w):
            a = index[example[y][x]]
            weights[a] += 1
            for d, (dx, dy) in DIRS.items():
                nx, ny = x + dx, y + dy
                if 0 <= nx < w and 0 <= ny < h:
                    allowed[d][a] |= 1 << index[example[ny][nx]]
    return Rules([(t,) for t in tiles], weights, allowed, 1)


def _variants(example, symmetry):
    """The example plus its mirrored / rotated copies. A top-down map has no
    real 'up', so a path that bends left is just as good as one that bends
    right. This gives the solver more variety from a small example."""
    def rotate(m):                       # 90 degrees clockwise
        return ["".join(col) for col in zip(*m[::-1])]

    def mirror(m):
        return [row[::-1] for row in m]

    if symmetry == 1:
        return [example]
    if symmetry == 2:
        return [example, mirror(example)]
    out, m = [], example # symmetry 8: 4 rotations x mirror
    for _ in range(4):
        out += [m, mirror(m)]
        m = rotate(m)
    return out


def learn_patterns(example, n=2, symmetry=8):
    """Overlapping model: N x N patterns and their overlap compatibility."""
    counts = Counter()
    for m in _variants(example, symmetry):
        h, w = len(m), len(m[0])
        for y in range(h - n + 1):
            for x in range(w - n + 1):
                counts[tuple(m[y + j][x:x + n] for j in range(n))] += 1
    patterns = list(counts)
    weights = [counts[p] for p in patterns]

    def compatible(p, q, dx, dy):
        # q sits at offset (dx, dy) from p; every tile in the overlap must match
        for y in range(n):
            for x in range(n):
                qx, qy = x - dx, y - dy
                if 0 <= qx < n and 0 <= qy < n and p[y][x] != q[qy][qx]:
                    return False
        return True

    allowed = {d: [0] * len(patterns) for d in DIRS}
    for d, (dx, dy) in DIRS.items():
        for i, p in enumerate(patterns):
            for j, q in enumerate(patterns):
                if compatible(p, q, dx, dy):
                    allowed[d][i] |= 1 << j
    return Rules(patterns, weights, allowed, n, fallback=learn_rules(example))


def dead_ends(rules):
    """Patterns with NO allowed neighbor in some direction. They always cause
    contradictions, so a good example map has none."""
    return [(p, d) for d in DIRS for i, p in enumerate(rules.patterns)
            if rules.allowed[d][i] == 0]


# ---------- 2. Propagation ----------
def _bits(mask):
    while mask:
        low = mask & -mask
        yield low.bit_length() - 1
        mask ^= low


def _propagate(rules, wave, w, h, stack):
    """Remove neighbor options that no longer have support. `stack` holds the
    cells that just changed."""
    while stack:
        c = stack.pop()
        x, y = c % w, c // w
        for d, (dx, dy) in DIRS.items():
            nx, ny = x + dx, y + dy
            if not (0 <= nx < w and 0 <= ny < h):
                continue
            nb = ny * w + nx
            # everything allowed in direction d of ANY pattern still in c
            # (remembered per mask, since the same masks come up over and over)
            key = (wave[c], d)
            possible = rules.cache.get(key)
            if possible is None:
                possible = 0
                for i in _bits(wave[c]):
                    possible |= rules.allowed[d][i]
                rules.cache[key] = possible
            new = wave[nb] & possible
            if new == 0:
                raise Contradiction()
            if new != wave[nb]:
                wave[nb] = new
                stack.append(nb)


# ---------- 3. One attempt ----------
def _entropy(rules, mask, rng):
    """Shannon entropy of the remaining options (higher = more undecided). A
    tiny random value breaks ties so the order is not always top-left first."""
    e = rules.entropy_cache.get(mask)
    if e is None:
        total = 0.0
        wlogw = 0.0
        for i in _bits(mask):
            wt = rules.weights[i]
            total += wt
            wlogw += wt * math.log(wt)
        e = math.log(total) - wlogw / total
        rules.entropy_cache[mask] = e
    return e + rng.random() * 1e-6


def _attempt(rules, W, H, rng, fixed):
    n = rules.n
    w, h = W - n + 1, H - n + 1 # one wave cell per pattern position
    wave = [(1 << len(rules.patterns)) - 1] * (w * h)

    # cells the caller forced to a tile (e.g. the pond in the middle)
    for (x, y), tile in fixed.items():
        cx, cy = min(x, w - 1), min(y, h - 1)
        ox, oy = x - cx, y - cy
        mask = 0
        for i, p in enumerate(rules.patterns):
            if p[oy][ox] == tile:
                mask |= 1 << i
        wave[cy * w + cx] &= mask
        if wave[cy * w + cx] == 0:
            raise Contradiction()
    # start by propagating everywhere: prunes patterns that can never fit
    _propagate(rules, wave, w, h, list(range(w * h)))

    while True:
        best, best_e = None, None
        for c, mask in enumerate(wave):
            if mask & (mask - 1) == 0: # exactly one pattern left: decided
                continue
            e = _entropy(rules, mask, rng)
            if best is None or e < best_e:
                best, best_e = c, e
        if best is None:
            break # every cell is decided
        options = list(_bits(wave[best]))
        choice = rng.choices(options, weights=[rules.weights[i] for i in options])[0]
        wave[best] = 1 << choice
        _propagate(rules, wave, w, h, [best])

    # turn the chosen patterns back into one tile per output cell
    grid = []
    for y in range(H):
        row = []
        for x in range(W):
            cx, cy = min(x, w - 1), min(y, h - 1)
            p = rules.patterns[wave[cy * w + cx].bit_length() - 1]
            row.append(p[y - cy][x - cx])
        grid.append("".join(row))
    return grid


# ---------- 4. Public functions ----------
def generate(rules, width, height, seed=0, fixed=None, min_counts=None,
             max_attempts=100):
    """Return (grid, attempts). grid is a list of strings (one per row), or
    None if every attempt hit a contradiction.

    fixed:      {(x, y): tile} cells forced to a tile
    min_counts: {tile: n} the result must contain at least n of that tile
                (e.g. at least a few pond tiles); otherwise it restarts
    """
    if rules.n > min(width, height):
        # grid too small for N x N patterns: use the simple single-tile rules
        if rules.fallback is None:
            raise ValueError("grid is smaller than the pattern size")
        rules = rules.fallback
    rng = random.Random(seed)
    fixed = fixed or {}
    min_counts = min_counts or {}
    for tile in fixed.values():
        if tile not in rules.tiles:
            raise ValueError("fixed tile %r is not in the example map" % tile)
    for attempt in range(1, max_attempts + 1):
        try:
            grid = _attempt(rules, width, height, rng, fixed)
        except Contradiction:
            continue
        counts = Counter("".join(grid))
        if all(counts[t] >= k for t, k in min_counts.items()):
            return grid, attempt
    return None, max_attempts


def violations(rules, grid):
    """Count N x N windows of `grid` that never appeared in the example (0
    means the whole grid is valid). Used by the tests."""
    n = rules.n
    known = set(rules.patterns)
    h, w = len(grid), len(grid[0])
    bad = 0
    for y in range(h - n + 1):
        for x in range(w - n + 1):
            if tuple(grid[y + j][x:x + n] for j in range(n)) not in known:
                bad += 1
    return bad
