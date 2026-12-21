#!/usr/bin/env bash
# Commit (and push) the way AGENTS.md wants it: make check first, a trailer line, make tidy-push before a push, and a
# push only of main from the main folder.
#
#   tools/commit.sh [options] MESSAGE [PATH...]
#
#   PATH...             what to commit: these paths (new files too). None: every tracked change (git add -u), so a
#                       draft plan that arrived meanwhile (untracked) stays out.
#   --co-author WHO     ends the message with "Co-Authored-By: WHO" (e.g. 'Claude Opus 5.5 <noreply@anthropic.com>').
#   --push              after the commit: make tidy-push, then git push origin main (plus --tag's tag). Refused off
#                       main or inside a worktree.
#   --tag NAME          an annotated tag NAME on the new commit (git tag -a NAME -m NAME), pushed with --push.
#   --no-check          skip make check (only for a commit that touches no file make check reads; rarely right).
#
# Plans only (every change a docs/plan/ .md file: new, edited, moved or removed; the named PATHs, or with none every
# tracked change): no make check, only the plan checks (plan.py lint and links, half a second), and with --push no
# make tidy-push while every commit not yet on origin/main only touches such files (the user, 2026-12-20, 2026-12-21).
# Named paths are committed alone (git commit --only): what another task staged meanwhile stays staged, out.
#
# Exits 0 when done, 1 when a check or git step failed (nothing pushed then), 2 on a usage error.
# COMMIT_CHECK, COMMIT_PLAN_CHECK and COMMIT_PUSH_CHECK override "make check", the plan checks and "make tidy-push"
# (tests).
set -u

die() {
	echo "commit.sh: $*" >&2
	exit 2
}
fail() {
	echo "commit.sh: $*" >&2
	exit 1
}

co_author='' push=0 tag='' check=1
while [ $# -gt 0 ]; do
	case $1 in
	--co-author)
		[ $# -ge 2 ] || die "--co-author needs a value"
		co_author=$2
		shift 2
		;;
	--push)
		push=1
		shift
		;;
	--tag)
		[ $# -ge 2 ] || die "--tag needs a name"
		tag=$2
		shift 2
		;;
	--no-check)
		check=0
		shift
		;;
	--)
		shift
		break
		;;
	-*) die "unknown option $1" ;;
	*) break ;;
	esac
done
[ $# -ge 1 ] || die "usage: tools/commit.sh [--co-author WHO] [--push] [--tag NAME] [--no-check] MESSAGE [PATH...]"
message=$1
shift
[ -n "$message" ] || die "empty message"

top=$(git rev-parse --show-toplevel 2>/dev/null) || die "not in a git folder"
cd "$top" || die "cannot enter $top"

# Push rules first, so a refused push costs no check and leaves no commit.
if [ "$push" = 1 ]; then
	branch=$(git symbolic-ref --short -q HEAD)
	[ "$branch" = main ] || die "--push only from main (on '${branch:-detached}')"
	[ "$(git rev-parse --git-dir)" = "$(git rev-parse --git-common-dir)" ] || die "--push never from a worktree"
fi

PLAN_CHECK='tools/plan.py lint && tools/plan.py links'
# Every changed path a plan file: the named paths, or with none every tracked change against HEAD.
plans_only_change() {
	local p n=0
	while IFS= read -r p; do
		[ -n "$p" ] || continue
		[[ $p == docs/plan/*.md ]] || return 1
		n=$((n + 1))
	done < <(if [ $# -gt 0 ]; then printf '%s\n' "$@"; else git diff --name-only HEAD; fi)
	[ "$n" -gt 0 ]
}
# Every commit not yet on origin/main only touches plan files.
only_plans_ahead() {
	git rev-parse -q --verify origin/main >/dev/null || return 1
	local p
	while IFS= read -r p; do
		[[ $p == docs/plan/*.md ]] || return 1
	done < <(git diff --name-only --no-renames origin/main HEAD)
	return 0
}
# git add of the named paths; one gone from both the folder and the index (a git mv's old name, plan.py move) is
# already staged as removed: skipped here, still committed by name.
add_paths() {
	local p present=()
	for p in "$@"; do
		if [ -e "$p" ] || git ls-files --error-unmatch -- "$p" >/dev/null 2>&1; then present+=("$p"); fi
	done
	[ ${#present[@]} -eq 0 ] || git add -A -- "${present[@]}"
}
plans_only=0
if plans_only_change "$@"; then
	plans_only=1 check=0
	echo "commit.sh: plans only: no make check, ${COMMIT_PLAN_CHECK:-$PLAN_CHECK}"
	bash -c "${COMMIT_PLAN_CHECK:-$PLAN_CHECK}" || fail "plan check failed: nothing committed"
fi

if [ $# -gt 0 ]; then
	add_paths "$@" || fail "git add failed"
else
	git add -u || fail "git add -u failed"
fi
if [ $# -gt 0 ]; then
	git diff --cached --quiet -- "$@" && fail "nothing staged to commit"
else
	git diff --cached --quiet && fail "nothing staged to commit"
fi

if [ "$check" = 1 ]; then
	echo "commit.sh: ${COMMIT_CHECK:-make check}"
	bash -c "${COMMIT_CHECK:-make check}" || fail "check failed: nothing committed (changes stay staged)"
	# make check may format or rewrite links in the staged files: stage that too.
	if [ $# -gt 0 ]; then add_paths "$@"; else git add -u; fi
fi

full=$message
[ -z "$co_author" ] || full=$(printf '%s\n\nCo-Authored-By: %s' "$message" "$co_author")
if [ $# -gt 0 ]; then
	git commit -q -m "$full" --only -- "$@" || fail "git commit failed"
else
	git commit -q -m "$full" || fail "git commit failed"
fi
echo "commit.sh: committed $(git log --oneline -1 | cut -c1-80)"

if [ -n "$tag" ]; then
	git tag -a "$tag" -m "$tag" || fail "git tag $tag failed"
fi

if [ "$push" = 1 ]; then
	if [ "$plans_only" = 1 ] && only_plans_ahead; then
		echo "commit.sh: plans only: no tidy-push"
	else
		echo "commit.sh: ${COMMIT_PUSH_CHECK:-make tidy-push}"
		bash -c "${COMMIT_PUSH_CHECK:-make tidy-push}" || fail "tidy-push failed: committed, not pushed"
	fi
	refs=(main)
	[ -z "$tag" ] || refs+=("$tag")
	git push -q origin "${refs[@]}" || fail "git push failed: committed, not pushed"
	echo "commit.sh: pushed ${refs[*]}"
fi
