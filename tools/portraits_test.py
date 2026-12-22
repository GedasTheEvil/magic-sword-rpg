"""Tests of tools/portraits.py's sex table (plan portrait-sex-name) and looks (plan living-portraits): python3 -I tools/portraits_test.py"""

import os
import re
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import portraits  # noqa: E402


class SexTableTest(unittest.TestCase):
    def test_peoples_follow_the_bodies(self):
        # plan baltic-faces: the table's people is the body's (doll_body.MACROS, read as text: no Blender here)
        with open(os.path.join(os.path.dirname(portraits.__file__), "blender", "models", "doll_body.py"),
                  encoding="utf-8") as f:
            src = f.read()
        bodies = src[src.index("\nMACROS = ["):src.index("\nVARIETY")]
        said = re.findall(r"dict\((?:people=\"(\w+)\")?", bodies)
        self.assertEqual(len(said), len(portraits.FACES))
        self.assertEqual(said, [people for _, people in portraits.read_table()])

    def test_faces_follow_the_table(self):
        sexes = portraits.read_sex_table()
        self.assertEqual(len(sexes), len(portraits.FACES))
        for face, sex in zip(portraits.FACES, sexes):
            self.assertEqual(face["female"], sex == "female")

    def test_table_agrees_with_the_faces_described(self):
        # Each face's comment in FACES says "a young woman" or "a man": the table must say the same.
        with open(portraits.__file__, encoding="utf-8") as f:
            src = f.read()
        said = re.findall(r"dict\(  # (\d+): an? ([^,]*)", src)
        self.assertEqual(len(said), len(portraits.FACES))
        sexes = portraits.read_sex_table()
        for n, what in said:
            self.assertEqual("woman" in what or "girl" in what, sexes[int(n)] == "female", f"face {n}: {what}")

    def test_bad_tables_refused(self):
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, "portraits.tsv")
            k = len(portraits.FACES)
            head = "portrait\tsex\tpeople\n"
            for text in (
                head + "".join(f"{n}\tmale\t\n" for n in range(k - 1)),  # a row short
                head + "".join(f"{n}\tboth\t\n" for n in range(k)),  # a bad sex
                head + "0\tmale\t\n" * k,  # a portrait twice
                head + "".join(f"{n}\tmale\tfrisian\n" for n in range(k)),  # an unknown people
                "portrait\tsex\n" + "".join(f"{n}\tmale\n" for n in range(k)),  # no people column
            ):
                with open(path, "w", encoding="utf-8") as f:
                    f.write(text)
                with self.assertRaises(ValueError):
                    portraits.read_sex_table(path)


class LooksTest(unittest.TestCase):
    ROOT = portraits.ROOT

    def read(self, *path):
        with open(os.path.join(self.ROOT, *path), encoding="utf-8") as f:
            return f.read()

    def test_the_game_and_blender_name_the_same_looks(self):
        header = self.read("src", "rules", "portrait.h")

        def names(array):
            return re.findall(r'"(\w+)"', re.search(array + r"[^=]*=\s*\{([^}]*)\}", header).group(1))

        self.assertEqual(names("EXPRESSION_NAMES"), portraits.EXPRESSIONS)
        self.assertEqual(names("IDLE_FRAME_NAMES"), ["neutral", *portraits.IDLE])
        bust = self.read("tools", "blender", "models", "portrait_bust.py")
        idle = bust[bust.index("\nIDLE = {"):bust.index("\nDIST")]
        self.assertEqual(re.findall(r'^    "(\w+)":', idle, re.M), portraits.IDLE)

    def test_every_portrait_has_every_look(self):
        missing = [f"{n}/{look}" for n in range(len(portraits.FACES)) for look in portraits.EXPRESSIONS + portraits.IDLE
                   if not os.path.exists(os.path.join(portraits.OUT, str(n), look + ".png"))]
        self.assertEqual(missing, [])


if __name__ == "__main__":
    unittest.main()
