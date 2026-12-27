"""Tests of tools/map/dungeon_gen.py (plan dungeon-draft): the example plan with every room shape and link kind passes
bin/mapcheck, and so does a dungeon with its exit to a region; edges and door lines; what cannot be built is refused with the
plan's line; it refuses to write over a map.

    python3 -I tools/map/dungeon_gen_test.py   (make check runs it, after the build)
"""

import contextlib
import io
import os
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dungeon_gen as gen  # noqa: E402
import region_gen  # noqa: E402
import render  # noqa: E402

EXAMPLE = os.path.join(render.REPO, "tools", "map", "dungeons", "eight_rooms.txt")
MAPCHECK = os.path.join(render.REPO, "bin", "mapcheck")
A = "room a 10,10 size 8x8 floor 0 ceil 4\n"
IN = "entrance in a north\n"


def example():
    with open(EXAMPLE) as f:
        return f.read()


def sectors(text):
    """{id: [points]} of a map's text."""
    out = {}
    for line in text.splitlines():
        words = line.split()
        if words[:1] == ["sector"]:
            out[words[1]] = [tuple(map(float, p.split(","))) for p in words[words.index("poly") + 1:]]
    return out


def edges(points):
    return list(zip(points, points[1:] + points[:1]))


class DungeonGenTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)

    def run_main(self, name, plan, *args):
        path = os.path.join(self.tmp.name, name + ".txt")
        with open(path, "w") as f:
            f.write(plan)
        out = os.path.join(self.tmp.name, name)
        with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()) as err:
            try:
                code = gen.main([name, path, "--out", out, *args])
            except SystemExit as e:
                code = e.code
        return out, code, err.getvalue()

    def mapcheck(self, *dirs):
        run = subprocess.run([MAPCHECK, *dirs], capture_output=True, text=True)
        self.assertEqual((run.returncode, run.stdout + run.stderr), (0, ""))

    def refused(self, plan, words):
        with self.assertRaises(gen.PlanError) as e:
            gen.generate("t", plan)
        self.assertIn(words, str(e.exception))

    def test_the_example_has_every_kind_and_passes_mapcheck(self):
        first = {line.split()[0] for line in example().splitlines() if line.strip()}
        self.assertLessEqual(set(gen.KINDS), first)
        for shape in gen.SHAPES[1:]:
            self.assertIn("shape " + shape, example())
        dirs = []
        for seed in range(3):  # other cave walls each
            out, code, err = self.run_main(f"draft{seed}", example(), "--seed", str(seed))
            self.assertEqual((code, err), (0, ""))
            dirs.append(out)
        self.mapcheck(*dirs)

    def test_an_exit_and_the_regions_door_back(self):
        region = os.path.join(self.tmp.name, "meadow")
        with contextlib.redirect_stdout(io.StringIO()):
            region_gen.main(["meadow", "--seed", "3", "--out", region, "--size", "64", "--flat", "64,64,20"])
        dirs = []
        for i, side in enumerate(gen.SIDES):
            out, code, err = self.run_main("hole_" + side, A + f"entrance mouth a {side} map meadow\n")
            self.assertEqual((code, err), (0, ""))
            dirs.append(out)
            with open(os.path.join(region, "region.map"), "a") as f:
                f.write(f"\ndoor {55 + 6 * i} 60 map hole_{side} entrance mouth\n")
        self.mapcheck(*dirs)

    def test_links_share_their_edges(self):
        made = sectors(gen.generate("t", example()))
        for chain in (["mouth", "mouth_hall", "hall"], ["hall", "hall_pool", "pool"],
                      ["pool"] + [f"pool_well_{i}" for i in range(1, 11)] + ["well"],
                      ["hall", "hall_guard_1", "hall_guard_door", "hall_guard_2", "guard"],
                      ["guard", "guard_cell_door", "guard_cell", "cell"],
                      ["well", "well_vault_1", "well_vault_2", "well_vault_3", "vault"]):
            for a, b in zip(chain, chain[1:]):
                back = {(q, p) for p, q in edges(made[b])}
                self.assertEqual(len(back & set(edges(made[a]))), 1, f"{a} {b}")

    def test_a_short_door_is_the_whole_way_and_its_walls_are_the_rooms(self):
        text = gen.generate("t", A + "room b 10,19 size 8x9 floor 0 ceil 4\ndoor a b key crypt_key\n"
                            "room c 19,19 size 9x4 floor 0 ceil 4\npassage b c\n" + IN)
        made = sectors(text)
        self.assertIn("mover a_b_door ceil 0 2.6 speed 2 trigger use key crypt_key\n", text)
        walls = [line.split() for line in text.splitlines() if line.startswith("wall ")]
        self.assertEqual([w[1] for w in walls], ["a", "b"])
        door = set(edges(made["a_b_door"]))
        for w in walls:  # numbered after b's later opening
            p, q = edges(made[w[1]])[int(w[2])]
            self.assertIn((q, p), door)

    def test_the_seed_moves_the_caves_only(self):
        one, two = (sectors(gen.generate("t", example(), s)) for s in (1, 2))
        self.assertEqual(one["hall"], two["hall"])
        self.assertEqual(one["well"], two["well"])
        self.assertNotEqual(one["den"], two["den"])
        self.assertEqual(gen.generate("t", example(), 1), gen.generate("t", example(), 1))

    def test_what_cannot_be_built_is_refused_with_its_line(self):
        b = "room b 10,30 size 8x8 floor {} ceil 8\n"
        self.refused(A + b.format(3) + "passage a b\n" + IN, "line 3: passage a b: the floors lie 3 m apart")
        self.refused(A + "room b 10,18.5 size 8x8 floor 3 ceil 8\nslope a b\n" + IN, "steeper than 30 degrees")
        self.refused(A + "room b 10,19 size 8x8 floor 3 ceil 8\nstairs a b\n" + IN, "no room for 9 steps")
        self.refused(A + b.format(0) + "slope a b\n" + IN, "level: a passage")
        self.refused(A + b.format(0) + "passage a b width 0.8\n" + IN, "at least 1 m wide")
        self.refused(A + b.format(0) + "passage a b at 13\n" + IN, "do not face each other")
        self.refused(A + "room b 12,12 size 8x8 floor 0 ceil 4\n" + IN, "b runs through a")
        self.refused(A + b.format(0) + "room c 10,20 size 4x4 floor 0 ceil 4\npassage a b\n" + IN, "a_b runs through c")
        self.refused(A + b.format(0) + "passage a b\npassage a b at 10.5\n" + IN, "too near each other")
        self.refused(A + "passage a b\n" + IN, "two rooms named above it")
        self.refused(A + "room b 10,30 size 8x8 floor 0\n" + IN, "no ceil")
        self.refused(A + "tunnel a b\n" + IN, "unknown word 'tunnel'")
        self.refused(A + "room a 40,40 size 4x4 floor 0 ceil 4\n" + IN, "room a again")
        self.refused(A, "no entrance")

    def test_rooms_over_one_another(self):
        gen.generate("t", A + "room over 10,10 size 6x6 floor 5 ceil 8\n" + IN)

    def test_it_does_not_write_over_a_map(self):
        out, code, _ = self.run_main("once", A + IN)
        self.assertEqual(code, 0)
        with open(os.path.join(out, "indoor.map")) as f:
            before = f.read()
        _, code, err = self.run_main("once", A + "entrance other a south\n")
        self.assertEqual(code, 2)
        self.assertIn("drafted once", err)
        with open(os.path.join(out, "indoor.map")) as f:
            self.assertEqual(f.read(), before)

    def test_a_plan_that_fails_writes_nothing(self):
        out, code, err = self.run_main("bad", A)
        self.assertEqual(code, 2)
        self.assertFalse(os.path.exists(out))


if __name__ == "__main__":
    unittest.main()
