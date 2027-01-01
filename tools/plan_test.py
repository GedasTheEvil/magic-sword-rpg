#!/usr/bin/env python3
"""Tests of tools/plan.py in a throwaway git repo (make check runs it): names, moves, solve, reject, verdict, lint,
release notes."""

import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

TOOL = Path(__file__).resolve().parent / "plan.py"
sys.path.insert(0, str(TOOL.parent))
import plan  # noqa: E402


def write(root, name, text):
    p = root / name
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text)


class Names(unittest.TestCase):
    def test_parse(self):
        self.assertEqual(plan.parse_name("a-b.draft.opus.md"), ("a-b", None, "opus"))
        self.assertEqual(plan.parse_name("a-b.bug.draft.sonet.md"), ("a-b", "bug", "sonet"))
        self.assertEqual(plan.parse_name("a-b.tooling.md"), ("a-b", "tooling", None))
        self.assertEqual(plan.parse_name("a-b.md"), ("a-b", None, None))
        self.assertIsNone(plan.parse_name("a-b.draft.md"))
        self.assertIsNone(plan.parse_name("BOARD.md"))
        # An optional category in front is no part of the slug.
        self.assertEqual(plan.parse_name("items.a-b.feature.draft.opus.md"), ("a-b", "feature", "opus"))
        self.assertEqual(plan.parse_name("items.a-b.bug.md"), ("a-b", "bug", None))
        self.assertEqual(plan.parse_name("items.a-b.md"), ("a-b", None, None))
        self.assertIsNone(plan.parse_name("x.items.a-b.bug.md"))

    def test_release_run_every_tenth_minor_version(self):  # plan release-run-speed
        for version, last, due in (
                ("0.63.0", "0.62.0", False), ("0.70.0", "0.69.0", True), ("0.71.0", "0.69.3", True),
                ("0.70.1", "0.70.0", False), ("0.79.0", "0.71.0", False), ("0.80.0", "0.70.0", True),
                ("1.0.0", "0.75.0", True), ("1.1.0", "1.0.0", False), ("0.1.0", None, True)):
            self.assertEqual(plan.release_run_due(version, last), due, (version, last))
        self.assertEqual(plan.next_release_run("0.63.0"), "0.70.0")
        self.assertEqual(plan.next_release_run("0.70.0"), "0.80.0")
        self.assertEqual(plan.next_release_run("1.0.0"), "1.10.0")

    def test_verdict(self):
        v = plan.parse_verdict("ok a\n✗ b: too slow; no b: no sound\n✓ c")
        self.assertEqual(v, {"a": (True, []), "b": (False, ["too slow", "no sound"]), "c": (True, [])})
        with self.assertRaises(ValueError):
            plan.parse_verdict("ok a; no a: bad")
        with self.assertRaises(ValueError):
            plan.parse_verdict("maybe a")


class PlayCheck(unittest.TestCase):
    def test_play_scripts_run_as_scenarios(self):
        d = Path(tempfile.mkdtemp())
        try:
            good, bad = d / "a.txt", d / "b.extra.txt"
            good.write_text("map test-region\n")
            bad.write_text("give 1 nosuch\n")
            seen = []

            def run(paths):
                seen.extend(paths)
                return ("== tmp/playcheck/a.playcheck.txt\nPASS 2/2\n"
                        "== tmp/playcheck/b.extra.playcheck.txt\n"
                        "tmp/playcheck/b.extra.playcheck.txt line 1: give 1 nosuch: no item 'nosuch'\n   exit 1\n")
            fails, warn = plan.play_check_failures([good, bad], run=run)
            self.assertIsNone(warn)
            self.assertEqual(seen, ["tmp/playcheck/a.playcheck.txt", "tmp/playcheck/b.extra.playcheck.txt"])
            self.assertEqual((plan.ROOT / seen[0]).read_text(), f"map test-region\nwait {plan.PLAY_CHECK_WAIT}\n")
            self.assertEqual(len(fails), 1)
            self.assertIn("b.extra.playcheck.txt line 1: give 1 nosuch: no item 'nosuch'", fails[0])
        finally:
            shutil.rmtree(d)


