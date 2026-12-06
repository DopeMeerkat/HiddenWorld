"""Checks for the scrolling water texture.

Run from the prj 6 root folder:
    python3 generator/test_scroll.py

  - the water image tiles seamlessly (so it can wrap while scrolling)
  - the pond in the scene uses the texture and has a scroll speed
  - 12 frames of scrolling move the texture exactly one tile (the loop closes)
  - the C++ ray tracer really scrolls: a 4-stripe texture on a cube, rendered at
    time 0 and time 1, shifts by exactly one stripe (needs the built tracer and
    Pillow; skipped otherwise)
"""
import glob
import os
import subprocess
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import forest
import make_water_texture as mw


class TestWaterTexture(unittest.TestCase):
    def test_tiles_seamlessly(self):
        # one step past the right / bottom edge must equal the left / top edge
        for t in (0.0, 0.31, 0.77):
            self.assertAlmostEqual(mw.height(0.0, t), mw.height(1.0, t), places=9)
            self.assertAlmostEqual(mw.height(t, 0.0), mw.height(t, 1.0), places=9)

    def test_colors_are_valid(self):
        for h in (-1.0, 0.0, 0.9, 1.0):
            self.assertTrue(all(0 <= c <= 255 for c in mw.color(h)))


class TestPondMaterial(unittest.TestCase):
    def test_pond_has_scrolling_texture(self):
        scene, _ = forest.build_forest(seed=4, size=20)
        ponds = [g for g in scene["groups"] if g.get("name", "").startswith("pond_")]
        self.assertEqual(len(ponds), 1)
        m = ponds[0]["primitives"][0]
        self.assertEqual(m["textureFile"], forest.WATER_TEXTURE)
        self.assertGreater(m["scrollU"], 0)
        self.assertEqual(m["blend"], 1.0)

    def test_twelve_frames_loop_exactly_one_tile(self):
        shift = forest.WATER_SCROLL * 12 # uv shift after 12 frames
        self.assertAlmostEqual(shift * forest.WATER_TILES, 1.0)


ROOT = os.path.dirname(HERE)
TRACER = (glob.glob(os.path.join(ROOT, "build", "*Release*", "projects_ray")) or [None])[0]


@unittest.skipUnless(TRACER, "build the ray tracer first")
class TestTracerScroll(unittest.TestCase):
    """Renders the stripe scene (make_scroll_test.py) with the real tracer."""

    @classmethod
    def setUpClass(cls):
        try:
            from PIL import Image
        except ImportError:
            raise unittest.SkipTest("Pillow is needed to read the renders")
        cls.Image = Image
        import make_scroll_test
        os.chdir(ROOT)  # the ini files use paths relative to the project root
        make_scroll_test.write_texture()
        make_scroll_test.write_scene()
        make_scroll_test.write_inis()
        cls.stripes = {}
        for t in (0, 1):
            subprocess.run([TRACER, "template_inis/forest/scroll_test_t%d.ini" % t],
                           check=True, capture_output=True)
            im = Image.open("student_outputs/scroll/test_t%d.png" % t).convert("RGB")
            w, h = im.size
            # sample the middle of each of the 4 stripes across the cube face
            # (the face covers about the middle 60% of the picture)
            xs = [int(w * (0.20 + 0.60 * (i + 0.5) / 4)) for i in range(4)]
            cls.stripes[t] = [im.getpixel((x, h // 2)) for x in xs]

    def test_stripes_are_distinct_at_time_zero(self):
        self.assertEqual(len(set(self.stripes[0])), 4)

    def test_time_one_shifts_by_exactly_one_stripe(self):
        a, b = self.stripes[0], self.stripes[1]
        self.assertEqual(b[:3], a[1:])  # everything moved one stripe to the left

    def test_time_zero_matches_an_unscrolled_texture(self):
        # the first stripe is red-ish (220, 40, 40 lit), the last yellow-ish
        r, g, bl = self.stripes[0][0]
        self.assertTrue(r > g and r > bl)


if __name__ == "__main__":
    unittest.main(verbosity=2)
