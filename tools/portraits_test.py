"""Tests of tools/portraits.py's sex table (plan portrait-sex-name): python3 -I tools/portraits_test.py"""

import os
import re
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import portraits  # noqa: E402


class SexTableTest(unittest.TestCase):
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
            for text in (
                "portrait\tsex\n" + "".join(f"{n}\tmale\n" for n in range(7)),  # a row short
                "portrait\tsex\n" + "".join(f"{n}\tboth\n" for n in range(8)),  # a bad sex
                "portrait\tsex\n" + "0\tmale\n" * 8,  # a portrait twice
            ):
                with open(path, "w", encoding="utf-8") as f:
                    f.write(text)
                with self.assertRaises(ValueError):
                    portraits.read_sex_table(path)


if __name__ == "__main__":
    unittest.main()
