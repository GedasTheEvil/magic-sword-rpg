"""Tests of tools/fight_sim.py and bin/fightsim (plan fight-sim): the fights of a small map, a try repeated, the party of a
play script, bad calls, the shares of the seeds, the layout. No test holds a win rate: balance is the user's.

    python3 -I tools/fight_sim_test.py   (make check runs it, after the build)
"""

import contextlib
import io
import os
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fight_sim  # noqa: E402

MAP = """indoor den
textures floor_slabs ceiling_rough wall_stone
entrance south 5 0 9
sector room floor 0 ceil 4 poly 0,0 10,0 10,10 0,10
monster bat 3 0 3 count 2 radius 1 id bats
monster rat 8 0 8
"""
STRONG = """map den
class 1 fighter 10
skill 1 sword normal 4
wear 1 sword
wait 1
"""


class FightSimTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.folder = os.path.join(tmp.name, "den")
        os.makedirs(self.folder)
        self.write("den/indoor.map", MAP)

    def write(self, name, text):
        path = os.path.join(os.path.dirname(self.folder), name)
        with open(path, "w") as f:
            f.write(text)
        return path

    def program(self, *args, code=0):
        run = subprocess.run([fight_sim.PROGRAM, *args], capture_output=True, text=True)
        self.assertEqual(run.returncode, code, run.stderr)
        return run.stdout if code == 0 else run.stderr

    def test_a_small_map_is_fought_to_an_end(self):
        data = fight_sim.parse(self.program(self.folder, "--level", "10", "--seeds", "3", "--first", "4"))
        self.assertEqual([m[2] for m in data["members"]], ["10"] * 4)
        [[name, _, count, what]] = data["fights"]
        self.assertEqual((name, count, what), ("bats", "2", "2 bat"))
        self.assertEqual([t["seed"] for t in data["tries"]], [4, 5, 6])
        for t in data["tries"]:
            self.assertEqual((t["end"], len(t["rounds"])), ("won", 1))  # two bats against level 10: no balance in it
            self.assertGreater(t["rounds"][0]["seconds"], 0)

    def test_the_same_seed_gives_the_same_result(self):
        both = self.program("bat-cave", "--level", "3", "--seeds", "2")
        self.assertEqual(both, self.program("bat-cave", "--level", "3", "--seeds", "2"))
        second = fight_sim.parse(self.program("bat-cave", "--level", "3", "--first", "2"))["tries"]
        self.assertEqual(second, fight_sim.parse(both)["tries"][1:])  # whatever was played before it

    def test_the_shipped_maps_have_fights(self):
        for name in fight_sim.indoor_maps():
            with self.subTest(name):
                data = fight_sim.parse(self.program(name, "--seeds", "0"))
                self.assertTrue(data["fights"])
                self.assertEqual(data["left"], [])
                ways = [int(f[1]) for f in data["fights"]]
                self.assertEqual(ways, sorted(ways))

    def test_one_fight_rested_has_no_rest(self):
        text = self.program("vilkakalnis-mine", "--level", "1", "--fights", "old_face", "--rested")
        [t] = fight_sim.parse(text)["tries"]
        self.assertEqual([(r["fight"], r["rests"]) for r in t["rounds"]], [("old_face", 0)])

    def test_a_scripts_party_and_its_skill_points(self):
        script = self.write("strong.txt", STRONG)
        members = fight_sim.parse(self.program(self.folder, "--play", script, "--seeds", "0"))["members"]
        self.assertEqual(members[0][1:3], ["fighter", "10"])
        self.assertEqual(members[0][6:], ["9", "46"])  # sword 1 to 4: 2 + 3 + 4
        script = self.write("strong.txt", STRONG.replace("normal 4", "normal 12"))
        members = fight_sim.parse(self.program(self.folder, "--play", script, "--seeds", "0"))["members"]
        self.assertEqual(members[0][6:], ["77", "46"])
        text = "\n".join(fight_sim.party_lines(members, True))
        self.assertIn("WARNING: Darius's skills cost 77 points, level 10 gives 46", text)
        self.assertEqual(text.count("WARNING"), 1)

    def test_bad_calls(self):
        self.program(code=2)
        self.program("bat-cave", "--seeds", "x", code=2)
        self.assertIn("outdoor", self.program("pagirys", code=1))
        self.assertIn("there are: bats", self.program(self.folder, "--fights", "wolves", code=1))
        script = self.write("wrong.txt", "wear 1 no_such_thing\nwait 1\n")
        self.assertIn("line 1", self.program(self.folder, "--play", script, code=1))

    def test_the_shares_of_the_seeds(self):
        self.assertEqual(fight_sim.chunks(5, 10, 4), [(5, 3), (8, 3), (11, 2), (13, 2)])
        self.assertEqual(fight_sim.chunks(1, 2, 4), [(1, 1), (2, 1)])

    def test_the_layout(self):
        data = fight_sim.parse(
            "member\tAna\tfighter\t4\t60\t0\t20\t15\t15\nfight\thall\t24\t2\t2 bandit\nfight\tden\t46\t1\t1 bandit\n"
            "left\tattic\t3 bat\n"
            "try\t1\twon\t1\nround\t1\thall\t0\t0.500\t1\t30\nround\t1\tden\t1\t0.800\t0\t10\n"
            "try\t2\tlost\t0\nround\t2\thall\t0\t0.700\t0\t50\nround\t2\tden\t2\t0.000\t4\t90\n")
        lines = fight_sim.layout(data)
        text = "\n".join(lines)
        self.assertIn("NOT PLAYED: attic (3 bat)", text)
        self.assertIn("2 tries: 1 won, 1 lost, 0 unfinished (50 % won)", text)
        self.assertIn("the most: 1: 1\n", text)
        self.assertRegex(text, r"hall +24 +2 +0 +0 +60 % +0.00 +40 +2 bandit")
        self.assertRegex(text, r"den +46 +2 +1 +0 +80 % +1.50 +10 +1 bandit")
        self.assertIn("seed 2: lost\n  hall: health 70 %, 0 down, 0 rests, 50 s",
                      "\n".join(fight_sim.layout(data, verbose=True)))

    def test_a_map_of_peaceful_ones_has_no_fight(self):
        self.write("den/indoor.map", MAP.replace("monster bat", "monster rat"))
        data = fight_sim.parse(self.program(self.folder))
        self.assertIn("no fight on this map", fight_sim.layout(data))

    def test_the_command(self):
        # An open load gate of its own: no wait behind the other lanes' jobs.
        gate = {"GATE_DIR": os.path.dirname(self.folder), "GATE_SAMPLE_S": "0.01", "JOBS": "4", "RESERVE_CORES": "0",
                "MIN_FREE_MB": "0", "MIN_SWAP_FREE_MB": "0"}
        with mock.patch.dict(os.environ, gate), contextlib.redirect_stdout(io.StringIO()) as out:
            self.assertEqual(fight_sim.main([self.folder, "--level", "10", "--seeds", "3", "--jobs", "2"]), 0)
        self.assertIn("seeds 1 to 3", out.getvalue())
        self.assertIn("3 tries: ", out.getvalue())


if __name__ == "__main__":
    unittest.main()
