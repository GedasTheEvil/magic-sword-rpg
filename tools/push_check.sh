#!/usr/bin/env bash
# What a push of main must pass, shared by tools/commit.sh --push and tools/lane.sh push (plan
# scenarios-before-push): make tidy-push and, beside it, the kept scenarios (tests/scenarios/*.txt). Run from the
# folder that pushes; it pushes nothing itself.
#
#   tools/push_check.sh
#
# * Every commit not yet on origin/main only touches docs/plan/ .md files: nothing runs.
# * None of them touches src/, content/, media/ or tests/scenarios/: make tidy-push only, no scenario.
# * A scenario pass is remembered by the pushed tree (push-scenarios.pass in the git common folder), so it does not run
#   twice; not when those folders held uncommitted or untracked files, as that is not the tree that ran. A tree that
#   differs from a remembered one in docs/plan/ .md files only counts as passed too.
# * main moved during the check: fine when the new commits only touch docs/plan/ .md files, else push again.
# Exits 0 when the push may go, 1 when not. PUSH_BUILD, PUSH_TIDY and PUSH_SCENARIOS override make, make tidy-push and
# tools/run_scenarios.sh (tests).
set -u

fail() {
	echo "push_check.sh: $*" >&2
	exit 1
}
say() { echo "push_check.sh: $*"; }
# plans_only A B: every path that differs between the two commits or trees is a docs/plan/ .md file.
plans_only() {
	local changed p
	changed=$(git diff --name-only --no-renames "$1" "$2") || return 1
	while IFS= read -r p; do
		[[ -z $p || $p == docs/plan/*.md ]] || return 1
	done <<<"$changed"
}
# The scenarios passed on this tree, or on one that only had other plans.
passed_before() {
	local t
	[ -f "$passed_file" ] || return 1
	while IFS= read -r t; do
		git cat-file -e "$t^{tree}" 2>/dev/null && plans_only "$t" "$tree" && return 0
	done < <(tail -n 20 "$passed_file")
	return 1
}

top=$(git rev-parse --show-toplevel 2>/dev/null) || fail "not in a git folder"
cd "$top" || fail "cannot enter $top"
passed_file=$(git rev-parse --git-common-dir)/push-scenarios.pass
head=$(git rev-parse HEAD) || fail "no commit"
tree=$(git rev-parse 'HEAD^{tree}')
GAME_PATHS=(src content media tests/scenarios)

only_plans=0 scenarios=1
if git rev-parse -q --verify origin/main >/dev/null; then
	plans_only origin/main HEAD && only_plans=1
	git diff --quiet --no-renames origin/main HEAD -- "${GAME_PATHS[@]}" && scenarios=0
fi
if [ "$only_plans" = 1 ]; then
	say "plans only: no tidy-push, no scenarios"
	exit 0
fi
if [ "$scenarios" = 1 ] && passed_before; then
	say "the scenarios passed on this tree before: not run again"
	scenarios=0
fi

out=$(mktemp)
trap 'rm -f "$out"' EXIT
if [ "$scenarios" = 1 ]; then
	# The games run the built binary: build what is about to be pushed.
	say "${PUSH_BUILD:-make}"
	bash -c "${PUSH_BUILD:-make}" || fail "build failed"
	say "${PUSH_SCENARIOS:-tools/run_scenarios.sh}, beside tidy-push"
	bash -c "${PUSH_SCENARIOS:-tools/run_scenarios.sh}" >"$out" 2>&1 &
	pid=$!
fi

bad=''
say "${PUSH_TIDY:-make tidy-push}"
bash -c "${PUSH_TIDY:-make tidy-push}" || bad=' tidy-push'
if [ "$scenarios" = 1 ]; then
	if wait "$pid"; then
		cat "$out"
		if [ -z "$(git status --porcelain -- "${GAME_PATHS[@]}")" ]; then echo "$tree" >>"$passed_file"; fi
	else
		cat "$out"
		# The failed ones again, at the end: a job's tail shows them.
		awk '/^== tests\//{name=$2} /^   exit /{print "push_check.sh: failed: " name}' "$out"
		bad="$bad scenarios"
	fi
fi
[ -z "$bad" ] || fail "failed:$bad"
now=$(git rev-parse HEAD)
if [ "$now" != "$head" ]; then
	if git merge-base --is-ancestor "$head" "$now" && plans_only "$head" "$now"; then
		say "main got new plans meanwhile: they go along"
	else
		fail "HEAD moved meanwhile: push again"
	fi
fi
