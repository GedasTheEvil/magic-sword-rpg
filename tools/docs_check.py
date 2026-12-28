#!/usr/bin/env python3
"""Docs drift checks (plan docs-anchor-identifier-checks), run by `make check`.

* Anchors: every `(file.md#anchor)` and `(#anchor)` link must name a heading of its target, as GitHub slugs it.
* Identifiers: every backticked CamelCase, camelCase or UPPER_CASE word must still be in the code (src/, tools/,
  tests/unit/, the makefile), so a renamed or removed name does not live on in the docs.

    tools/docs_check.py [FILE.md ...]

Default files: docs/*.md, docs/design/*.md, readme.md, AGENTS.md. Plans are not checked (solved ones are history), nor
remodeling.md (history).
* Size (plan docs-design-split): a doc over MAX_BYTES is split by subject into a subfolder, as docs/design.md was; LONG_DOCS
  are read by grep or written by a tool, never read whole.
* Rows: no term of docs/glossary.md and no feature of docs/where-is-x.md twice.
* Scenario commands and fields (plan scenario-command-table): the tables COMMANDS and FIELDS of
  src/core/scenario_script.cpp and the ones of docs/testing.md (Commands, Fields) name the same.

Prints one line per problem and exits 1 if there is any.
"""

import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SKIPPED_DOCS = {"remodeling.md"}
DOC_FOLDERS = ["docs", "docs/design"]
MAX_BYTES = 60000
LONG_DOCS = {"glossary.md", "where-is-x.md", "release-notes.md"}
# Backticked words that are examples or outside names, not the code's: the code style's case names, the launcher
# scripts, a git setting, a pattern.
ALLOWED = {"CamelCase", "camelBack", "UPPER_CASE", "KEY_CHARS", "ignoreRevsFile", "xxxRect", "WAYLAND_DISPLAY"}
CODE_ROOTS = ["src", "tools", "tests/unit", "makefile"]
CODE_SUFFIXES = (".cpp", ".h", ".py", ".sh", ".txt", ".glsl", ".vert", ".frag")

LINK = re.compile(r"\]\(([^()\s]*?)#([^()\s]+)\)")
HEADING = re.compile(r"^(#{1,6})\s+(.*?)\s*#*\s*$")
SPAN = re.compile(r"`([^`]+)`")
WORD = re.compile(r"\b[A-Za-z_][A-Za-z0-9_]*\b")
IDENTIFIER = re.compile(
    r"[A-Z][A-Z0-9]*(?:_[A-Z0-9]+)+"  # UPPER_CASE
    r"|[a-z][a-z0-9]*[A-Z][A-Za-z0-9]*"  # camelCase
    r"|[A-Z][a-z0-9]+[A-Z][A-Za-z0-9]*"  # CamelCase
)


def default_docs(root=ROOT):
    docs = [f"{d}/{f}" for d in DOC_FOLDERS for f in sorted(os.listdir(os.path.join(root, d))) if f.endswith(".md")]
    return [d for d in docs if os.path.basename(d) not in SKIPPED_DOCS] + ["readme.md", "AGENTS.md"]


def prose_lines(path):
    """(line number, text) of the lines outside ``` blocks."""
    with open(path, encoding="utf-8") as f:
        fenced = False
        for n, line in enumerate(f, 1):
            if line.lstrip().startswith("```"):
                fenced = not fenced
                continue
            if not fenced:
                yield n, line


def slug(heading):
    """GitHub's anchor of a heading: lowercase, the markup and punctuation dropped, spaces to dashes."""
    text = re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", heading).lower()
    text = re.sub(r"[^\w\- ]", "", text)
    return text.replace(" ", "-")


ANCHORS = {}


def anchors(path):
    if path not in ANCHORS:
        found, seen = set(), {}
        for _, line in prose_lines(path):
            m = HEADING.match(line)
            if not m:
                continue
            s = slug(m.group(2))
            n = seen.get(s, 0)
            seen[s] = n + 1
            found.add(s if n == 0 else f"{s}-{n}")
        ANCHORS[path] = found
    return ANCHORS[path]


def check_anchors(path):
    problems = []
    for n, line in prose_lines(path):
        for target, anchor in LINK.findall(SPAN.sub("", line)):
            if target and not target.endswith(".md"):
                continue
            file = os.path.normpath(os.path.join(os.path.dirname(path), target)) if target else path
            if not os.path.exists(file):
                continue  # a missing file is plan.py links's to report
            if anchor not in anchors(file):
                problems.append(f"{path}:{n}: no heading for #{anchor} in {os.path.relpath(file, ROOT)}")
    return problems


