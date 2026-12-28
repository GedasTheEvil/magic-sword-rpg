#!/usr/bin/env python3
"""PreToolUse hook on Edit, Write and Blender code (.claude/settings.json, plan doc-hint-hook): before an agent's first
change to a file kind with its own doc (UI, save code, maps, data tables, models), points it to that doc.

Ported from dungeon-crawl, where agents read these docs in only a third to half of the threads that changed such files.
The hook blocks (exit 2) the first such change in a thread, unless the thread has read the doc already (a tool call
naming it: Read, sed, grep). The next try passes, read or not: it asks once per doc and thread, never more.
Reads the hook's JSON on stdin; state in tmp/doc-hints/ (one file per thread: the docs it was pointed to).
"""

import json
import os
import re
import sys
from pathlib import Path

# (path pattern, doc, what to read in it). The first match wins.
RULES = [
    (r"(^|/)tests/play/[^/]+\.txt$", "docs/testing.md", "\"Play by hand\" and docs/plans.md#implemented"),
    (r"(^|/)src/(render/ui|game/([^/]*_)?screens?\.|game/[^/]*_page\.)[^/]*$", "docs/ui.md", "the parts the screen uses (canvas, colours, fonts, tooltip)"),
    (r"(^|/)src/.*save[^/]*\.(cpp|h)$", "docs/development.md", "\"Save games\""),
    (r"(^|/)content/maps/", "docs/design/maps.md", "the kind of map you change (region or indoor), chests, traps"),
    (r"(^|/)tools/blender/models/", "docs/modeling.md", "the steps, tools and format conventions"),
]
BLENDER_TOOL = re.compile(r"^mcp__blender__execute_blender_code")


def rule_for(tool, tool_input):
    if BLENDER_TOOL.match(tool or ""):
        return next(r for r in RULES if r[1] == "docs/modeling.md")
    path = tool_input.get("file_path") or tool_input.get("notebook_path") or ""
    return next((r for r in RULES if re.search(r[0], path)), None)


def transcript_of(event):
    """The thread's own transcript: a subagent's is <session>/subagents/agent-<id>.jsonl beside the main one."""
    if event.get("agent_transcript_path"):
        return Path(event["agent_transcript_path"])
    main = Path(event.get("transcript_path") or "")
    agent = event.get("agent_id")
    if agent and main.name:
        return main.with_suffix("") / "subagents" / f"agent-{agent}.jsonl"
    return main


def read_already(transcript, doc):
    """A tool call of this thread named the doc (Read, sed, grep, where.py rows link it too)."""
    try:
        with open(transcript, errors="ignore") as f:
            for line in f:
                if doc in line and '"tool_use"' in line:
                    for block in json.loads(line).get("message", {}).get("content", []):
                        if isinstance(block, dict) and block.get("type") == "tool_use" and doc in json.dumps(
                                block.get("input", {})):
                            return True
    except (OSError, ValueError):
        pass
    return False


def main():
    try:
        event = json.load(sys.stdin)
    except ValueError:
        return 0
    rule = rule_for(event.get("tool_name"), event.get("tool_input") or {})
    if not rule:
        return 0
    _, doc, what = rule
    root = Path(os.environ.get("CLAUDE_PROJECT_DIR") or event.get("cwd") or ".")
    thread = re.sub(r"[^\w.-]", "_", f"{event.get('session_id', 'none')}-{event.get('agent_id') or 'main'}")
    state = root / "tmp/doc-hints" / thread
    asked = set(state.read_text().split()) if state.exists() else set()
    if doc in asked or read_already(transcript_of(event), doc):
        return 0
    state.parent.mkdir(parents=True, exist_ok=True)
    state.write_text("\n".join(sorted(asked | {doc})) + "\n")
    print(f"Paused once (doc-hint hook): before the first change of this kind, read {doc}: {what}. "
          "Then make the change again; the hook will not ask again in this thread.", file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main())
