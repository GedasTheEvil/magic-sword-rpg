#!/usr/bin/env bash
# Tests for tools/commit.sh; `make check` runs them, a second or two.
set -u
tool=$(realpath "$(dirname "$0")/commit.sh")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
fails=0

fail() {
	echo "FAIL: $*"
	fails=$((fails + 1))
}

# $1: the wanted exit code, then the commit.sh arguments. Output (stdout and stderr) in $out.
run() {
	local want=$1 code
	shift
	out=$("$tool" "$@" 2>&1)
	code=$?
	[ "$code" = "$want" ] || fail "commit.sh $* exited $code, want $want: $out"
}

git init -q --bare -b main "$work/origin.git"
repo=$work/repo
git init -q -b main "$repo"
cd "$repo" || exit 1
git config user.email t@t
git config user.name t
git remote add origin "$work/origin.git"
echo one >a.txt
git add . && git commit -q -m first && git push -q origin main
export COMMIT_CHECK=true PUSH_BUILD=true PUSH_TIDY=true PUSH_SCENARIOS=true

# Tracked changes only by default: a new file stays out; the trailer ends the message.
echo two >a.txt
echo draft >new.txt
run 0 --co-author 'Bot <b@b>' 'second'
[ "$(git log -1 --format=%B | sed '/^$/d' | tail -1)" = 'Co-Authored-By: Bot <b@b>' ] || fail "trailer: $(git log -1 --format=%B)"
git ls-files --error-unmatch new.txt >/dev/null 2>&1 && fail "untracked file committed without a path"

# Paths given: new files go in.
run 0 'third' new.txt
git ls-files --error-unmatch new.txt >/dev/null 2>&1 || fail "named new file not committed"

# Nothing to commit.
run 1 'empty'

# A failing check commits nothing.
echo three >a.txt
before=$(git rev-parse HEAD)
COMMIT_CHECK=false run 1 'bad'
[ "$(git rev-parse HEAD)" = "$before" ] || fail "commit despite a failed check"

# Push with a tag.
run 0 --push --tag 0.1.0 'fourth'
[ "$(git -C "$work/origin.git" rev-parse main)" = "$(git rev-parse HEAD)" ] || fail "main not pushed"
git -C "$work/origin.git" rev-parse -q --verify refs/tags/0.1.0 >/dev/null || fail "tag not pushed"

# A failing tidy-push keeps the commit, pushes nothing.
echo four >a.txt
PUSH_TIDY=false run 1 --push 'fifth'
[ "$(git -C "$work/origin.git" rev-parse main)" != "$(git rev-parse HEAD)" ] || fail "pushed despite a failed tidy-push"

# No push off main, nor from a worktree; neither commits.
git checkout -q -b task
echo five >a.txt
before=$(git rev-parse HEAD)
run 2 --push 'off main'
[ "$(git rev-parse HEAD)" = "$before" ] || fail "committed on a refused push"
git checkout -q -- a.txt
git worktree add -q "$work/wt" main # main is free: the repo is on task
cd "$work/wt" || exit 1
echo six >a.txt
run 2 --push 'worktree'
[[ $out == *worktree* ]] || fail "worktree refusal: $out"
cd "$repo" || exit 1

# Plans only: no check and no tidy-push, even when both would fail; another task's staged file stays out.
git worktree remove --force "$work/wt"
git checkout -q main
git push -q origin main
mkdir -p docs/plan
echo plan >docs/plan/idea.feature.draft.opus.md
echo other >b.txt
git add b.txt
COMMIT_CHECK=false COMMIT_PLAN_CHECK=true PUSH_TIDY=false PUSH_SCENARIOS=false run 0 --push 'plan' docs/plan/idea.feature.draft.opus.md
[ "$(git -C "$work/origin.git" rev-parse main)" = "$(git rev-parse HEAD)" ] || fail "new plan not pushed: $out"
git show --name-only --format= HEAD | grep -qx b.txt && fail "another task's staged file committed"
git diff --cached --quiet -- b.txt && fail "another task's staged file unstaged"
git reset -q b.txt
rm b.txt

# An edited plan, named or not: no check and no tidy-push either.
echo edit >docs/plan/idea.feature.draft.opus.md
COMMIT_CHECK=false COMMIT_PLAN_CHECK=true PUSH_TIDY=false PUSH_SCENARIOS=false run 0 --push 'plan edit' docs/plan/idea.feature.draft.opus.md
echo edit2 >docs/plan/idea.feature.draft.opus.md
COMMIT_CHECK=false COMMIT_PLAN_CHECK=true PUSH_TIDY=false PUSH_SCENARIOS=false run 0 --push 'plan edit, no path'
[ "$(git -C "$work/origin.git" rev-parse main)" = "$(git rev-parse HEAD)" ] || fail "plan edit not pushed: $out"

