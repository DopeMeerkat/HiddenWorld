"""Builds a tiny scene to test scrolling textures in the C++ ray tracer.

    python3 generator/make_scroll_test.py

Writes:
  scenefiles/forest/textures/scroll_test.png   4 vertical stripes: red, green, blue, yellow
  scenefiles/forest/scroll_test.json           one cube facing the camera, textured,
                                               scrolling 0.25 of the surface per unit time
  template_inis/forest/scroll_test_t0.ini      render at time = 0
  template_inis/forest/scroll_test_t1.ini      render at time = 1

The texture is exactly 4 stripes and the scroll speed is 1/4, so one unit of time
slides the pattern by exactly one stripe: the picture at time = 1 must be the
picture at time = 0 with the stripe colors rotated by one place. That is easy to
check by eye and in test_scroll.py.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import forest
import make_water_texture as mw

STRIPES = [(220, 40, 40), (40, 180, 60), (50, 80, 220), (240, 220, 50)]
TEXTURE = "scenefiles/forest/textures/scroll_test.png"
SIZE = 64  # 64 x 64 pixels, 16 pixels per stripe


def write_texture():
    row = []
    for x in range(SIZE):
        row += STRIPES[x * 4 // SIZE]
    mw.write_png(TEXTURE, [row] * SIZE, SIZE)
    print("wrote", TEXTURE)


def write_scene():
    cube = forest.group("cube", [1, 1, 1], None, None, [6, 3, 6],
                        "forest/textures/scroll_test.png",
                        extra={"textureU": 1, "textureV": 1,
                               "scrollU": 0.25, "scrollV": 0.0})
    scene = forest.make_scene([cube], cam_pos=(0, 0, 9), cam_focus=(0, 0, 0))
    forest.write(scene, "scenefiles/forest/scroll_test.json")


def write_inis():
    for t in (0, 1):
        text = """[IO]
    scene = scenefiles/forest/scroll_test.json
    output = student_outputs/scroll/test_t%d.png

[Canvas]
    width = 400
    height = 200

[Feature]
    shadows = false
    reflect = false
    refract = false
    texture = true
    texture-filter = Nearest
    parallel = false
    super-sample = false
    post-process = false
    acceleration = false
    depthoffield = false

[Settings]
    maximum-recursive-depth = 1
    samples-per-pixel = 1
    time = %d
""" % (t, t)
        path = "template_inis/forest/scroll_test_t%d.ini" % t
        with open(path, "w") as f:
            f.write(text)
        print("wrote", path)


if __name__ == "__main__":
    write_texture()
    write_scene()
    write_inis()
