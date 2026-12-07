"""Tests for the forest scene (forest.py): detail levels, pond names, placement.

Run from the proj 6 root folder:
    python3 generator/test_forest.py
"""
import os
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import forest


def count_prims(group):
    n = len(group.get("primitives", []))
    return n + sum(count_prims(g) for g in group.get("groups", []))


def scene_prims(scene):
    """Total primitives, counting each tree reference as its whole template."""
    templates = {t["name"]: count_prims(t) for t in scene["templateGroups"]}
    total = 0
    for g in scene["groups"]:
        refs = g.get("groups", [])
        if len(refs) == 1 and list(refs[0]) == ["name"]:
            total += templates[refs[0]["name"]]
        else:
            total += count_prims(g)
    return total


class TestDetail(unittest.TestCase):
    def test_low_detail_has_fewer_primitives(self):
        high, _ = forest.build_forest(seed=4, size=20, detail="high")
        low, _ = forest.build_forest(seed=4, size=20, detail="low")
        self.assertLess(scene_prims(low), scene_prims(high) / 2)

    def test_same_layout_at_both_detail_levels(self):
        _, grid_high = forest.build_forest(seed=4, size=20, detail="high")
        _, grid_low = forest.build_forest(seed=4, size=20, detail="low")
        self.assertEqual(grid_high, grid_low)

    def test_low_detail_trunks_are_thicker(self):
        # the first cylinder of tree_0 is the trunk; scale x is its diameter
        def trunk(detail):
            t = forest.tree_templates(forest.BARK_TEXTURE, detail)[0]
            return t["groups"][0]["scale"][0]
        self.assertGreater(trunk("low"), trunk("high"))

    def test_unknown_detail_is_rejected(self):
        with self.assertRaises(KeyError):
            forest.tree_templates(None, "medium")


class TestDensity(unittest.TestCase):
    def test_density_one_is_the_full_forest(self):
        full, _ = forest.build_forest(seed=4, size=20)
        same, _ = forest.build_forest(seed=4, size=20, density=1.0)
        self.assertEqual(full, same)

    def test_lower_density_has_fewer_trees(self):
        def trees(scene):
            return sum(1 for g in scene["groups"]
                       if g.get("groups") and list(g["groups"][0]) == ["name"])
        full, _ = forest.build_forest(seed=4, size=20, density=1.0)
        half, _ = forest.build_forest(seed=4, size=20, density=0.5)
        self.assertLess(trees(half), trees(full) * 0.9)

    def test_density_keeps_the_layout(self):
        _, a = forest.build_forest(seed=4, size=20, density=1.0)
        _, b = forest.build_forest(seed=4, size=20, density=0.3)
        self.assertEqual(a, b)

    def test_density_is_reproducible(self):
        a, _ = forest.build_forest(seed=4, size=20, density=0.5)
        b, _ = forest.build_forest(seed=4, size=20, density=0.5)
        self.assertEqual(a, b)


class TestPonds(unittest.TestCase):
    def setUp(self):
        self.scene, self.grid = forest.build_forest(seed=4, size=20)
        self.ponds = [g for g in self.scene["groups"]
                      if g.get("name", "").startswith("pond_")]

    def test_every_pond_is_named_and_exported(self):
        self.assertGreaterEqual(len(self.ponds), 1)
        names = [p["name"] for p in self.ponds]
        self.assertEqual(len(names), len(set(names)))          # unique names
        self.assertEqual(names, [p["name"] for p in forest.PONDS])

    def test_exported_center_matches_the_water_disc(self):
        for g, info in zip(self.ponds, forest.PONDS):
            self.assertAlmostEqual(g["translate"][0], info["center"][0])
            self.assertAlmostEqual(g["translate"][2], info["center"][1])
            self.assertAlmostEqual(g["scale"][0] / 2, info["radius_x"])

    def test_pond_is_centered_on_the_path(self):
        # path columns are c-1 and c, so the center line is world x = 0
        self.assertAlmostEqual(forest.PONDS[0]["center"][0], 0.0)

    def test_path_is_two_tiles_wide(self):
        row = self.grid[-1]
        self.assertEqual(row.count(forest.PATH), 2)

    def test_only_one_pond(self):
        self.assertEqual(len(self.ponds), 1)

    def test_only_known_tiles_are_used(self):
        self.assertTrue(set("".join(self.grid)) <= set("T.=~,RM"))

    def test_pond_is_in_the_grid(self):
        self.assertIn(forest.WATER, "".join(self.grid))


class TestSize(unittest.TestCase):
    def test_too_small_a_forest_fails_cleanly(self):
        # the forced pond and path need room; a tiny map raises a clear error
        with self.assertRaises(RuntimeError):
            forest.build_forest(seed=4, size=8)

    def test_larger_forests_work(self):
        for size in (12, 24):
            scene, grid = forest.build_forest(seed=4, size=size)
            self.assertEqual(len(grid), size)


class TestDeterminism(unittest.TestCase):
    def test_same_seed_same_scene(self):
        a, _ = forest.build_forest(seed=3, size=20)
        b, _ = forest.build_forest(seed=3, size=20)
        self.assertEqual(a, b)

    def test_different_seed_different_scene(self):
        a, _ = forest.build_forest(seed=3, size=20)
        b, _ = forest.build_forest(seed=4, size=20)
        self.assertNotEqual(a, b)


if __name__ == "__main__":
    unittest.main(verbosity=2)
