"""Tests of tools/map/house_looks.py (plan house-looks): the ids stand once and are decor rows, the shipped maps have no fault,
`assign` changes nothing but the ids and is the same every run.

    python3 -I tools/map/house_looks_test.py   (make check runs it)
"""

import contextlib
import copy
import io
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import house_looks as hl  # noqa: E402

LOG = "\n".join("decor log_house {} 100\ndoor {} 102.5 screen {}".format(20 * k, 20 * k, "old_mother" if k == 3 else "house") for k in range(10))
MAP = "region tiny\n" + LOG + "\ndecor granary 60 108 yaw 180\ndecor tree_oak 5 5 yaw 9"


class HouseLooks(unittest.TestCase):
    def test_the_ids_are_decor_rows_each_in_one_look(self):
        with open(os.path.join(hl.ROOT, "content", "tables", "decor.tsv"), encoding="utf-8") as f:
            rows = {line.split("\t")[0] for line in f}
        ids = [i for models in hl.HOUSES.values() for looks in models.values() for some in looks.values() for i in some]
        ids += [i for kinds in hl.OUTBUILDINGS.values() for pair in kinds.values() for i in pair]
        self.assertEqual(len(ids), len(set(ids)))
        self.assertEqual(set(ids) - rows, set())

    def test_the_shipped_maps_have_no_fault(self):
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            hl.report(hl.read())
        self.assertIn("\n0 faults", out.getvalue())

    def test_assign_swaps_the_ids_alone_the_same_every_run(self):
        first, second = {"tiny": MAP.split("\n")}, {"tiny": MAP.split("\n")}
        self.assertGreater(hl.assign(first), 0)
        hl.assign(second)
        self.assertEqual(first, second)
        again = copy.deepcopy(first)
        self.assertEqual(hl.assign(again), 0)
        for was, now in zip(MAP.split("\n"), first["tiny"]):
            if was.startswith("decor"):
                self.assertEqual(was.split()[2:], now.split()[2:])
            else:
                self.assertEqual(was, now)
        self.assertEqual(first["tiny"][-1], "decor tree_oak 5 5 yaw 9")
        looks = [hl.LOOK_OF[line.split()[1]][2] for line in first["tiny"] if line.startswith("decor log")]
        self.assertEqual([looks.count(look) for look in hl.SHARES], [4, 2, 2, 2])
        self.assertIn(looks[3], hl.OLD)  # the owner's
        self.assertEqual(first["tiny"][-2].split()[1], "granary")  # old as the house beside it


if __name__ == "__main__":
    unittest.main()
