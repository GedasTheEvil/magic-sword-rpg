#!/usr/bin/env python3
"""Tests of tools/hooks/doc_hints.py (plan doc-hint-hook); make check runs them."""

import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HOOK = Path(__file__).resolve().parent / "doc_hints.py"


def tool_use(name, inp):
    return json.dumps({"type": "assistant", "message": {"content": [{"type": "tool_use", "name": name, "input": inp}]}})


class DocHints(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp())
        self.transcript = self.root / "s1.jsonl"
        self.transcript.write_text(json.dumps({"type": "user", "message": {"content": "see docs/ui.md"}}) + "\n")

    def run_hook(self, tool, inp, session="s1", agent=None):
        event = {"session_id": session, "transcript_path": str(self.transcript), "tool_name": tool,
                 "tool_input": inp, "cwd": str(self.root)}
        if agent:
            event["agent_id"] = agent
        p = subprocess.run([sys.executable, "-I", str(HOOK)], input=json.dumps(event), capture_output=True, text=True,
                           env={**os.environ, "CLAUDE_PROJECT_DIR": str(self.root)})
        return p.returncode, p.stderr

    def test_asks_once_per_doc(self):
        code, err = self.run_hook("Edit", {"file_path": str(self.root / "src/render/ui_draw.cpp")})
        self.assertEqual(code, 2)
        self.assertIn("docs/ui.md", err)
        self.assertEqual(self.run_hook("Edit", {"file_path": str(self.root / "src/game/shop_page.cpp")})[0], 0)
        code, err = self.run_hook("Write", {"file_path": "/x/tests/play/a-plan.txt"})
        self.assertEqual(code, 2)
        self.assertIn("docs/testing.md", err)

    def test_maps_point_to_their_own_file(self):
        code, err = self.run_hook("Edit", {"file_path": "/r/content/maps/regions/pagirys/region.map"})
        self.assertEqual(code, 2)
        self.assertIn("docs/design/maps.md", err)

    def test_read_already(self):
        with open(self.transcript, "a") as f:
            f.write(tool_use("Bash", {"command": "sed -n 269,291p docs/development.md"}) + "\n")
        self.assertEqual(self.run_hook("Edit", {"file_path": "/r/src/sim/dungeon/dungeon_save.cpp"})[0], 0)
        self.assertEqual(self.run_hook("Edit", {"file_path": "/r/content/maps/town.map"})[0], 2)

    def test_mention_outside_a_tool_call_is_no_read(self):
        self.assertEqual(self.run_hook("Edit", {"file_path": "/r/src/game/rest_screen.cpp"})[0], 2)

    def test_subagent_has_its_own_thread(self):
        sub = self.root / "s1/subagents/agent-a1.jsonl"
        sub.parent.mkdir(parents=True)
        sub.write_text(tool_use("Read", {"file_path": "/r/docs/modeling.md"}) + "\n")
        self.assertEqual(self.run_hook("mcp__blender__execute_blender_code", {"code": "x"}, agent="a1")[0], 0)
        self.assertEqual(self.run_hook("mcp__blender__execute_blender_code", {"code": "x"})[0], 2)
        self.assertEqual(self.run_hook("Edit", {"file_path": "/r/src/game/rest_screen.cpp"}, agent="a2")[0], 2)

    def test_other_files_pass(self):
        for path in ["/r/src/sim/monster.cpp", "/r/src/render/sky.cpp", "/r/docs/ui.md", "/r/tests/unit/save_test.cpp", "/r/tests/play/README.md"]:
            self.assertEqual(self.run_hook("Edit", {"file_path": path})[0], 0, path)
        self.assertEqual(self.run_hook("Bash", {"command": "echo hi > src/game/screen.h"})[0], 0)

    def test_bad_input_passes(self):
        p = subprocess.run([sys.executable, "-I", str(HOOK)], input="not json", capture_output=True, text=True)
        self.assertEqual(p.returncode, 0)


if __name__ == "__main__":
    unittest.main()
