"""L-System trees for the forest generator.

An L-System is a string that gets rewritten by rules several times. The final
string is then read like turtle-graphics commands to draw a branching tree.

  expand()                  grow a long string from a short axiom
  interpret()               walk the string with a 3D turtle, record branches and leaves
  segment_to_group_args()   turn a branch into translate / rotate / scale numbers
                            for the scene file
"""
import math
import random


# ---------- Rewriting ----------
def expand(axiom, rules, iterations):
    """Replace every symbol that has a rule, `iterations` times."""
    s = axiom
    for _ in range(iterations):
        # symbols without a rule (F, [, ], &, /, ...) are copied unchanged
        s = "".join(rules.get(ch, ch) for ch in s)
    return s


# ---------- Vector helpers (standard library only, no numpy) ----------
def normalize(v):
    n = math.sqrt(sum(c * c for c in v))
    return [c / n for c in v] if n > 1e-9 else list(v)


def cross(a, b):
    return [a[1] * b[2] - a[2] * b[1],
            a[2] * b[0] - a[0] * b[2],
            a[0] * b[1] - a[1] * b[0]]


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def rotate_vec(v, axis, deg):
    """Rotate v around a unit axis by deg degrees (Rodrigues' formula,
    right-hand rule: +90 degrees about +z turns +y toward -x)."""
    t = math.radians(deg)
    c, s = math.cos(t), math.sin(t)
    k = cross(axis, v)
    d = dot(axis, v)
    return [v[i] * c + k[i] * s + axis[i] * d * (1 - c) for i in range(3)]


# ---------- Turtle interpretation ----------
def interpret(string, angle_deg=30, step=1.0, shrink=0.8, radius=0.1,
              leaf_size=0.35, seed=0):
    """Walk the string and return (segments, leaves).

    segments: list of (start, end, radius)
    leaves:   list of (position, size)

    Symbols:
      F        draw a branch forward
      + -      turn left / right
      & ^      pitch down / up
      / \\      roll around the heading (spreads branches out in 3D)
      [ ]      start / end a side branch (save / restore the turtle)
      A        a growing tip; whatever is left at the end becomes a leaf
    """
    rng = random.Random(seed)  # same seed gives the same tree
    pos = [0.0, 0.0, 0.0]
    # the turtle's three directions: heading, left and up
    H = [0.0, 1.0, 0.0]
    L = [-1.0, 0.0, 0.0]
    U = [0.0, 0.0, 1.0]
    length, rad = step, radius
    stack = []
    segments, leaves = [], []

    def jitter():
        # base angle +/- 25% so the tree is not perfectly symmetric
        return angle_deg * (1 + rng.uniform(-0.25, 0.25))

    for ch in string:
        if ch == "F":
            end = [pos[i] + H[i] * length for i in range(3)]
            segments.append((list(pos), end, rad))
            pos = end
        elif ch in "+-":
            a = jitter() * (1 if ch == "+" else -1)
            H, L = rotate_vec(H, U, a), rotate_vec(L, U, a)
        elif ch in "&^":
            a = jitter() * (1 if ch == "&" else -1)
            H, U = rotate_vec(H, L, a), rotate_vec(U, L, a)
        elif ch in "/\\":
            a = jitter() * (1 if ch == "/" else -1)
            L, U = rotate_vec(L, H, a), rotate_vec(U, H, a)
        elif ch == "[":
            # side branches are shorter and thinner than their parent
            stack.append((list(pos), list(H), list(L), list(U), length, rad))
            length *= shrink
            rad *= shrink
        elif ch == "]":
            pos, H, L, U, length, rad = stack.pop()
        elif ch == "A":
            leaves.append((list(pos), leaf_size))
    return segments, leaves


# ---------- Branch -> scene transform ----------
def segment_to_group_args(p0, p1, rad):
    """Transform that places a unit cylinder (1 tall, radius 0.5, along y,
    centered on its origin) so it spans p0 -> p1.

    The ray tracer applies scale, then rotate, then translate:
      scale      set the length and thickness
      rotate     turn the y axis to point from p0 toward p1
      translate  move the center to the midpoint of p0 and p1
    Returns (translate, rotate, scale); rotate is [x, y, z, degrees] or None."""
    d = [p1[i] - p0[i] for i in range(3)]
    length = math.sqrt(dot(d, d))
    d = normalize(d)
    mid = [(p0[i] + p1[i]) / 2 for i in range(3)]
    y = [0.0, 1.0, 0.0]
    c = max(-1.0, min(1.0, dot(y, d))) # clamp so acos never sees 1.0000001
    axis = cross(y, d)
    if math.sqrt(dot(axis, axis)) < 1e-6:
        # straight up (no rotation) or straight down (flip 180 degrees)
        rotate = None if c > 0 else [1.0, 0.0, 0.0, 180.0]
    else:
        rotate = normalize(axis) + [math.degrees(math.acos(c))]
    # diameter is 2 * radius because the unit cylinder has radius 0.5
    return mid, rotate, [2 * rad, length, 2 * rad]


# ---------- Trees ----------
# Every growing tip A becomes a trunk piece plus three side branches. The four
# "/" roll the turtle 4 x 30 = 120 degrees, so the branches spread evenly
# around the trunk.
DEFAULT_RULES = {"A": "F[&FA]////[&FA]////[&FA]"}


def tree_data(seed=0, iterations=4, angle=30, step=1.0, shrink=0.78, radius=0.1,
              leaf_size=0.35, rule=None):
    """Segments and leaves for one tree. `rule` replaces the rewrite rule for A
    to get a different shape."""
    rules = {"A": rule} if rule else DEFAULT_RULES
    s = expand("FA", rules, iterations) # a trunk piece, then a growing tip
    return interpret(s, angle, step, shrink, radius, leaf_size, seed=seed)
