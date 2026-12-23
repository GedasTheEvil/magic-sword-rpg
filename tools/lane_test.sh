#!/usr/bin/env bash
# Tests for tools/lane.sh on a scratch repo; `make check` runs them, some seconds.
set -u
tool=$(realpath "$(dirname "$0")/lane.sh")
work=$(realpath "$(mktemp -d)")
trap 'rm -rf "$work"' EXIT
fails=0

fail() {
	echo "FAIL: $*"
	fails=$((fails + 1))
}

# $1: the wanted exit code, then the lane.sh arguments. Output (stdout and stderr) in $out.
run() {
	local want=$1 code
	shift
	out=$("$tool" "$@" 2>&1)
	code=$?
	[ "$code" = "$want" ] || fail "lane.sh $* exited $code, want $want: $out"
}
has() { [[ $out == *"$1"* ]] || fail "$2: $out"; }
main_at() { [ "$(git rev-parse main)" = "$1" ] || fail "$2: main moved"; }

export JOB_DIR=$work/jobs LANE_BUILD=true LANE_CHECK=true PUSH_BUILD=true PUSH_TIDY=true PUSH_SCENARIOS=true
export LANE_SCENARIOS="printf '%s\n' >>$work/ran"
git init -q --bare -b main "$work/origin.git"
repo=$work/repo
git init -q -b main "$repo"
cd "$repo" || exit 1
git config user.email t@t
git config user.name t
git remote add origin "$work/origin.git"
mkdir -p tests/scenarios
echo one >a.txt
echo old >tests/scenarios/old.txt
git add . && git commit -q -m first && git push -q origin main

# A clean finish: rebased on a main that moved, its own scenario and the named one run, worktree and branch gone.
run 0 list
has 'no lanes' 'empty list'
run 0 start one
lane=$work/msr-one
echo new >"$lane/tests/scenarios/new.txt"
git -C "$lane" add . && git -C "$lane" commit -q -m 'lane one'
echo b >b.txt
git add b.txt && git commit -q -m 'main moves'
run 0 list
has '1 ahead  clean' 'list'
run 0 finish one tests/scenarios/old.txt
[ "$(git log --format=%s | tr '\n' ,)" = 'lane one,main moves,first,' ] || fail "history: $(git log --format=%s)"
[ "$(tr '\n' , <"$work/ran")" = 'tests/scenarios/new.txt,tests/scenarios/old.txt,' ] || fail "scenarios: $(cat "$work/ran")"
[ ! -e "$lane" ] || fail "worktree kept"
git rev-parse -q --verify refs/heads/one >/dev/null && fail "branch kept"
[ "$(git -C "$work/origin.git" rev-parse main)" != "$(git rev-parse main)" ] || fail "finish pushed"

# A dirty worktree (a new file too) is refused and kept.
run 0 start two
lane=$work/msr-two
echo two >"$lane/a.txt"
before=$(git rev-parse main)
run 1 finish two
has 'a.txt' 'dirty refusal'
run 0 list
has 'dirty' 'dirty in the list'
[ "$(cat "$lane/a.txt")" = two ] || fail "dirty change lost"
git -C "$lane" commit -q -am 'lane two'
echo x >"$lane/untracked.txt"
run 1 finish two
rm "$lane/untracked.txt"

# Ignored files that only live in the lane are not dropped.
mkdir -p "$lane/docs/plan/screenshots"
echo docs/plan/screenshots/ >>.git/info/exclude
echo png >"$lane/docs/plan/screenshots/s.png"
run 1 finish two
has 's.png' 'ignored files'
rm -r "$lane/docs"

# A failing build, check or scenario leaves main untouched, and the lane.
LANE_BUILD=false run 1 finish two
LANE_CHECK='echo broken; false' run 1 finish two
has 'broken' "the check's log"
LANE_SCENARIOS=false run 1 finish two tests/scenarios/old.txt
has 'scenarios' 'failed scenario'
# So does a check that changed a file.
LANE_CHECK='echo formatted >b.txt' run 1 finish two
has 'b.txt' 'changed by the check'
git -C "$lane" checkout -q b.txt
main_at "$before" 'after failures'
[ -d "$lane" ] || fail "lane gone after a failure"

# Main's own uncommitted change to a file the lane touches: refused, untouched. Names that sort differently by locale
# and by byte: comm must not complain or miss one.
echo mine >a.txt
echo x >.a
echo x >B.txt
run 1 finish two
[[ $out != *comm:* ]] || fail "sort order: $out"
rm .a B.txt
has 'main folder' 'main dirty refusal'
[ "$(cat a.txt)" = mine ] || fail "main folder's change lost"
main_at "$before" 'dirty main'

