#!/usr/bin/env python3
"""Counts what the checks and the rules cost agents, from the Claude Code transcripts (plan dev-friction-recheck).

    python3 -I tools/friction_report.py [--since YYYY-MM-DD] [--prompts FILE]

Reads the session transcripts of this project (main sessions and subagent threads) and prints counts only: check runs,
failures and run time, tidy checks that fired, fix loops, files read and edited, plan bookkeeping. --prompts writes the
user's typed prompts to FILE for a read by hand (keep that file out of the repo).
"""

import argparse
import collections
import json
import os
import re
import statistics
import sys
from datetime import datetime
from pathlib import Path

PROJECT = Path.home() / ".claude/projects/-home-gediminas-skucas-Apps-magic-sword-rpg"
REPO = "/home/gediminas.skucas/Apps/magic-sword-rpg/"

# Check commands, most specific first: a command counts as the first one it contains.
CHECKS = [
    ("make check", re.compile(r"\bmake\s+(-\S+\s+)*check\b")),
    ("make tidy", re.compile(r"\bmake\s+(-\S+\s+)*tidy(-all|-fix)?\b")),
    ("make format-check", re.compile(r"\bmake\s+(-\S+\s+)*format-check\b")),
    ("make test", re.compile(r"\bmake\s+(-\S+\s+)*test\b")),
    ("make unit", re.compile(r"\bmake\s+(-\S+\s+)*unit\b")),
    ("levelcheck", re.compile(r"bin/levelcheck\b")),
    ("make layers", re.compile(r"\bmake\s+(-\S+\s+)*layers\b")),
]
TIDY_WARNING = re.compile(r"^(\S+?):(\d+):\d+: (?:warning|error): .*\[([a-z0-9.,-]+)\]\s*$", re.M)
COMPILE_ERROR = re.compile(r"^\S+:\d+:\d+: error: (?!.*\[[a-z0-9.,-]+\]\s*$)", re.M)
FORMAT_FAIL = re.compile(r"not formatted|unstable", re.I)
# doctest's own summary, or tools/unit_shards.sh's ("test cases: 861, 2 failed").
UNIT_FAIL = re.compile(r"test cases:.*(?:\||,)\s*[1-9]\d* failed|^ERROR: |^=== unit shard ", re.M)
LEVEL_WARN = re.compile(r"^\S*lvl\S*:.*warning", re.M | re.I)
# A unit test's failure line in doctest output: the test file, then ERROR (an assertion) or FATAL ERROR (a crash).
UNIT_ASSERT = re.compile(r"^(?:\S*/)?(tests/unit/[\w./-]+\.cpp):\d+: (FATAL ERROR|ERROR):", re.M)
LINK_ERROR = re.compile(r"undefined reference to|ld returned \d+ exit status|collect2: error")
CRASH = re.compile(r"CRASHED|SIGSEGV|SIGABRT|Segmentation fault|Aborted \(core dumped\)|terminate called")
TIMEOUT = re.compile(r"Terminated|timed out|exit code 124|Command timed out", re.I)
UNIT_RAN = re.compile(r"\[doctest\] test cases:|^=== unit shard ", re.M)
PLAN_PART = re.compile(r"docs/plan(?!s)|plan\.py")
PLAN_LINK = re.compile(r"\]\(|\.(?:draft\.)?(?:opus|sonet)?\.?md\b|\.(?:bug|feature|tooling)\b")
# A hand-written wait loop (plan wait-job-tool): tools/hooks/no_wait_loops.sh blocks it, tools/job.sh replaces it.
WAIT_LOOP = re.compile(r"(?:^|[^\w])(?:until|while)\s.*;\s*do[\s;](?:.*[^\w])?sleep\s", re.S)
# A wait for a job, and what one that came back too early says (plan wait-in-background).
JOB_WAIT = re.compile(r"job\.sh\s+wait\b")
STILL_RUNNING = re.compile(r"^running: ", re.M)
MOVED_TO_BACKGROUND = "timeout and was moved to the background"
EDIT_TOOLS = {"Edit", "Write", "MultiEdit", "NotebookEdit"}


def rel(path):
    return path[len(REPO):] if path.startswith(REPO) else path


def text_of(content):
    if isinstance(content, str):
        return content
    if isinstance(content, list):
        return "\n".join(b.get("text", "") for b in content if isinstance(b, dict))
    return ""


def when(stamp):
    return datetime.fromisoformat(stamp.replace("Z", "+00:00"))


def check_of(command):
    for name, pattern in CHECKS:
        if pattern.search(command):
            return name
    return None


def bash_files(command):
    """Files a shell command writes: sed -i targets, git mv, file redirections (rough)."""
    out = []
    if re.search(r"\bsed\s+(-\S*\s+)*-i", command):
        out += re.findall(r"((?:src|docs|tests|tools|content)/\S+\.\w+)", command)
    for m in re.finditer(r"\bgit mv\s+(\S+)\s+(\S+)", command):
        out += [m.group(1), m.group(2)]
    return out