class Repo(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp())
        (self.root / "tools").mkdir()
        shutil.copy(TOOL, self.root / "tools/plan.py")
        write(self.root, "docs/plan/fix-x.bug.draft.opus.md",
              "# Fix x\n\nStatus: draft 2026-01-01, size S, needs nothing first.\n\n## Repro\n\n[s](../../tests/scenarios/fix_x.txt)\n")
        write(self.root, "docs/plan/feat-y.draft.sonet.md",
              "# Y\n\nStatus: draft 2026-01-02, size M, needs [fix-x](fix-x.bug.draft.opus.md) first.\n\n## Idea\n")
        write(self.root, "docs/plan/tool-z.tooling.draft.opus.md",
              "# Z\n\nStatus: draft 2026-01-03, size L, prio high, needs nothing first.\n\n## Plan\n")
        write(self.root, "docs/notes.md", "See [x](plan/fix-x.bug.draft.opus.md), `tests/scenarios/fix_x.txt`.\n")
        write(self.root, "src/x.cpp", "// X (plan fix-x)\n")
        write(self.root, "tests/unit/x_test.cpp", "// plan fix-x\n")
        write(self.root, "tests/scenarios/fix_x.txt", "# Plan fix-x: the picture\nscreenshot a\n")
        write(self.root, "tests/play/fix-x.txt", "# Plan fix-x\nlevel 1\n")
        write(self.root, "tests/play/fix-x.guard.txt", "# Plan fix-x, as the guard\nlevel 1\n")
        write(self.root, "content/levels/lvl1", "level\n")
        write(self.root, ".version", "1.2.3\n")
        self.git("init", "-q")
        self.git("-c", "user.name=t", "-c", "user.email=t@t", "add", ".")
        self.git("-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", "init")

    def tearDown(self):
        shutil.rmtree(self.root)

    def git(self, *args):
        return subprocess.run(["git", *args], cwd=self.root, check=True, capture_output=True, text=True).stdout

    def run_tool(self, *args, code=0):
        r = subprocess.run([sys.executable, "-I", str(self.root / "tools/plan.py"), *args], cwd=self.root,
                           capture_output=True, text=True)
        self.assertEqual(r.returncode, code, r.stdout + r.stderr)
        return r.stdout + r.stderr

    def read(self, name):
        return (self.root / name).read_text()

    def test_status_and_next(self):
        out = self.run_tool("status")
        self.assertIn("Bug drafts (1)", out)
        self.assertIn("needs fix-x", out)
        self.assertIn("(code names it already)", out)
        self.assertIn("Next: fix-x (bug", self.run_tool("next"))
        self.assertIn("Next: tool-z", self.run_tool("next", "--kind", "tooling"))
        self.assertIn("nothing ready", self.run_tool("next", "--size", "S", "--kind", "feature", code=1))

    def test_lint(self):
        self.run_tool("lint")
        write(self.root, "docs/plan/bad.draft.opus.md", "# Bad\n\nStatus: draft 2026-01-01.\n")
        write(self.root, "docs/plan/solved/old.draft.opus.md", "# Old\n\nStatus: solved.\n")
        out = self.run_tool("lint", code=1)
        self.assertIn("no size", out)
        self.assertIn("moved by hand", out)

    def test_implement_reject_verdict_solve(self):
        out = self.run_tool("move", "fix-x", "implemented", code=1)
        self.assertIn("Play-test", out)  # no checklist: refused
        with open(self.root / "docs/plan/fix-x.bug.draft.opus.md", "a") as f:
            f.write("\n## Play-test\n\n* Look at x.\n")
        write(self.root, "tests/scenarios/bare.txt", "# fix-x: x moves.\nmap m\n")  # its header without "plan"
        write(self.root, "tests/scenarios/other.txt", "# fix-x-more: y, as fix-x does.\nmap m\n")  # another plan's
        subprocess.run(["git", "add", "tests/scenarios"], cwd=self.root, check=True)
        self.run_tool("move", "fix-x", "implemented")
        self.assertIn("Status: implemented ", self.read("docs/plan/fix-x.bug.md"))
        self.assertNotIn("needs fix-x", self.run_tool("status"))  # implemented: no longer blocks feat-y
        self.assertIn("plan/fix-x.bug.md", self.read("docs/notes.md"))
        self.assertIn("bin/game --play tests/play/fix-x.txt", self.run_tool("playtest"))
        self.assertIn("bin/game --play tests/play/fix-x.guard.txt", self.run_tool("playtest"))  # an extra start
        self.run_tool("verdict", "no fix-x: still broken")
        self.assertIn("- [ ] still broken", self.read("docs/plan/fix-x.bug.md"))
        self.assertIn("Rework after a play-test (1)", self.run_tool("status"))
        self.run_tool("reject", "fix-x", "and slow")
        self.assertIn("### Round 2", self.read("docs/plan/fix-x.bug.md"))
        out = self.run_tool("verdict", "ok fix-x")
        self.assertIn("Commit message:", out)
        solved = self.read("docs/plan/solved/fix-x.bug.md")
        self.assertIn("Status: solved ", solved)
        self.assertIn("(play-tested by the user)", solved)
        self.assertTrue((self.root / "tests/scenarios/solved/fix_x.txt").exists())
        self.assertTrue((self.root / "tests/scenarios/solved/bare.txt").exists())
        self.assertTrue((self.root / "tests/scenarios/other.txt").exists())
        self.assertFalse((self.root / "tests/play/fix-x.txt").exists())
        self.assertFalse((self.root / "tests/play/fix-x.guard.txt").exists())
        self.assertIn("plan/solved/fix-x.bug.md", self.read("docs/notes.md"))
        self.assertIn("`tests/scenarios/solved/fix_x.txt`", self.read("docs/notes.md"))
        self.assertIn("(../../../tests/scenarios/solved/fix_x.txt)", solved)
        self.assertNotIn("needs fix-x", self.run_tool("status"))

    def test_version_bumped_on_implement_dev_dropped_on_solve(self):
        with open(self.root / "docs/plan/fix-x.bug.draft.opus.md", "a") as f:
            f.write("\n## Play-test\n\n* Look at x.\n")
        self.run_tool("move", "fix-x", "implemented")
        self.assertEqual(self.read(".version"), "1.2.4-dev\n")  # a bug implemented: SHAME + 1, waits
        self.run_tool("lint")
        out = self.run_tool("verdict", "ok fix-x")
        self.assertEqual(self.read(".version"), "1.2.4\n")  # a bug: SHAME + 1, nothing waits: no -dev
        self.assertIn("Version 1.2.4.", out)
        self.assertIn("git tag -a 1.2.4", out)
        self.assertIn("tools/release_scenarios.sh", out)  # plan solved-scenarios: no tag yet, so a run
        self.run_tool("lint")
        (self.root / ".version").write_text("1.2.4-dev\n")
        self.assertIn("no plan waits", self.run_tool("lint", code=1))

    def test_version_one_bump_per_cycle_kept_while_others_wait(self):
        self.implement_all()  # the bug (1.2.4-dev), then the feature (no kind): DEFAULT + 1 over it
        self.assertEqual(self.read(".version"), "1.3.0-dev\n")
        out = self.run_tool("solve", "feat-y", "--playtested")
        self.assertEqual(self.read(".version"), "1.3.0-dev\n")  # solving changes no number; fix-x still waits
        self.assertNotIn("git tag", out)
        self.assertNotIn("release_scenarios", out)
        out = self.run_tool("solve", "fix-x", "--playtested")
        self.assertEqual(self.read(".version"), "1.3.0\n")  # the last one: -dev dropped
        self.assertIn("git tag -a 1.3.0", out)

    def test_bumped_once_per_cycle(self):
        self.assertEqual(plan.bumped("1.10.0", {"bug"}), "1.10.1")
        self.assertEqual(plan.bumped("1.10.1-dev", {"feature"}), "1.11.0")
        self.assertEqual(plan.bumped("1.11.0-dev", {"feature"}), "1.11.0")
        self.assertEqual(plan.bumped("1.11.0-dev", {"bug"}), "1.11.0")
        self.assertEqual(plan.bumped("1.10.1-dev", {"bug"}), "1.10.1")
        self.assertEqual(plan.bumped("1.10.0", {"feature", "bug"}), "1.11.0")
        self.assertEqual(plan.bumped("1.10.0", {"tooling"}), "1.10.0")

    def test_merged_version_of_a_rebase_conflict(self):  # plan append-conflicts
        merged = plan.merged_version
        self.assertEqual(merged("1.10.0", "1.10.1-dev", "1.11.0-dev"), "1.11.0")  # the higher number
        self.assertEqual(merged("1.10.0", "1.11.0-dev", "1.10.1-dev"), "1.11.0")
        self.assertEqual(merged("1.9.0", "1.10.0-dev", "1.9.1-dev"), "1.10.0")  # by number, not by text
        self.assertEqual(merged("1.10.0", "1.11.0", "1.11.0-dev"), "1.12.0")  # main released it: a feature again
        self.assertEqual(merged("1.10.0", "1.10.1", "1.10.1-dev"), "1.10.2")  # and a bug
        self.assertEqual(merged("1.10.1-dev", "1.10.1", "1.11.0-dev"), "1.11.0")

    def implement_all(self):
        for slug, name in (("fix-x", "fix-x.bug.draft.opus.md"), ("feat-y", "feat-y.draft.sonet.md")):
            with open(self.root / "docs/plan" / name, "a") as f:
                f.write("\n## Play-test\n\n* Look.\n")
            write(self.root, f"tests/unit/{slug}_test.cpp", f"// plan {slug}\n")
            self.git("add", ".")
            self.run_tool("move", slug, "implemented", "--force")

    def test_release_notes_on_dev_drop_collect_every_bump(self):
        # plan release-notes: tag 1.2.3 is released (its section exists); tooling solved since is left out.
        write(self.root, "docs/release-notes.md", "# Release notes\n\n## 1.2.3 (2026-01-01)\n\nFeatures:\n\n* [Old](x)\n")
        self.git("add", ".")
        self.git("-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", "notes")
        self.git("tag", "1.2.3")
        self.run_tool("lint")
        self.run_tool("move", "tool-z", "implemented")
        self.implement_all()
        self.run_tool("solve", "feat-y", "--playtested")
        self.assertEqual(self.read(".version"), "1.3.0-dev\n")
        self.assertNotIn("## 1.3", self.read("docs/release-notes.md"))  # -dev stays: no section
        out = self.run_tool("verdict", "ok fix-x")
        self.assertIn("docs/release-notes.md: section 1.3.0", out)
        self.assertNotIn("release_scenarios", out)  # plan release-run-speed: 1.2.3 had its run
        self.assertIn("the next is for 1.10.0", out)
        notes = self.read("docs/release-notes.md")
        section = notes.split("## 1.3.0 (")[1]
        self.assertIn("Features:\n\n* `feat-y`: Y\n", section)
        self.assertIn("Bugs:\n\n* `fix-x`: Fix x\n", section)
        self.assertNotIn("tool-z", notes)
        self.run_tool("lint")  # 1.3.0 not tagged yet, but it is .version
        self.git("add", ".")
        self.git("-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", "1.3.0")
        self.git("tag", "1.3.0")
        self.run_tool("release-notes", "--rebuild")
        rebuilt = self.read("docs/release-notes.md")
        self.assertIn("## 1.3.0 (", rebuilt)
        self.assertIn("* `fix-x`: Fix x\n", rebuilt)
        self.assertNotIn("](", rebuilt)
        self.run_tool("lint")

    def test_release_notes_lint(self):
        self.run_tool("lint")  # no tag, no notes: nothing released yet
        self.git("tag", "1.2.3")
        self.assertIn("no section for 1.2.3", self.run_tool("lint", code=1))
        self.git("tag", "1.2.2")
        write(self.root, "docs/release-notes.md", "# R\n\n## 1.2.3 (2026-01-02)\n\n## 1.2.2 (2026-01-01)\n")
        self.assertIn("not in tag order", self.run_tool("lint", code=1))
        write(self.root, "docs/release-notes.md", "# R\n\n## 1.2.2 (2026-01-01)\n\n## 1.2.3 (2026-01-02)\n\n"
              "## 1.4.0 (2026-01-03)\n")
        self.assertIn("section 1.4.0 has no tag", self.run_tool("lint", code=1))
        self.git("tag", "0.0.9")  # before the first release: needs no section
        write(self.root, "docs/release-notes.md", "# R\n\n## 1.2.2 (2026-01-01)\n\n## 1.2.3 (2026-01-02)\n")
        self.run_tool("lint")
        write(self.root, "docs/release-notes.md", "# R\n\n## 1.2.2 (2026-01-01)\n\n## 1.2.3 (2026-01-02)\n\n"
              "* [Y](plan/solved/feat-y.md)\n")
        self.assertIn("links a plan", self.run_tool("lint", code=1))

    def test_tooling_goes_straight_to_solved(self):
        self.run_tool("move", "tool-z", "implemented")
        self.assertTrue((self.root / "docs/plan/solved/tool-z.tooling.md").exists())

    def test_kind_and_model(self):
        self.run_tool("move", "feat-y", "kind-bug")
        self.run_tool("move", "feat-y", "draft-opus")
        self.assertTrue((self.root / "docs/plan/feat-y.bug.draft.opus.md").exists())

    def test_category_prefix(self):
        """A plan renamed by hand to CATEGORY.SLUG...: listed, its links fixed, the category kept by a move."""
        self.git("mv", "docs/plan/fix-x.bug.draft.opus.md", "docs/plan/items.fix-x.bug.draft.opus.md")
        self.run_tool("links")
        self.assertIn("(plan/items.fix-x.bug.draft.opus.md)", self.read("docs/notes.md"))
        self.run_tool("lint")
        out = self.run_tool("status")
        self.assertRegex(out, r"items +fix-x ")
        self.assertIn("needs fix-x", out)
        self.run_tool("move", "fix-x", "implemented", "--force")
        self.assertTrue((self.root / "docs/plan/items.fix-x.bug.md").exists())
        self.run_tool("solve", "fix-x")
        self.assertTrue((self.root / "docs/plan/solved/items.fix-x.bug.md").exists())
        self.assertIn("(plan/solved/items.fix-x.bug.md)", self.read("docs/notes.md"))

    def test_set_category(self):
        args = ("--kind", "feature", "--model", "opus", "--size", "S", "Title")
        self.run_tool("new", "add-w", "--category", "items", *args)
        self.assertTrue((self.root / "docs/plan/items.add-w.feature.draft.opus.md").exists())
        self.run_tool("new", "add-v", "--category", "bug", *args, code=2)
        self.run_tool("new", "add-v", "--category", "a.b", *args, code=2)
        self.run_tool("move", "add-w", "category-map")  # not committed yet
        self.assertTrue((self.root / "docs/plan/map.add-w.feature.draft.opus.md").exists())
        self.run_tool("move", "fix-x", "category-items")
        self.assertIn("(plan/items.fix-x.bug.draft.opus.md)", self.read("docs/notes.md"))
        self.assertIn("Status: draft 2026-01-01", self.read("docs/plan/items.fix-x.bug.draft.opus.md"))
        self.run_tool("move", "fix-x", "category-Bad", code=1)
        self.run_tool("move", "fix-x", "category-none")
        self.assertIn("(plan/fix-x.bug.draft.opus.md)", self.read("docs/notes.md"))
        self.assertEqual(self.read(".version"), "1.2.3\n")
        self.run_tool("lint")

    def test_status_sorts_by_priority_category_name(self):
        for name, prio in (("a-none", ""), ("map.b-map", ""), ("items.d-item", ""), ("items.c-item", ""),
                           ("map.e-high", ", prio high")):
            write(self.root, f"docs/plan/{name}.feature.draft.opus.md",
                  f"# T\n\nStatus: draft 2026-01-01, size S{prio}, needs nothing first.\n")
        out = self.run_tool("status")
        order = [out.index(f" {s} ") for s in ("e-high", "c-item", "d-item", "b-map", "a-none")]
        self.assertEqual(order, sorted(order))

    def test_hold_and_needs(self):
        self.run_tool("hold", "tool-z", "waits for the user")
        self.assertIn("on hold", self.run_tool("status"))
        self.run_tool("unhold", "tool-z")
        self.assertNotIn("On hold", self.read("docs/plan/tool-z.tooling.draft.opus.md"))
        self.run_tool("needs", "tool-z", "fix-x")
        self.assertIn("needs [fix-x](fix-x.bug.draft.opus.md) first", self.read("docs/plan/tool-z.tooling.draft.opus.md"))
        self.run_tool("needs", "tool-z", "feat-y")
        self.assertIn("feat-y", self.run_tool("status").split("tool-z")[1].split("\n")[0])
        self.run_tool("unneed", "tool-z", "fix-x")
        self.run_tool("unneed", "tool-z", "feat-y")
        self.assertIn("needs nothing first", self.read("docs/plan/tool-z.tooling.draft.opus.md"))

    def test_new(self):
        self.run_tool("new", "add-w", "--kind", "feature", "--model", "sonet", "--size", "S", "Add", "w")
        text = self.read("docs/plan/add-w.feature.draft.sonet.md")
        self.assertTrue(text.startswith("# Add w\n"))
        self.assertIn("size S", text)
        self.assertIn("## Play-test", text)
        self.run_tool("lint")
        self.run_tool("new", "add-w", "--kind", "bug", "--model", "opus", "--size", "S", "Again", code=1)

    def test_move_rewrites_the_links_of_doc_subfolders(self):  # plan docs-design-split
        write(self.root, "docs/design/maps.md", "By [z](../plan/tool-z.tooling.draft.opus.md#plan).\n")
        self.run_tool("move", "tool-z", "implemented")
        self.assertEqual(self.read("docs/design/maps.md"), "By [z](../plan/solved/tool-z.tooling.md#plan).\n")

    def test_move_uncommitted_draft(self):
        self.run_tool("new", "tool-w", "--kind", "tooling", "--model", "opus", "--size", "S", "W")
        self.run_tool("move", "tool-w", "draft-sonet")
        self.run_tool("move", "tool-w", "implemented")
        self.assertIn("solved", self.read("docs/plan/solved/tool-w.tooling.md"))
        self.assertFalse((self.root / "docs/plan/tool-w.tooling.draft.opus.md").exists())

    def test_find(self):
        out = self.run_tool("find", "IDEA", "y")
        self.assertIn("draft feat-y: Y", out)
        self.assertNotIn("draft fix-x", self.run_tool("find", "needs", "first", "feat"))
        self.run_tool("move", "tool-z", "implemented")
        self.assertIn("solved tool-z: Z", self.run_tool("find", "prio high"))
        self.assertIn("no plan has", self.run_tool("find", "nowhere", code=1))

    def test_board(self):
        self.run_tool("board")
        self.assertIn("## Ready: bug (1)", self.read("docs/plan/BOARD.md"))
        self.run_tool("lint")


if __name__ == "__main__":
    unittest.main(verbosity=0)
