"""Tests of tools/docs_check.py: the scenario rule (plan scenario-command-table), the files and their size (plan
docs-design-split). python3 -I tools/docs_check_test.py"""

import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import docs_check  # noqa: E402

CODE = """constexpr std::array FIELDS = {
	FieldDef{Field::X, "x", false, false, "the party's x"},
	FieldDef{
		Field::MonsterX,
		"monster_x",
		false, false, "wrapped by the format"
	},
};
constexpr std::array COMMANDS = {
	CommandDef{Cmd::Map, "map", "NAME|DIR", true, false, parseWord},
	CommandDef{Cmd::Go, "go", "X Z", false, true, parseGo},
};
"""
DOC = """### Commands

| Command | Meaning |
|---|---|
| `map NAME\\|DIR` | Setup. The map. |
| `go X Z` | There. |
| `go door ID` | A second row of one command. |

### Go

| `other` | a table under another heading |

### Fields

| Field | Meaning |
|---|---|
| `x` | its x |
| `monster_x` | the monster's |
"""


class ScenarioTablesTest(unittest.TestCase):
    def check(self, code=CODE, doc=DOC):
        with tempfile.TemporaryDirectory() as tmp:
            source, page = os.path.join(tmp, "script.cpp"), os.path.join(tmp, "testing.md")
            for path, text in ((source, code), (page, doc)):
                with open(path, "w", encoding="utf-8") as f:
                    f.write(text)
            return [p.replace(tmp + os.sep, "") for p in docs_check.check_scenario_tables(source, page)]

    def test_the_same_names_pass(self):
        self.assertEqual(self.check(), [])

    def test_a_command_or_field_without_its_row(self):
        doc = DOC.replace("| `map NAME\\|DIR` | Setup. The map. |\n", "").replace("| `monster_x` | the monster's |\n", "")
        self.assertEqual(self.check(doc=doc), [
            "testing.md: no row for the scenario command `map` under Commands",
            "testing.md: no row for the scenario field `monster_x` under Fields",
        ])

    def test_a_row_the_code_does_not_have(self):
        doc = DOC.replace("| `x` | its x |", "| `x` | its x |\n| `speed` | gone |")
        self.assertEqual(self.check(doc=doc), ["testing.md:18: no scenario field `speed` in script.cpp"])

    def test_a_command_is_not_a_field(self):
        doc = DOC.replace("| `x` | its x |\n", "").replace("| `go X Z`", "| `x` | here |\n| `go X Z`")
        self.assertEqual(self.check(doc=doc), [
            "testing.md:6: no scenario command `x` in script.cpp",
            "testing.md: no row for the scenario field `x` under Fields",
        ])

    def test_a_table_the_rule_no_longer_finds(self):
        problems = self.check(code=CODE.replace("CommandDef{", "Row{"))
        self.assertEqual(len(problems), 1)
        self.assertIn("no command row found", problems[0])


class FilesTest(unittest.TestCase):
    def test_the_design_folder_and_the_glossary_are_checked(self):
        with tempfile.TemporaryDirectory() as tmp:
            os.makedirs(os.path.join(tmp, "docs/design"))
            for f in ["glossary.md", "remodeling.md", "shot.png", "design/maps.md"]:
                open(os.path.join(tmp, "docs", f), "w", encoding="utf-8").close()
            self.assertEqual(docs_check.default_docs(tmp),
                             ["docs/glossary.md", "docs/design/maps.md", "readme.md", "AGENTS.md"])

    def test_a_doc_too_long(self):
        with tempfile.TemporaryDirectory() as tmp:
            for name, size, bad in [("a.md", 100, False), ("b.md", 101, True), ("glossary.md", 101, False)]:
                path = os.path.join(tmp, name)
                with open(path, "w", encoding="utf-8") as f:
                    f.write("x" * size)
                self.assertEqual(bool(docs_check.check_size(path, limit=100)), bad, name)


if __name__ == "__main__":
    unittest.main(verbosity=0)
