"""Tests of tools/balance.py and bin/balance (plan balance-report): a small map with known sums, its levels, the shipped caves'
experience, the layout.

    python3 -I tools/balance_test.py   (make check runs it, after the build)
"""

import contextlib
import io
import os
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import balance  # noqa: E402
from table import read_tsv  # noqa: E402

MAP = """indoor den
textures floor_slabs ceiling_rough wall_stone
entrance south 5 0 9
sector room floor 0 ceil 4 poly 0,0 10,0 10,10 0,10
monster rat 3 0 3 count 3 radius 1
monster rat_giant 7 0 3 count 2 radius 1
monster rat 7 0 7
"""


def monsters():
    header, rows = read_tsv((balance.ROOT / "content/tables/monsters.tsv").read_text())
    return {r[0]: dict(zip(header, r)) for r in rows}


class BalanceTest(unittest.TestCase):
    def program(self, *args, code=0):
        run = subprocess.run([balance.PROGRAM, *args], capture_output=True, text=True)
        self.assertEqual(run.returncode, code, run.stderr)
        return balance.parse(run.stdout)

    def small(self, extra=""):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        folder = os.path.join(tmp.name, "den")
        os.makedirs(folder)
        with open(os.path.join(folder, "indoor.map"), "w") as f:
            f.write(MAP + extra)
        return folder

    def test_a_small_maps_sums(self):
        rows = monsters()
        rat, giant = rows["rat"], rows["rat_giant"]
        folder = self.small("chest a 1 0 1 level 2\nchest b 9 0 1 level 1 gold 1d3+8\n")
        [(cells, kinds)] = self.program(folder)
        self.assertEqual(cells[:3], ["den", "1", str(4 * int(rat["xp"]) + 2 * int(giant["xp"]))])
        self.assertEqual(cells[3], "0")  # no quest
        self.assertEqual((rat["gold"], giant["gold"]), ("1d3", "1d6"))
        self.assertEqual(cells[4], "15")  # 4 x 2 and 2 x 3.5
        self.assertEqual(cells[5], "115")  # 2d20 x 5 is 105 on average, 1d3+8 is 10
        self.assertEqual([k[:4] for k in kinds],
                         [["rat", "4", rat["hp"], rat["xp"]], ["rat_giant", "2", giant["hp"], giant["xp"]]])

    def test_the_level_follows_the_experience_or_is_given(self):
        folder = self.small("monster bear_old 5 0 5 count 2\n")  # 3000 and the rats' 100: level 3 at 3000
        first, second = self.program(folder, folder)
        self.assertEqual((first[0][1], first[0][7]), ("1", "3"))
        self.assertEqual(second[0][1], "3")
        given = self.program(folder + "=10")[0]
        self.assertEqual(given[0][1], "10")
        bear = [next(float(k[4]) for k in m[1] if k[0] == "bear_old") for m in (first, given)]
        self.assertGreater(bear[0], bear[1])  # fewer blows at a higher level
        self.assertGreater(float(first[0][8]), float(given[0][8]))

    def test_the_shipped_caves(self):
        maps = {m[0][0]: m for m in self.program(*balance.arguments(balance.ORDER.read_text(), balance.shipped_maps()))}
        self.assertEqual(sorted(maps), balance.shipped_maps())
        with open(balance.ROOT / "content/tables/quests.tsv") as f:
            header, rows = read_tsv(f.read())
        whole = sum(int(r[header.index("experience")] or 0) for r in rows if r[0] != "four_proofs")
        proofs = next(int(r[header.index("experience")]) for r in rows if r[0] == "four_proofs")
        paid = sum(int(m[0][3]) for m in maps.values())
        self.assertGreater(paid, whole)  # each quest once, and the made share of the four proofs
        self.assertLessEqual(paid, whole + proofs)

    def test_bad_calls(self):
        self.program(code=2)
        self.program("bat-cave=zero", code=2)
        self.program("no-such-map", code=1)

    def test_the_order(self):
        self.assertEqual(balance.arguments("map\tlevel\nb\t\nc\t10\n", ["a", "b", "c"]), ["b", "c=10", "a"])
        _, rows = read_tsv(balance.ORDER.read_text())
        self.assertEqual(sorted(r[0] for r in rows), balance.shipped_maps())

    def test_the_layout(self):
        maps = balance.parse("map\tden\t2\t90\t0\t5\t0\t0\t3\t0.25\n"
                             "monster\tooze\t1\t30\t70\t0.0\t8.5\t0.0\thostile\nmonster\then\t4\t3\t1\t1.0\t9.0\t0.4\ttimid\n")
        text = "\n".join(balance.layout(maps))
        self.assertIn("25 %", text)
        self.assertIn("den, level 2 (4 more that do not attack)", text)
        self.assertRegex(text, r"ooze +1 +30 +70 +immune +8.5 +immune +hostile")
        self.assertNotIn("hen", text)
        self.assertIn("hen", "\n".join(balance.layout(maps, everyone=True)))

    def test_the_command(self):
        with contextlib.redirect_stdout(io.StringIO()) as out:
            self.assertEqual(balance.main(["bog-cave", "bat-cave"]), 0)
        lines = {line.split()[0]: line.split() for line in out.getvalue().splitlines()[:3]}
        self.assertEqual(sorted(lines), ["bat-cave", "bog-cave", "map"])
        self.assertEqual((lines["bog-cave"][2], lines["bat-cave"][2]), ("2490", "128"))


if __name__ == "__main__":
    unittest.main()