# A plan renamed by git mv (plan.py move), both names given: committed as a rename.
git mv docs/plan/idea.feature.draft.opus.md docs/plan/idea.tooling.draft.opus.md
COMMIT_CHECK=false COMMIT_PLAN_CHECK=true run 0 'plan move' docs/plan/idea.feature.draft.opus.md docs/plan/idea.tooling.draft.opus.md
git cat-file -e HEAD:docs/plan/idea.tooling.draft.opus.md 2>/dev/null || fail "moved plan not committed: $out"
git cat-file -e HEAD:docs/plan/idea.feature.draft.opus.md 2>/dev/null && fail "old plan name still committed: $out"
git mv docs/plan/idea.tooling.draft.opus.md docs/plan/idea.feature.draft.opus.md
git commit -q -m back

# A failing plan check: nothing committed.
echo edit3 >docs/plan/idea.feature.draft.opus.md
COMMIT_PLAN_CHECK=false run 1 'bad plan' docs/plan/idea.feature.draft.opus.md
git checkout -q -- docs/plan/idea.feature.draft.opus.md

# A plan with another file: checked as any change.
echo edit4 >docs/plan/idea.feature.draft.opus.md
echo two >a.txt
COMMIT_CHECK=false COMMIT_PLAN_CHECK=true run 1 'plan and code' docs/plan/idea.feature.draft.opus.md a.txt
git checkout -q -- docs/plan/idea.feature.draft.opus.md a.txt
git reset -q

# The kept scenarios before a push (plan scenarios-before-push): a failing one refuses it, a plans-only push runs none,
# a pass is remembered by the tree.
git push -q origin main
runs=$work/runs
: >"$runs"
export PUSH_SCENARIOS="echo run >>$runs"
echo docs >readme.md
git add readme.md && git commit -q -m docs
echo more >>readme.md
run 0 --push 'no game files'
[ ! -s "$runs" ] || fail "scenarios ran for a push without game files"

mkdir -p src
echo code >src/a.cpp
git add src && git commit -q -m code
echo plan2 >docs/plan/idea.feature.draft.opus.md
PUSH_SCENARIOS="echo '== tests/scenarios/bad.txt'; echo '   exit 1'; false" COMMIT_PLAN_CHECK=true \
	run 1 --push 'plan over unpushed code' docs/plan/idea.feature.draft.opus.md
[[ $out == *'failed: tests/scenarios/bad.txt'* ]] || fail "failed scenario not named: $out"
[ "$(git -C "$work/origin.git" rev-parse main)" != "$(git rev-parse HEAD)" ] || fail "pushed despite a failed scenario"

# Passing, then the push itself fails: the next push of the same tree runs none.
git remote set-url origin "$work/gone.git"
echo code2 >src/a.cpp
run 1 --push 'code2'
[ "$(wc -l <"$runs")" = 1 ] || fail "scenarios not run: $out"
git remote set-url origin "$work/origin.git"
git commit -q --allow-empty -m same-tree
PUSH_SCENARIOS="echo run >>$runs" "$(dirname "$tool")/push_check.sh" >/dev/null 2>&1 || fail "push_check failed"
[ "$(wc -l <"$runs")" = 1 ] || fail "scenarios ran twice on one tree"

# A new plan over a tree that passed: none again. Other new files: again.
check=$(dirname "$tool")/push_check.sh
echo late >docs/plan/late.bug.draft.opus.md
git add docs/plan && git commit -q -m 'late plan'
PUSH_SCENARIOS="echo run >>$runs" "$check" >/dev/null 2>&1 || fail "push_check failed over a new plan"
[ "$(wc -l <"$runs")" = 1 ] || fail "scenarios ran again for a new plan"

# main moves during the check: a plan goes along, code refuses the push, and so does a main that lost the checked commit.
PUSH_TIDY='echo x >docs/plan/during.bug.draft.opus.md; git add docs/plan; git commit -q -m during' "$check" >/dev/null 2>&1 ||
	fail "refused for a plan that came meanwhile"
PUSH_TIDY='echo code3 >src/a.cpp; git commit -q -m during src' "$check" >/dev/null 2>&1 &&
	fail "passed though code came meanwhile"
"$check" >/dev/null 2>&1 || fail "push_check failed on code3"
PUSH_TIDY='git reset -q --hard HEAD~1' "$check" >/dev/null 2>&1 && fail "passed though main went back"

# Plans only ahead: no scenario.
git push -q origin main
echo plan3 >docs/plan/idea.feature.draft.opus.md
COMMIT_PLAN_CHECK=true PUSH_SCENARIOS=false PUSH_TIDY=false run 0 --push 'plan only' docs/plan/idea.feature.draft.opus.md
export PUSH_SCENARIOS=true

# Usage errors.
run 2
run 2 --bogus msg

if [ "$fails" != 0 ]; then
	echo "commit_test: $fails failed"
	exit 1
fi
echo "commit_test: OK"