def code_words():
    files = subprocess.run(
        ["git", "ls-files", "--", *CODE_ROOTS], cwd=ROOT, capture_output=True, text=True, check=True
    ).stdout.split()
    words = set()
    for f in files:
        if f == "makefile" or f.endswith(CODE_SUFFIXES):
            with open(os.path.join(ROOT, f), encoding="utf-8", errors="replace") as text:
                words.update(WORD.findall(text.read()))
    return words


def check_identifiers(path, words):
    problems = []
    for n, line in prose_lines(path):
        for span in SPAN.findall(line):
            for word in WORD.findall(span):
                if IDENTIFIER.fullmatch(word) and word not in words and word not in ALLOWED:
                    problems.append(f"{path}:{n}: `{word}` is not in the code (src/, tools/, tests/unit/, makefile)")
    return problems


def check_size(path, limit=MAX_BYTES):
    size = os.path.getsize(path)
    if size <= limit or os.path.basename(path) in LONG_DOCS:
        return []
    return [f"{path}: {size} bytes, over {limit}: split it by subject into a subfolder (as docs/design/), an index in its place"]


# The tables merged by union (.gitattributes, plan append-conflicts): two lanes that edit one row leave it twice.
ROW_KEYS = {"glossary.md": "term", "where-is-x.md": "feature"}
CELL = re.compile(r"(?<!\\)\|")


def check_rows(path):
    """A table row whose first cell (the glossary's term, where-is-x's feature) came before."""
    what = ROW_KEYS[os.path.basename(path)]
    problems, first = [], {}
    for n, line in prose_lines(path):
        if not line.startswith("|"):
            continue
        key = CELL.split(line)[1].strip().lower()
        if key == what or not key.strip("-: "):
            continue  # a header or its rule
        if key in first:
            problems.append(f"{path}:{n}: {what} \"{key}\" again (first on line {first[key]})")
        first.setdefault(key, n)
    return problems


SCENARIO_SOURCE = "src/core/scenario_script.cpp"
SCENARIO_DOC = "docs/testing.md"
# What a table row is in the code and under which heading its docs table stands.
SCENARIO_TABLES = [
    ("command", re.compile(r'\bCommandDef\{\s*Cmd::\w+,\s*"(\w+)"'), "Commands"),
    ("field", re.compile(r'\bFieldDef\{\s*Field::\w+,\s*"(\w+)"'), "Fields"),
]
ROW_NAME = re.compile(r"\|\s*`(\w+)")


def documented(path, heading):
    """{name: line} of the table rows under the heading, by the first word in backticks."""
    names, inside = {}, False
    for n, line in prose_lines(path):
        if m := HEADING.match(line):
            inside = m.group(2) == heading
        elif inside and (m := ROW_NAME.match(line)):
            names.setdefault(m.group(1), n)
    return names


def check_scenario_tables(source=SCENARIO_SOURCE, doc=SCENARIO_DOC):
    """A scenario command or field without its row in the docs, or a row of one the code does not have."""
    with open(source, encoding="utf-8") as f:
        code = f.read()
    problems = []
    for what, row, heading in SCENARIO_TABLES:
        names, rows = row.findall(code), documented(doc, heading)
        if not names:
            problems.append(f"{source}: no {what} row found (its table changed? SCENARIO_TABLES in tools/docs_check.py)")
            continue
        problems += [f"{doc}: no row for the scenario {what} `{n}` under {heading}" for n in names if n not in rows]
        problems += [f"{doc}:{at}: no scenario {what} `{n}` in {source}" for n, at in rows.items() if n not in names]
    return problems


def main(argv):
    os.chdir(ROOT)
    docs = argv or default_docs()
    words = code_words()
    problems = []
    for doc in docs:
        problems += check_anchors(doc) + check_identifiers(doc, words) + check_size(doc)
    for doc in argv or [f"docs/{name}" for name in ROW_KEYS]:
        if os.path.basename(doc) in ROW_KEYS:
            problems += check_rows(doc)
    if not argv:
        problems += check_scenario_tables()
    for p in problems:
        print(p)
    if problems:
        print(f"docs_check: {len(problems)} problem(s)")
        return 1
    print("docs_check: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
