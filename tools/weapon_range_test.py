"""Tests of tools/weapon_range.py: python3 -I tools/weapon_range_test.py"""

import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import weapon_range  # noqa: E402

VALUES = [30, 60, 120, 300, 700]


def row(i, value, attack="", treasure="", two=""):
    return {"id": i, "value": str(value), "treasure": treasure, "skill": "sword", "damage": "3d3", "attack": attack, "recovery": "2", "two_handed": two}


class WeaponRangeTest(unittest.TestCase):
    def test_average(self):
        self.assertEqual([weapon_range.average(d) for d in ("3d3", "1d6+1", "4d5")], [6, 4.5, 12])

    def test_the_levels_come_from_the_games_source(self):
        source = (weapon_range.ROOT / "src/rules/loot.cpp").read_text(encoding="utf-8")
        self.assertEqual(len(weapon_range.treasure_values(source)), 5)
        self.assertEqual([weapon_range.level_of(row("a", v), VALUES) for v in (30, 31, 700, 701)], [1, 2, 5, 6])
        self.assertEqual(weapon_range.level_of(row("a", 900, treasure="0"), VALUES), 0)

    def test_the_dear_are_found_less(self):
        table = [row("a", 700), row("b", 1400), row("c", 5000, treasure="0"), row("d", 50)]
        self.assertAlmostEqual(weapon_range.find_share(table[1], table, VALUES), 0.5 / 1.5)
        self.assertEqual(weapon_range.find_share(table[2], table, VALUES), 0)

    def test_a_line(self):
        shops = [{"keeper": "tom", "stock": "a 2 aa 5"}]
        [one, two] = weapon_range.lines_of("sword", [row("a", 100, "4"), row("b", 100, "4", two="yes")], shops, VALUES, 50)
        self.assertEqual(one[5:9], ("10", "5.0", "10.0", "20.0"))
        self.assertEqual(one[-1], "tom 2")
        self.assertEqual((two[2], two[8]), ("2", ""))


if __name__ == "__main__":
    unittest.main()
