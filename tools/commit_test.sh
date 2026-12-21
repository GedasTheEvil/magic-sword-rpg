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
export COMMIT_CHECK=true COMMIT_PUSH_CHECK=true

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
COMMIT_PUSH_CHECK=false run 1 --push 'fifth'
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
COMMIT_CHECK=false COMMIT_PLAN_CHECK=true COMMIT_PUSH_CHECK=false run 0 --push 'plan' docs/plan/idea.feature.draft.opus.md
[ "$(git -C "$work/origin.git" rev-parse main)" = "$(git rev-parse HEAD)" ] || fail "new plan not pushed: $out"
git show --name-only --format= HEAD | grep -qx b.txt && fail "another task's staged file committed"
git diff --cached --quiet -- b.txt && fail "another task's staged file unstaged"
git reset -q b.txt
rm b.txt

# An edited plan, named or not: no check and no tidy-push either.
echo edit >docs/plan/idea.feature.draft.opus.md
COMMIT_CHECK=false COMMIT_PLAN_CHECK=true COMMIT_PUSH_CHECK=false run 0 --push 'plan edit' docs/plan/idea.feature.draft.opus.md
echo edit2 >docs/plan/idea.feature.draft.opus.md
COMMIT_CHECK=false COMMIT_PLAN_CHECK=true COMMIT_PUSH_CHECK=false run 0 --push 'plan edit, no path'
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

# Usage errors.
run 2
run 2 --bogus msg

if [ "$fails" != 0 ]; then
	echo "commit_test: $fails failed"
	exit 1
fi
echo "commit_test: OK"
