"""Tests of tools/media_check.py and tools/media_paths.py (plan media-groups): python3 -I tools/media_check_test.py"""

import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import media_check  # noqa: E402
import media_paths  # noqa: E402


def touch(root, *paths):
    for p in paths:
        os.makedirs(os.path.dirname(os.path.join(root, p)), exist_ok=True)
        open(os.path.join(root, p), "w").close()


class CheckTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = self.tmp.name

    def tearDown(self):
        self.tmp.cleanup()

    def test_grouped_files_pass(self):
        touch(self.root, "media/textures/inventory/weapons/dagger.png", "media/models/items/weapons/dagger.md3",
              "media/textures/items/weapons/dagger.png", "content/maps/regions/pagirys/region.map")
        self.assertEqual(media_check.check(self.root), [])

    def test_a_loose_file_an_unknown_group_a_twice_name(self):
        touch(self.root, "media/textures/inventory/dagger.png", "media/textures/inventory/swords/sword.png",
              "media/textures/inventory/weapons/axe.png", "media/textures/inventory/misc/axe.png")
        errors = "\n".join(media_check.check(self.root))
        self.assertIn("inventory/dagger.png: not in a group", errors)
        self.assertIn("no group 'swords' for items", errors)
        self.assertIn("weapons/axe.png: the name is taken by media/textures/inventory/misc/axe.png", errors)

    def test_a_texture_in_another_group_than_its_model(self):
        touch(self.root, "media/models/items/weapons/dagger.md3", "media/textures/items/misc/dagger.png")
        self.assertEqual(media_check.check(self.root),
                         ["media/textures/items/misc/dagger.png: in group misc, its model in weapons"])

    def test_a_building_without_its_normal_map(self):
        folder = "media/textures/decor/buildings/"
        touch(self.root, folder + "barn.png", folder + "izba.png", folder + "izba_n.png", folder + "inn_n.png",
              folder + "izba_e.png", folder + "hut_e.png", "media/textures/decor/trees/oak.png")
        self.assertEqual(media_check.check(self.root), [
            folder + "barn.png: no normal map: python3 tools/blender/normal_maps.py SCRIPT barn",
            folder + "hut_e.png: an edge picture without its texture hut.png",
            folder + "inn_n.png: a normal map without its texture inn.png"])

    def test_a_building_without_its_detail_map(self):
        folder = "media/models/decor/buildings/"
        touch(self.root, folder + "barn.md3", folder + "izba.md3", folder + "izba.detail", folder + "hut.detail",
              "media/models/decor/village/cart.md3")
        self.assertEqual(media_check.check(self.root), [
            folder + "barn.md3: no detail map: python3 tools/blender/detail_maps.py SCRIPT barn",
            folder + "hut.detail: a detail map without its model hut.md3"])

    def test_a_map_loose_in_the_maps_folder(self):
        touch(self.root, "content/maps/pagirys/region.map")
        self.assertIn("no group 'pagirys' for maps", "\n".join(media_check.check(self.root)))

    def test_paths_find_and_place_in_the_group(self):
        touch(self.root, "items/weapons/dagger.png")
        folder = os.path.join(self.root, "items")
        self.assertEqual(media_paths.find(folder, "dagger.png"), os.path.join(folder, "weapons", "dagger.png"))
        self.assertEqual(media_paths.placed(os.path.join(folder, "dagger.png")),
                         os.path.join(folder, "weapons", "dagger.png"))
        self.assertEqual(media_paths.placed(os.path.join(folder, "new.png")), os.path.join(folder, "new.png"))
        touch(self.root, "monsters/animals/rat.glb", "monsters/vermin/worm.md3")
        folder = os.path.join(self.root, "monsters")
        self.assertEqual(media_paths.model_stem(folder, "rat"), os.path.join(folder, "animals", "rat"))
        self.assertEqual(media_paths.model_stem(folder, "worm"), os.path.join(folder, "vermin", "worm"))

    def test_a_look_shares_its_models_normal_map(self):
        names = {"izba_long", "izba_long_n", "izba_long_old", "izba_long_old_blue", "hut", "hut_old_red"}
        self.assertTrue(media_check.recoloured("izba_long_old_blue", names))
        self.assertTrue(media_check.recoloured("izba_long_old", names))
        self.assertFalse(media_check.recoloured("hut_old_red", names))  # its model has none
        self.assertFalse(media_check.recoloured("izba_long", names))

    def test_the_shipped_tree_passes(self):
        self.assertEqual(media_check.check(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")), [])


if __name__ == "__main__":
    unittest.main()
