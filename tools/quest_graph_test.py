"""Tests of tools/quest_graph.py (plan quest-graph): python3 -I tools/quest_graph_test.py"""

import contextlib
import io
import os
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import quest_graph  # noqa: E402

COLUMNS = ["id", "giver", "to", "title", "goal", "experience", "item", "needs", "promote", "with", "gives", "during", "path"]
QUESTS = [
    {"id": "call", "title": "Call", "goal": "bring letter 1", "to": "duke"},
    {"id": "errand", "giver": "duke", "title": "Errand", "goal": "bring answer 1", "needs": "call", "item": "deed"},
    {"id": "carry", "giver": "duke", "title": "Carry", "goal": "bring pot 1 amber 1", "item": "answer",
     "with": "errand", "gives": "seal"},
    {"id": "favour", "giver": "chief", "title": "Favour", "goal": "bring coal 1", "item": "pot", "during": "carry",
     "gives": "coal"},
    {"id": "proofs", "giver": "chief", "title": "Proofs", "experience": "400", "promote": "mage", "path": "pagan",
     "goal": "pieces fire ember 1 amber 1 | air later | herbs colours 5 | stone rock 1 bell 1 idol 1"},
]
FILES = {
    "tables/npcs.tsv": "id\tbuilding\nduke\that_hall\nchief\t\n",
    "tables/classes.tsv": "id\ttier\nbase\t1\nmage\t2\ncleric\t2\nmagus\t3\n",
    "tables/items/quest.tsv": "id\n" + "\n".join(["letter", "answer", "deed", "pot", "coal", "ember", "rock",
                                                  "bell", "idol", "amber", "seal"]) + "\n",
    "tables/shops.tsv": "id\tstock\nshop\tamber 2\n",
    "maps/regions/north/region.map": "door 1 2 screen hat_hall yaw 0\nwalker chief 3 4 # walker duke\n"
                                     "item ember 1 2 # item idol\nchest a 1 2 holds rock\nchest b 1 2 key seal holds rock\n",
    "maps/test/test-x/region.map": "item idol 1 2\n",
    "talk/a/duke.txt": "needs item:letter\n",
}


class QuestGraphTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        rows = ["\t".join(q.get(c, "") for c in COLUMNS) for q in QUESTS]
        files = dict(FILES, **{"tables/quests.tsv": "\n".join(["\t".join(COLUMNS), *rows]) + "\n"})
        for name, text in files.items():
            path = self.root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text, encoding="utf-8")

    def output(self, *args):
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            self.assertEqual(quest_graph.main(["--content", str(self.root), *args]), 0)
        return out.getvalue()

    def test_edges_of_every_kind(self):
        content = quest_graph.Content(self.root)
        self.assertEqual(quest_graph.edges(content.quests), {
            ("call", "errand"): ["needs"],
            ("carry", "errand"): ["item answer"],
            ("errand", "carry"): ["with"],
            ("favour", "carry"): ["item pot"],
            ("carry", "favour"): ["during"],
        })

    def test_notes_one_of_each_dead_end(self):
        self.assertEqual(quest_graph.notes(quest_graph.Content(self.root)), [
            "errand: gives deed, which nothing uses",
            "proofs: asks for bell, which no quest, map or shop gives",
            "proofs: asks for idol, which no quest, map or shop gives",
            "proofs: piece air is later",
            "class cleric: no quest promotes to it",
        ])

    def test_tree_shows_each_quest_once_with_where_its_people_are(self):
        out = self.output()
        for quest in QUESTS:
            self.assertEqual(out.count(f"{quest['id']}: {quest['title']}\n"), 1, quest["id"])
        self.assertIn("    [needs] errand: Errand\n      giver: duke (north)\n", out)
        self.assertIn("[item answer] errand (above)", out)
        self.assertIn("giver: chief (north)", out)
        self.assertIn("reward: 400 xp, promote mage, path pagan", out)

    def test_dot_has_the_edges(self):
        out = self.output("--dot")
        self.assertTrue(out.startswith("digraph quests {"))
        self.assertIn('"errand" -> "carry" [label="with"];', out)
        self.assertNotIn("Notes", out)


if __name__ == "__main__":
    unittest.main()