def plan_intent(command):
    """The intent and text of a shell command's first plan-related part (plan friction-intents), or None."""
    for part in re.split(r"&&|\|\||;|\n", command):
        part = part.strip()
        words = part.split()
        if not words or not PLAN_PART.search(part) or words[0] in ("cd", "git", "echo", "printf", "#"):
            continue
        m = re.search(r"plan\.py\s+([a-z][a-z-]*)\b(?![/.])", part)
        if m:
            return f"plan.py {m.group(1)}", part
        if "plan.py" in part:
            continue
        head = re.sub(r"^\S*/", "", words[0])
        if head == "sed" and re.search(r"\s-i", part):
            return "sed -i on a plan", part
        if head in ("mv", "cp", "rm"):
            return "mv/rm of a plan by hand", part
        if head in ("cat", "sed", "head", "tail", "less", "wc"):
            return "read a plan", part
        if head not in ("grep", "rg", "ls", "find", "egrep"):
            continue
        wanted = re.sub(r"grep\s+(-\S+\s+)*-v\s+\S+", "", part)  # a grep -v excludes, it does not search
        if not PLAN_PART.search(wanted):
            continue
        if re.search(r"Status", wanted):
            return "status-line grep", part
        if re.search(r"solved|wont-do", wanted):
            return "topic search in solved/, wont-do/", part
        if head != "ls" and PLAN_LINK.search(wanted) and re.search(r"\s-\w*[rlL]\b", wanted):
            return "link search", part
        return "search in drafts", part
    return None


def unit_failure(out):
    """The class of a failed unit run and the test files that failed, from its output (plan friction-intents)."""
    files = sorted({f for f, _ in UNIT_ASSERT.findall(out)})
    if LINK_ERROR.search(out) or (COMPILE_ERROR.search(out) and not UNIT_RAN.search(out)):
        return "compile/link error", files
    if CRASH.search(out) or any(kind == "FATAL ERROR" for _, kind in UNIT_ASSERT.findall(out)):
        return "crash", files
    if files:
        return "assertion", files
    if TIMEOUT.search(out):
        return "timeout", files
    return "other", files


STAGE_LOG = Path(os.environ.get("CHECK_LOG", REPO + ".git/check-stages.log"))
STAGES = ["build", "plan", "format", "tidy", "unit"]


