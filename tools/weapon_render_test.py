"""Tests of tools/weapon_render.py, without Blender: python3 -I tools/weapon_render_test.py"""

import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import weapon_render  # noqa: E402


def row(i, model="", skill="sword"):
    return {"id": i, "name": i, "picture": "", "model": model, "texture": "", "skill": skill, "attack": "", "damage": "1d4"}


def touch(root, *paths):
    for p in paths:
        os.makedirs(os.path.dirname(os.path.join(root, p)), exist_ok=True)
        open(os.path.join(root, p), "w").close()


class WeaponRenderTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = self.tmp.name
        self.rows = {"a": row("a", "a"), "b": row("b", "b"), "c": row("c", skill="axe")}

    def tearDown(self):
        self.tmp.cleanup()

    def test_shipped_weapons_are_registered(self):
        rows = weapon_render.read_weapons()
        doll = os.path.join(weapon_render.MODELS, "paper_doll.py")
        placed = weapon_render.dict_keys(doll, "WEAPONS") | weapon_render.dict_keys(doll, "RANGED")
        builders = weapon_render.dict_keys(os.path.join(weapon_render.MODELS, "items.py"), "BUILDERS")
        self.assertIn("sword", rows)
        self.assertEqual(weapon_render.unregistered(rows, list(rows), placed, builders), [])
        self.assertEqual(weapon_render.work(rows, list(rows), False, False), ([], []))

    def test_choice(self):
        self.assertEqual(weapon_render.choose(self.rows, [], "sword"), (["a", "b"], []))
        self.assertEqual(weapon_render.choose(self.rows, ["c"], "sword"), (["a", "b", "c"], []))
        self.assertEqual(len(weapon_render.choose(self.rows, ["x"], None)[1]), 1)
        self.assertEqual(len(weapon_render.choose(self.rows, [], "swords")[1]), 1)

    def test_unregistered_said(self):
        self.assertEqual(len(weapon_render.unregistered(self.rows, ["a", "b", "c"], {"a", "c"}, {"a"})), 2)

    def test_only_the_missing(self):
        touch(self.root, "media/models/items/weapons/a.md3", "media/textures/items/weapons/a.png",
              "media/textures/inventory/weapons/a.png", "media/textures/inventory/weapons/b.png")
        every = ["a", "b", "c"]
        # b's picture is there but its model is not: a new model, so a new picture; c has no model
        self.assertEqual(weapon_render.work(self.rows, every, False, False, self.root), (["b"], ["b", "c"]))
        self.assertEqual(weapon_render.work(self.rows, every, True, False, self.root), (["a", "b"], every))
        self.assertEqual(weapon_render.work(self.rows, every, False, True, self.root), ([], every))

    def test_new_files_go_into_the_group(self):
        touch(self.root, "items/new.md3", "items/weapons/old.md3")
        for name in ("new.md3", "weapons/old.md3", "none.md3"):
            weapon_render.into_group(os.path.join(self.root, "items", name))
        self.assertEqual(sorted(os.listdir(os.path.join(self.root, "items", "weapons"))), ["new.md3", "old.md3"])


if __name__ == "__main__":
    unittest.main()
