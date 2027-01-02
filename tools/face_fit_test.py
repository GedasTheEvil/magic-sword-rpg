#!/usr/bin/env python3
"""The plain rules of tools/face_fit.py (plan family-easter-egg); the detector, the solver and Blender are not run."""

import json
import unittest

import face_fit


class FaceFit(unittest.TestCase):
    def test_left_and_right_are_one_slider(self):
        got = face_fit.pairs(["eyes/l-eye-scale-incr", "eyes/r-eye-scale-incr", "mouth/mouth-trans-up"])
        self.assertEqual(got, {"eyes/{s}-eye-scale-incr": ["eyes/l-eye-scale-incr", "eyes/r-eye-scale-incr"],
                               "mouth/mouth-trans-up": ["mouth/mouth-trans-up"]})

    def test_what_a_front_view_hides_is_left_alone(self):
        got = face_fit.pairs(["ears/l-ear-wing-incr", "nose/nose-scale-depth-incr", "nose/nose-trans-in", "eyes/l-eye-trans-in"])
        self.assertEqual(list(got), ["eyes/{s}-eye-trans-in"])

    def test_a_fitted_slider_replaces_the_old_and_drops_out_near_zero(self):
        got = face_fit.merged({"a": 0.5, "b": 0.4, "mine": 0.2}, {"a": 0.01, "b": 0.61234, "c": 0.3})
        self.assertEqual(got, {"mine": 0.2, "b": 0.612, "c": 0.3})

    def test_a_vertex_for_every_point(self):
        with open(face_fit.POINTS) as f:
            self.assertEqual(len(json.load(f)), 468)


if __name__ == "__main__":
    unittest.main()
