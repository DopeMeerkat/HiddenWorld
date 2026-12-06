"""Tests for the L-System code (lsystem.py).

Run from the prj 6 root folder:
    python3 generator/test_lsystem.py

What is checked:
  - the string rewriting (expand) does what the rules say
  - the turtle draws the right branches (count, length, direction, shrinking)
  - a branch is turned into a translate / rotate / scale that really puts the
    unit cylinder from one end point to the other
  - the same seed gives the same tree
"""

import math
import os
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import lsystem


def length(v):
    return math.sqrt(sum(c * c for c in v))


def apply_transform(point, translate, rotate, scale):
    """What the ray tracer does to a point of the unit cylinder: scale, then
    rotate, then translate."""
    p = [point[i] * scale[i] for i in range(3)]
    if rotate:
        axis = lsystem.normalize(rotate[:3])
        p = lsystem.rotate_vec(p, axis, rotate[3])
    return [p[i] + translate[i] for i in range(3)]


class TestExpand(unittest.TestCase):
    def test_no_iterations_returns_the_axiom(self):
        self.assertEqual(lsystem.expand("FA", {"A": "FB"}, 0), "FA")

    def test_one_step_replaces_symbols_with_rules(self):
        self.assertEqual(lsystem.expand("FA", {"A": "F[A]"}, 1), "FF[A]")

    def test_symbols_without_a_rule_are_copied(self):
        self.assertEqual(lsystem.expand("F+-[]", {"A": "X"}, 3), "F+-[]")

    def test_two_steps(self):
        self.assertEqual(lsystem.expand("A", {"A": "AB", "B": "A"}, 3), "ABAAB")

    def test_string_grows_with_iterations(self):
        sizes = [len(lsystem.expand("FA", lsystem.DEFAULT_RULES, n)) for n in range(4)]
        self.assertEqual(sizes, sorted(sizes))
        self.assertEqual(len(set(sizes)), 4)


class TestVectors(unittest.TestCase):
    def test_rotation_direction(self):
        # +90 degrees about +z turns +y toward -x (right-hand rule)
        v = lsystem.rotate_vec([0, 1, 0], [0, 0, 1], 90)
        for got, want in zip(v, [-1, 0, 0]):
            self.assertAlmostEqual(got, want)

    def test_rotation_keeps_length(self):
        v = lsystem.rotate_vec([1, 2, 3], lsystem.normalize([1, 1, 0]), 37)
        self.assertAlmostEqual(length(v), length([1, 2, 3]))

    def test_normalize(self):
        self.assertAlmostEqual(length(lsystem.normalize([3, 4, 0])), 1.0)
        self.assertEqual(lsystem.normalize([0, 0, 0]), [0, 0, 0])


class TestTurtle(unittest.TestCase):
    def test_one_forward_goes_up_by_the_step(self):
        segs, leaves = lsystem.interpret("F", step=2.0)
        self.assertEqual(len(segs), 1)
        start, end, _ = segs[0]
        self.assertEqual(start, [0, 0, 0])
        for got, want in zip(end, [0, 2, 0]):
            self.assertAlmostEqual(got, want)
        self.assertEqual(leaves, [])

    def test_each_f_is_a_segment_and_each_a_is_a_leaf(self):
        segs, leaves = lsystem.interpret("FFAF[A]")
        self.assertEqual(len(segs), 3)
        self.assertEqual(len(leaves), 2)

    def test_branch_is_shorter_and_thinner_after_a_bracket(self):
        segs, _ = lsystem.interpret("F[F]", step=1.0, shrink=0.5, radius=0.2)
        trunk, branch = segs
        self.assertAlmostEqual(
            length([branch[1][i] - branch[0][i] for i in range(3)]), 0.5
        )
        self.assertAlmostEqual(branch[2], 0.1)
        self.assertAlmostEqual(trunk[2], 0.2)

    def test_closing_bracket_returns_to_the_saved_position(self):
        segs, _ = lsystem.interpret("F[+F]F", angle_deg=30)
        # the third segment starts where the trunk ended, not where the branch ended
        self.assertEqual(segs[2][0], segs[0][1])

    def test_turn_changes_direction(self):
        segs, _ = lsystem.interpret("+F", angle_deg=90, seed=0)
        start, end, _ = segs[0]
        d = [end[i] - start[i] for i in range(3)]
        self.assertGreater(abs(d[0]), abs(d[1]))  # mostly sideways now

    def test_same_seed_same_tree(self):
        a = lsystem.tree_data(seed=7)
        b = lsystem.tree_data(seed=7)
        self.assertEqual(a, b)

    def test_different_seed_different_tree(self):
        self.assertNotEqual(lsystem.tree_data(seed=1), lsystem.tree_data(seed=2))

    def test_default_tree_size(self):
        segs, leaves = lsystem.tree_data(seed=0, iterations=4)
        self.assertEqual(len(segs), 161)  # branches
        self.assertEqual(len(leaves), 81)  # leaves
        self.assertTrue(all(s[2] > 0 for s in segs))

    def test_more_iterations_more_branches(self):
        small = len(lsystem.tree_data(iterations=2)[0])
        big = len(lsystem.tree_data(iterations=3)[0])
        self.assertLess(small, big)


class TestSegmentTransform(unittest.TestCase):
    def check(self, p0, p1, rad=0.1):
        t, r, s = lsystem.segment_to_group_args(p0, p1, rad)
        # the unit cylinder runs from y = -0.5 to y = +0.5 along its own axis
        bottom = apply_transform([0, -0.5, 0], t, r, s)
        top = apply_transform([0, 0.5, 0], t, r, s)
        for got, want in zip(bottom, p0):
            self.assertAlmostEqual(got, want, places=6)
        for got, want in zip(top, p1):
            self.assertAlmostEqual(got, want, places=6)
        self.assertAlmostEqual(s[0], 2 * rad)  # unit cylinder has radius 0.5

    def test_straight_up_needs_no_rotation(self):
        t, r, s = lsystem.segment_to_group_args([0, 0, 0], [0, 2, 0], 0.1)
        self.assertIsNone(r)
        self.check([0, 0, 0], [0, 2, 0])

    def test_straight_down_flips_over(self):
        t, r, s = lsystem.segment_to_group_args([0, 2, 0], [0, 0, 0], 0.1)
        self.assertEqual(r, [1.0, 0.0, 0.0, 180.0])
        self.check([0, 2, 0], [0, 0, 0])

    def test_leaning_branches(self):
        self.check([0, 0, 0], [1, 1, 0])
        self.check([1, 2, 3], [2, 3.5, -1])
        self.check([0, 0, 0], [0, 0, 1])
        self.check([-1, 0.5, 2], [-3, 2, 2.5], rad=0.25)

    def test_scale_length_matches_the_branch(self):
        t, r, s = lsystem.segment_to_group_args([0, 0, 0], [3, 4, 0], 0.1)
        self.assertAlmostEqual(s[1], 5.0)

    def test_every_branch_of_a_real_tree_lands_on_its_endpoints(self):
        segs, _ = lsystem.tree_data(seed=3, iterations=3)
        for p0, p1, rad in segs:
            self.check(p0, p1, rad)


if __name__ == "__main__":
    unittest.main(verbosity=2)
