"""Tests for the Wave Function Collapse solver (wfc.py).

Run from the prj root folder:
    python3 generator/test_wfc.py

What is checked:
  - the example map teaches rules with no dead ends
  - every output is valid (all 2x2 windows appeared in the example)
  - the same seed gives the same map, different seeds give different maps
  - tiny and large grids work (1x1, 2x3, 40x40)
  - forced cells and minimum tile counts are respected
  - a rule set that cannot be solved returns None instead of crashing
"""
import os
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import wfc

EXAMPLE = wfc.load_example(os.path.join(HERE, "example_map.txt"))
RULES = wfc.learn_patterns(EXAMPLE)


class TestRules(unittest.TestCase):
    def test_example_has_no_dead_ends(self):
        self.assertEqual(wfc.dead_ends(RULES), [])
        self.assertEqual(wfc.dead_ends(wfc.learn_rules(EXAMPLE)), [])

    def test_tiled_rules_are_symmetric(self):
        # if B may be east of A, then A may be west of B
        r = wfc.learn_rules(EXAMPLE)
        for a in range(len(r.patterns)):
            for b in range(len(r.patterns)):
                east = bool(r.allowed["E"][a] & (1 << b))
                west = bool(r.allowed["W"][b] & (1 << a))
                self.assertEqual(east, west)

    def test_symmetry_adds_patterns(self):
        plain = wfc.learn_patterns(EXAMPLE, symmetry=1)
        full = wfc.learn_patterns(EXAMPLE, symmetry=8)
        self.assertGreater(len(full.patterns), len(plain.patterns))


class TestGenerate(unittest.TestCase):
    def test_output_is_valid_for_many_seeds(self):
        for seed in range(10):
            grid, _ = wfc.generate(RULES, 16, 16, seed=seed)
            self.assertIsNotNone(grid)
            self.assertEqual(len(grid), 16)
            self.assertTrue(all(len(row) == 16 for row in grid))
            self.assertEqual(wfc.violations(RULES, grid), 0)

    def test_same_seed_same_map(self):
        a, _ = wfc.generate(RULES, 12, 12, seed=5)
        b, _ = wfc.generate(RULES, 12, 12, seed=5)
        self.assertEqual(a, b)

    def test_different_seeds_differ(self):
        maps = {tuple(wfc.generate(RULES, 12, 12, seed=s)[0]) for s in range(6)}
        self.assertGreater(len(maps), 1)

    def test_tiny_grids(self):
        for w, h in [(1, 1), (2, 3), (3, 2)]:
            grid, _ = wfc.generate(RULES, w, h, seed=1)
            self.assertIsNotNone(grid)
            self.assertEqual((len(grid[0]), len(grid)), (w, h))

    def test_large_grid(self):
        grid, _ = wfc.generate(RULES, 40, 40, seed=2)
        self.assertIsNotNone(grid)
        self.assertEqual(wfc.violations(RULES, grid), 0)

    def test_fixed_cell_is_respected(self):
        for seed in range(5):
            grid, _ = wfc.generate(RULES, 15, 15, seed=seed, fixed={(7, 7): "R"})
            self.assertEqual(grid[7][7], "R")
            self.assertEqual(wfc.violations(RULES, grid), 0)

    def test_fixed_cell_on_the_border(self):
        grid, _ = wfc.generate(RULES, 10, 10, seed=3, fixed={(9, 9): "~"})
        self.assertEqual(grid[9][9], "~")

    def test_min_counts(self):
        grid, _ = wfc.generate(RULES, 20, 20, seed=1, min_counts={"~": 8})
        self.assertGreaterEqual("".join(grid).count("~"), 8)

    def test_scaled_weights_keep_rules_valid(self):
        rules = RULES.scaled({"T": 0.5, "R": 0.05})
        grid, _ = wfc.generate(rules, 16, 16, seed=1)
        self.assertEqual(wfc.violations(RULES, grid), 0)


class TestUnsolvable(unittest.TestCase):
    def test_impossible_rules_return_none(self):
        # in this example A is always followed by B and B is a dead end going
        # east, so a wider row can never be completed
        rules = wfc.learn_rules(["AB"])
        grid, attempts = wfc.generate(rules, 4, 1, seed=0, max_attempts=5)
        self.assertIsNone(grid)
        self.assertEqual(attempts, 5)

    def test_impossible_fixed_cell(self):
        # "Z" is not a tile in the example at all
        with self.assertRaises(ValueError):
            wfc.generate(RULES, 8, 8, seed=0, fixed={(1, 1): "Z"})


if __name__ == "__main__":
    unittest.main(verbosity=2)