def stage_report(since):
    """Prints the per-stage time of `make check` from the log tools/check_stages.sh writes (plan check-speed-stage-breakdown)."""
    rows = []
    if STAGE_LOG.exists():
        for line in STAGE_LOG.read_text().splitlines():
            parts = line.split()
            if len(parts) < 3 or parts[0][:10] < since:
                continue
            rows.append((parts[1], {k: float(v) for k, v in (p.split("=") for p in parts[2:] if "=" in p)}))
    print(f"\nmake check per stage ({STAGE_LOG}, {len(rows)} runs since {since})")
    if not rows:
        print("  no runs logged yet")
        return
    print(f"  failed: {sum(1 for r, _ in rows if r != 'ok')}")
    print("| Stage | Median s | p90 s | Mean s | Share of mean total |")
    print("|---|---|---|---|---|")
    mean_total = statistics.mean(v["total"] for _, v in rows)
    for key in STAGES + ["wait", "total"]:
        vals = sorted(v.get(key, 0) for _, v in rows)
        label = {"wait": "gate wait (job-s, inside the stages)", "total": "total"}.get(key, key)
        mean = statistics.mean(vals)
        print(f"| {label} | {statistics.median(vals):.0f} | {vals[int(len(vals) * 0.9)]:.0f} | {mean:.0f} "
              f"| {100 * mean / mean_total:.0f}% |")
    by_files = collections.defaultdict(list)
    for _, v in rows:
        by_files["0-2 files" if v["files"] <= 2 else "3-9 files" if v["files"] < 10 else "10+ files"].append(v)
    for name, vs in sorted(by_files.items()):
        print(f"  {name}: {len(vs)} runs, median total {statistics.median(v['total'] for v in vs):.0f} s, "
              f"tidy {statistics.median(v['tidy'] for v in vs):.0f} s ({statistics.median(v['tidied'] for v in vs):.0f} "
              f"sources), build {statistics.median(v['build'] for v in vs):.0f} s")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--since", default="2026-10-12")
    parser.add_argument("--prompts")
    args = parser.parse_args()
    since = datetime.fromisoformat(args.since + "T00:00:00+00:00")

    files = [p for p in PROJECT.rglob("*.jsonl") if datetime.fromtimestamp(p.stat().st_mtime).date() >= since.date()]
    runs = collections.defaultdict(lambda: {"n": 0, "fail": 0, "secs": [], "sessions": set()})
    tidy_fires = collections.Counter()  # check -> unique session:file:line
    tidy_sessions = collections.defaultdict(set)
    tidy_files = collections.Counter()
    compile_errors = 0
    loops = collections.defaultdict(list)  # check -> tool calls from a failed run to the next passing one
    edits = collections.Counter()
    edit_sessions = collections.Counter()
    read_only = collections.Counter()
    coedits = collections.Counter()
    tool_calls = 0
    bookkeeping = collections.Counter()
    intents = collections.Counter()
    intent_examples = collections.defaultdict(list)
    unit_classes = collections.Counter()
    unit_files = collections.Counter()
    unit_file_sessions = collections.defaultdict(set)  # test file -> sessions where it failed, not edited
    prompts = []
    wait_loops = collections.Counter()  # started, moved to the background (a foreground timeout)
    wait_loop_sessions = set()
    waits = collections.Counter()  # all, background, still running, not waited (the early 124)
    sessions = 0
    subagents = 0

    for path in files:
        pending = {}
        session_edits = set()
        session_reads = set()
        session_unit_fails = set()
        open_loop = {}  # check -> tool calls since it failed
        in_range = False
        for line in path.open():
            try:
                r = json.loads(line)
            except json.JSONDecodeError:
                continue
            stamp = r.get("timestamp")
            if not stamp or when(stamp) < since:
                continue
            in_range = True
            msg = r.get("message") or {}
            content = msg.get("content")
            if r.get("type") == "user" and r.get("origin", {}).get("kind") == "human" and not r.get("isMeta"):
                t = text_of(content).strip()
                if t and not t.startswith("<"):
                    prompts.append((stamp, path.stem[:8], t))
            if not isinstance(content, list):
                continue
            for b in content:
                if b.get("type") == "tool_use":
                    tool_calls += 1
                    for k in open_loop:
                        open_loop[k] += 1
                    name, inp = b.get("name"), b.get("input") or {}
                    pending[b["id"]] = (name, inp, when(stamp))
                    target = rel(inp.get("file_path", ""))
                    touched = []
                    if name in EDIT_TOOLS and target:
                        touched = [target]
                    elif name == "Bash":
                        touched = [rel(f) for f in bash_files(inp.get("command", ""))]
                        cmd = inp.get("command", "")
                        if WAIT_LOOP.search(cmd.split("<<")[0]):
                            wait_loops["loops"] += 1
                            wait_loop_sessions.add(path.stem)
                        if re.search(r"git mv \S*docs/plan", cmd):
                            bookkeeping["plan git mv"] += 1
                        found = plan_intent(cmd)
                        if found:
                            intent, part = found
                            intents[intent] += 1
                            if len(intent_examples[intent]) < 3:
                                intent_examples[intent].append(part[:110])
                    elif name == "Read" and target:
                        session_reads.add(target)
                    for t in touched:
                        edits[t] += 1
                        session_edits.add(t)
                        if t.startswith("docs/plan/"):
                            bookkeeping["plan file edits"] += 1
                        elif t == "docs/glossary.md":
                            bookkeeping["glossary edits"] += 1
                        elif t.startswith("tests/scenarios/"):
                            bookkeeping["scenario edits"] += 1
                        elif t.startswith("tests/unit/"):
                            bookkeeping["unit test edits"] += 1
                        elif t.startswith("docs/") or t == "AGENTS.md":
                            bookkeeping["other doc edits"] += 1
                        elif t.startswith("src/"):
                            bookkeeping["src edits"] += 1
                elif b.get("type") == "tool_result" and b.get("tool_use_id") in pending:
                    name, inp, start = pending.pop(b["tool_use_id"])
                    if name != "Bash":
                        continue
                    if JOB_WAIT.search(inp.get("command", "").split("<<")[0]):
                        waits["all"] += 1
                        if inp.get("run_in_background"):
                            waits["background"] += 1
                        elif STILL_RUNNING.search(text_of(b.get("content"))):
                            waits["running"] += 1
                            waits["early"] += "not waiting now" in text_of(b.get("content"))
                    if WAIT_LOOP.search(inp.get("command", "").split("<<")[0]) and not inp.get("run_in_background") \
                            and MOVED_TO_BACKGROUND in text_of(b.get("content")):
                        wait_loops["moved to the background"] += 1
                    check = check_of(inp.get("command", ""))
                    if not check:
                        continue
                    out = text_of(b.get("content"))
                    run = runs[check]
                    run["n"] += 1
                    run["sessions"].add(path.stem)
                    run["secs"].append((when(stamp) - start).total_seconds())
                    warns = TIDY_WARNING.findall(out)
                    failed = bool(b.get("is_error")) or bool(warns) or bool(COMPILE_ERROR.search(out)) \
                        or (check in ("make check", "make format-check") and FORMAT_FAIL.search(out) is not None) \
                        or bool(UNIT_FAIL.search(out)) or (check == "levelcheck" and LEVEL_WARN.search(out) is not None)
                    compile_errors += len(COMPILE_ERROR.findall(out))
                    for f, ln, names in set(warns):
                        for n in names.split(","):
                            key = (path.stem, f, ln, n)
                            if key not in tidy_sessions[n]:
                                tidy_sessions[n].add(key)
                                tidy_fires[n] += 1
                                tidy_files[rel(f)] += 1
                    if failed and check in ("make unit", "make check", "make test") and (
                            UNIT_FAIL.search(out) or (check == "make unit" and b.get("is_error"))):
                        cls, fails = unit_failure(out)
                        unit_classes[cls] += 1
                        for f in fails:
                            unit_files[f] += 1
                            session_unit_fails.add(f)
                    if failed:
                        run["fail"] += 1
                        open_loop.setdefault(check, 0)
                    elif check in open_loop:
                        loops[check].append(open_loop.pop(check))
        if not in_range:
            continue
        if "subagents" in path.parts:
            subagents += 1
        else:
            sessions += 1
        for f in session_edits:
            edit_sessions[f] += 1
        for f in session_unit_fails - session_edits:
            unit_file_sessions[f].add(path.stem)
        for f in session_reads - session_edits:
            read_only[f] += 1
        src = sorted(f for f in session_edits if f.startswith("src/"))
        for i, a in enumerate(src):
            for c in src[i + 1:]:
                coedits[(a, c)] += 1

    print(f"Since {args.since}: {sessions} sessions, {subagents} subagent threads, {tool_calls} tool calls\n")
    print("| Check | Runs (sessions) | Failed | Median s | p90 s | Total h | Fix loops: n, median calls |")
    print("|---|---|---|---|---|---|---|")
    for name, _ in CHECKS:
        r = runs.get(name)
        if not r:
            continue
        secs = sorted(r["secs"])
        p90 = secs[int(len(secs) * 0.9)] if secs else 0
        lp = loops.get(name, [])
        med = statistics.median(lp) if lp else 0
        print(f"| `{name}` | {r['n']} ({len(r['sessions'])}) | {r['fail']} | {statistics.median(secs):.0f} | {p90:.0f} "
              f"| {sum(secs) / 3600:.1f} | {len(lp)}, {med:.0f} |")
    stage_report(args.since)
    print(f"\nWait loops (until/while ... sleep): {wait_loops['loops']} in {len(wait_loop_sessions)} transcripts, "
          f"{wait_loops['moved to the background']} moved to the background by a foreground timeout")
    share = 100 * waits["running"] / waits["all"] if waits["all"] else 0
    print(f"Job waits (job.sh wait): {waits['all']}, {waits['background']} in the background, {waits['running']} came "
          f"back still running ({share:.0f}% of all; {waits['early']} of them at once, the job being a long one)")
    print(f"\nCompile errors seen in check output: {compile_errors}")
    print("\nTidy checks (unique session:file:line), sessions:")
    for n, c in tidy_fires.most_common(25):
        print(f"  {n}: {c} ({len({k[0] for k in tidy_sessions[n]})})")
    print("\nTidy fires by file:", ", ".join(f"{f} {c}" for f, c in tidy_files.most_common(10)))
    print("\nBookkeeping (tool calls):", dict(bookkeeping))
    print("\nPlan commands by intent (first plan-related part of a shell command):")
    for intent, c in intents.most_common():
        print(f"  {intent}: {c}")
        for ex in intent_examples[intent]:
            print(f"      {ex}")
    print("\nUnit test failures by class:", dict(unit_classes))
    print("Failing test files:", ", ".join(f"{f} {c}" for f, c in unit_files.most_common(10)))
    flaky = sorted((f for f, ss in unit_file_sessions.items() if len(ss) >= 3), key=lambda f: -len(unit_file_sessions[f]))
    print("Failed in 3+ sessions that did not edit it (flaky or slow?):",
          ", ".join(f"{f} {len(unit_file_sessions[f])}" for f in flaky) or "none")
    print("\nMost edited (sessions):", ", ".join(f"{f} {c}" for f, c in edit_sessions.most_common(15)))
    print("\nRead, not edited (sessions):", ", ".join(f"{f} {c}" for f, c in read_only.most_common(15)))
    print("\nCo-edited src pairs (sessions):", ", ".join(f"{a} + {b} {c}" for (a, b), c in coedits.most_common(10)))
    print(f"\nTyped user prompts: {len(prompts)}")
    if args.prompts:
        with open(args.prompts, "w") as out:
            for stamp, sid, t in sorted(prompts):
                out.write(f"=== {stamp[:16]} {sid}\n{t}\n\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
