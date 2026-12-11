"""Tests of tools/table.py (plan data-tables): python3 -I tools/table_test.py"""

import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import table  # noqa: E402


class ShowTest(unittest.TestCase):
    def test_aligned_columns_comments_left_out_empty_cells_dotted(self):
        text = "# a comment\nid\tname\tdamage\n\nsword\tSword\t3d3\nhunting_knife\t\t1d3\nclub\tClub\n"
        self.assertEqual(table.show(text).splitlines(), [
            "id             name   damage",
            "-------------  -----  ------",
            "sword          Sword  3d3",
            "hunting_knife  .      1d3",
            "club           Club   .",
        ])

    def test_every_shipped_table_shows(self):
        root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "content", "tables")
        for dirpath, _, files in os.walk(root):
            for name in files:
                with open(os.path.join(dirpath, name), encoding="utf-8") as f:
                    self.assertGreater(len(table.show(f.read()).splitlines()), 2, name)


if __name__ == "__main__":
    unittest.main(verbosity=0)