# A conflict stops with the files listed; finish again stops while it is open, goes on once it is resolved.
git commit -q -am 'main changes a'
before=$(git rev-parse main)
run 1 finish two
has 'a.txt' 'conflict'
run 1 finish two
has 'still in conflict' 'open conflict'
git -C "$lane" add a.txt
run 1 finish two
has 'markers' 'markers left'
main_at "$before" 'conflict'
echo both >"$lane/a.txt"
git -C "$lane" add a.txt
echo later >d.txt
git add d.txt && git commit -q -m 'main moves during the conflict'
run 0 finish two
[ "$(cat a.txt)" = both ] || fail "resolved file not on main: $(cat a.txt)"
[ ! -e "$lane" ] || fail "worktree kept after the conflict"

# A failed build in the main folder keeps the lane; finish again ends it.
run 0 start three
lane=$work/msr-three
echo c >"$lane/c.txt"
git -C "$lane" add . && git -C "$lane" commit -q -m 'lane three'
# shellcheck disable=SC2016 # expanded by the build's bash
LANE_BUILD='[ "$(basename "$PWD")" != repo ]' run 1 finish three
[ -d "$lane" ] || fail "lane gone after a failed main build"
run 0 finish three
[ ! -e "$lane" ] || fail "lane three kept"

# A lane of plans only: the plan checks, no build, no make check (as tools/commit.sh); any other file: all of it.
run 0 start plans
lane=$work/msr-plans
mkdir -p "$lane/docs/plan/solved"
echo plan >"$lane/docs/plan/x.bug.md"
echo plan >"$lane/docs/plan/solved/y.bug.md"
git -C "$lane" add . && git -C "$lane" commit -q -m 'plans'
before=$(git rev-parse main)
LANE_BUILD=false LANE_CHECK=false LANE_PLAN_CHECK='echo badplan; false' run 1 finish plans
has 'badplan' 'a failing plan check'
LANE_BUILD=false LANE_PLAN_CHECK=true run 1 finish plans tests/scenarios/old.txt
has 'build failed' 'plans with a named scenario'
main_at "$before" 'a failed plan lane'
LANE_BUILD=false LANE_CHECK=false LANE_PLAN_CHECK=true run 0 finish plans
has 'plans only' 'plans only'
[ "$(cat docs/plan/solved/y.bug.md)" = plan ] || fail "plans not merged"
[ ! -e "$lane" ] || fail "plan lane kept"
run 0 start mixed
lane=$work/msr-mixed
git -C "$lane" mv c.txt docs/plan/c.md && git -C "$lane" commit -q -m 'a file moved into the plans'
LANE_CHECK=false LANE_PLAN_CHECK=true run 1 finish mixed
has 'failed in' 'a move from outside the plans'
git -C "$lane" mv docs/plan/c.md c.txt && echo png >"$lane/docs/plan/p.png"
git -C "$lane" add . && git -C "$lane" commit -q -m 'a picture beside the plans'
LANE_CHECK=false LANE_PLAN_CHECK=true run 1 finish mixed
has 'failed in' 'a picture beside the plans'
run 0 finish mixed

# Refused: from inside the lane, a second finish at a time, a job still running there.
run 0 start four
lane=$work/msr-four
cd "$lane" || exit 1
run 2 finish four
"$(dirname "$tool")/job.sh" start busy -- sleep 30 >/dev/null
cd "$repo" || exit 1
run 1 finish four
has 'busy' 'running job'
"$(dirname "$tool")/job.sh" stop busy >/dev/null
exec 8>.git/lane.lock
flock -n 8
PUSH_TIDY=false "$tool" push >"$work/queued" 2>&1 8>&- &
queued=$!
sleep 1
kill -0 "$queued" 2>/dev/null || fail "a push did not wait for the lock"
grep -q 'waiting in line' "$work/queued" || fail "a waiting push says nothing"
grep -q 'push check' "$work/queued" && fail "a waiting push went on without the lock"
exec 8>&-
wait "$queued" && fail "the queued push passed a failing check"
grep -q 'push check failed' "$work/queued" || fail "the queued push did not go on after the lock was free"

# Push: only after its check, with a tag.
PUSH_TIDY=false run 1 push
[ "$(git -C "$work/origin.git" rev-parse main)" != "$(git rev-parse main)" ] || fail "pushed despite a failed check"
run 1 push 9.9.9
git tag -a 0.1.0 -m 0.1.0
run 0 push 0.1.0
[ "$(git -C "$work/origin.git" rev-parse main)" = "$(git rev-parse main)" ] || fail "main not pushed"
git -C "$work/origin.git" rev-parse -q --verify refs/tags/0.1.0 >/dev/null || fail "tag not pushed"
git -C "$work/origin.git" rev-parse -q --verify refs/heads/four >/dev/null && fail "task branch pushed"

# Usage errors.
run 2
run 2 start
run 2 start main
run 2 start ../x
run 1 finish nosuch

if [ "$fails" != 0 ]; then
	echo "lane_test: $fails failed"
	exit 1
fi
echo "lane_test: OK"
