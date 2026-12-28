#!/usr/bin/env bash
# A worktree task ("lane"), started and finished in one step (plan lane-tool, docs/version-control.md, Worktrees).
#
#   tools/lane.sh start NAME                  branch NAME and worktree ../msr-NAME, from the local main
#   tools/lane.sh finish NAME [SCENARIO...]   rebase on main, build, make check and the lane's scenarios, fast-forward
#                                             main, build there, remove the worktree and its branch, warn of a large tmp/
#   tools/lane.sh push [TAG]                  tools/push_check.sh, then git push origin main [TAG]: once for several lanes
#   tools/lane.sh list                        each lane: branch, commits ahead of main, clean or dirty, running jobs
#
# finish stops, with main untouched, on: a dirty worktree, a rebase conflict (fix the files, git add them, then finish
# again: it goes on), a failed build, check or scenario, files make check changed, uncommitted changes in the main folder
# that the merge would touch. Run it again once that is fixed. A conflict in .version alone it resolves itself
# (tools/plan.py merge-version); tables, the glossary and where-is-x.md merge by union (.gitattributes). The scenarios: those the lane adds or changes in
# tests/scenarios/, and the ones named. A lane that changes only docs/plan/ .md files (and names no scenario) needs no
# build and no make check, only the plan checks, as in tools/commit.sh. It resolves no other conflict, amends no commit, removes nothing by force and never pushes.
# Slow steps are jobs (tools/job.sh log lane-NAME-check); finish takes minutes, so start it as one too:
#   tools/job.sh start finish-NAME -- tools/lane.sh finish NAME
# One finish or push at a time: the next ones wait in line (a lock). Exits 0 when done, 1 when stopped, 2 on a usage error.
# LANE_BUILD, LANE_CHECK, LANE_PLAN_CHECK and LANE_SCENARIOS override make, make check, the plan checks and
# tools/run_scenarios.sh (tests; push_check.sh, what push runs, has its own).
set -u

die() {
	echo "lane.sh: $*" >&2
	exit 2
}
fail() {
	echo "lane.sh: $*" >&2
	exit 1
}
say() { echo "lane.sh: $*"; }

job=$(dirname "$(realpath "$0")")/job.sh
push_check=$(dirname "$(realpath "$0")")/push_check.sh
tmp_size=$(dirname "$(realpath "$0")")/tmp_size.sh
called_from=$(pwd -P)
common=$(git rev-parse --git-common-dir 2>/dev/null) || die "not in a git folder"
common=$(realpath "$common")
main_dir=$(dirname "$common")
cd "$main_dir" || die "cannot enter $main_dir"

lane_dir() { echo "$(dirname "$main_dir")/msr-$1"; }

check_name() {
	[[ $1 =~ ^[A-Za-z0-9][A-Za-z0-9._-]*$ ]] && [ "$1" != main ] || die "bad lane name '$1'"
}

on_main() {
	[ "$(git symbolic-ref --short -q HEAD)" = main ] || fail "the main folder is not on main"
}

# One finish or push at a time: both read and move main. A second one stands in line, before it rebases or checks
# anything, so that it starts from the main the first one leaves. The jobs must not inherit the lock (9>&-).
lock() {
	exec 9>"$common/lane.lock"
	flock -n 9 && return
	say "another finish or push is running, waiting in line"
	flock 9 || fail "no lock"
	say "the line is free, going on"
}

# Jobs still to wait for: stopped when this script is.
started=()
stop_jobs() {
	local j
	for j in "${started[@]}"; do "$job" stop "$j" >/dev/null 2>&1; done
}
trap 'stop_jobs; exit 143' TERM
trap 'stop_jobs; exit 130' INT HUP

# $1: job name, $2: folder, then the command.
start_job() {
	local name=$1 dir=$2
	shift 2
	(cd "$dir" && "$job" start "$name" -- "$@") >/dev/null 9>&- || fail "job $name did not start"
	started+=("$name")
}
# Waits however long it takes; prints the result line, and the log's end on a failure. Returns the job's exit code.
wait_job() {
	local out code
	while :; do
		out=$("$job" wait "$1" 100 --tail 40 9>&-)
		code=$?
		[ "$code" = 124 ] && [[ $out == running:* ]] && continue
		break
	done
	if [ "$code" = 0 ]; then head -n 1 <<<"$out"; else echo "$out"; fi
	return "$code"
}

cmd_start() {
	[ $# = 1 ] || die "start NAME"
	check_name "$1"
	local dir
	dir=$(lane_dir "$1")
	[ ! -e "$dir" ] || fail "$dir exists"
	git worktree add -q -b "$1" "$dir" main || fail "no worktree made"
	say "lane $1: $dir, from main $(git log -1 --format='%h' main)"
}

rebasing() {
	local g
	g=$(git -C "$1" rev-parse --absolute-git-dir)
	[ -d "$g/rebase-merge" ] || [ -d "$g/rebase-apply" ]
}

unmerged() { git -C "$1" diff --name-only --diff-filter=U; }

# The conflicts of the lane in $1: .version alone is resolved here (tools/plan.py merge-version); with any other file
# it stops, the message starting with $2.
settle() {
	local dir=$1 files others
	files=$(unmerged "$dir")
	[ -n "$files" ] || return 0
	others=$(grep -vx '.version' <<<"$files")
	[ -z "$others" ] || fail "$2 in $dir (fix, git add, finish again):"$'\n'"$others"
	{ "$dir/tools/plan.py" merge-version && git -C "$dir" add .version; } ||
		fail "$2 in $dir (fix, git add, finish again):"$'\n'"$files"
	say ".version conflict resolved: $(cat "$dir/.version")"
}

# Rebases the lane in $1 on main, or goes on with a stopped rebase.
rebase_lane() {
	local dir=$1 out code
	if rebasing "$dir"; then
		settle "$dir" 'still in conflict'
		git -C "$dir" diff --cached | grep -q '^+<<<<<<< ' && fail "conflict markers left in the staged files in $dir"
		out=$(GIT_EDITOR=true git -C "$dir" rebase --continue 2>&1)
	else
		out=$(git -C "$dir" rebase main 2>&1)
	fi
	code=$?
	# One stop per commit that conflicts.
	while [ "$code" != 0 ]; do
		[ -n "$(unmerged "$dir")" ] || fail "rebase failed in $dir:"$'\n'"$out"
		settle "$dir" conflict
		out=$(GIT_EDITOR=true git -C "$dir" rebase --continue 2>&1)
		code=$?
	done
	# Main may have moved while a conflict was open.
	git merge-base --is-ancestor main "$(git -C "$dir" rev-parse HEAD)" || rebase_lane "$dir"
}

refuse_dirty() {
	local s
	s=$(git -C "$1" status --porcelain) || fail "git status failed in $1"
	[ -z "$s" ] || fail "$2 ($1):"$'\n'"$s"
}

# The running jobs with their folder in $1.
jobs_in() {
	"$job" status 9>&- | awk -v d="$1" '$2 == "running" && ($NF == d || index($NF, d "/") == 1) {print $1}'
}

PLAN_CHECK='tools/plan.py lint && tools/plan.py links'
# Every path of the list $1 a plan file, and at least one.
plans_only() {
	local p
	[ -n "$1" ] || return 1
	while IFS= read -r p; do
		[[ $p == docs/plan/*.md ]] || return 1
	done <<<"$1"
}

cmd_finish() {
	[ $# -ge 1 ] || die "finish NAME [SCENARIO...]"
	check_name "$1"
	local name=$1 dir s kept running
	shift
	dir=$(lane_dir "$name")
	[ -d "$dir" ] || fail "no lane $name ($dir)"
	[[ $called_from/ != "$dir"/* ]] || die "run finish from the main folder: the lane's folder is removed"
	on_main
	lock

	rebasing "$dir" || {
		[ "$(git -C "$dir" symbolic-ref --short -q HEAD)" = "$name" ] || fail "$dir is not on branch $name"
		refuse_dirty "$dir" "uncommitted changes in the lane"
	}
	# Ignored by git, so the removal would drop them without a word.
	kept=$(cd "$dir" && find docs/plan/references docs/plan/screenshots -type f 2>/dev/null)
	[ -z "$kept" ] || fail "files git ignores in $dir, move them to the main folder first:"$'\n'"$kept"
	running=$(jobs_in "$dir")
	[ -z "$running" ] || fail "jobs still running in the lane: ${running//$'\n'/ }"

	rebase_lane "$dir"
	refuse_dirty "$dir" "uncommitted changes in the lane after the rebase"

	local ahead base plans=0
	base=$(git rev-parse main)
	ahead=$(git rev-list --count "main..$name")
	if [ "$ahead" = 0 ]; then
		say "$name: nothing to merge, all of it is on main"
	else
		local mine theirs both
		theirs=$(git diff --name-only --no-renames main "$name" | LC_ALL=C sort)
		mine=$({
			git diff --name-only --no-renames HEAD
			git ls-files --others --exclude-standard
		} | LC_ALL=C sort -u)
		both=$(LC_ALL=C comm -12 <(echo "$theirs") <(echo "$mine") | grep .)
		[ -z "$both" ] || fail "uncommitted changes in the main folder that the merge touches (ask the user):"$'\n'"$both"

		local scenarios=()
		while IFS= read -r s; do scenarios+=("$s"); done < <(
			{
				git diff --name-only --diff-filter=d main "$name" -- ':(glob)tests/scenarios/*.txt'
				[ $# = 0 ] || printf '%s\n' "$@"
			} | sort -u
		)
		local bad='' check=${LANE_CHECK:-make check}
		if [ $# = 0 ] && plans_only "$theirs"; then
			plans=1 check=${LANE_PLAN_CHECK:-$PLAN_CHECK}
			say "$name: $ahead commits on main $(git rev-parse --short main), plans only: no build, no make check, $check"
		else
			say "$name: $ahead commits on main $(git rev-parse --short main), build"
			start_job "lane-$name-build" "$dir" bash -c "${LANE_BUILD:-make}"
			wait_job "lane-$name-build" || fail "build failed in $dir: main untouched"
			say "$name: make check, ${#scenarios[@]} scenarios"
		fi
		start_job "lane-$name-check" "$dir" bash -c "$check"
		if [ ${#scenarios[@]} -gt 0 ]; then
			start_job "lane-$name-scenarios" "$dir" bash -c "${LANE_SCENARIOS:-tools/run_scenarios.sh} \"\$@\"" scenarios "${scenarios[@]}"
			wait_job "lane-$name-scenarios" || bad=' scenarios'
		fi
		wait_job "lane-$name-check" || bad=" check$bad"
		[ -z "$bad" ] || fail "failed in $dir:$bad; main untouched"
		refuse_dirty "$dir" "make check changed files, commit them and finish again; main untouched"
		[ "$(git rev-parse main)" = "$base" ] || fail "main moved meanwhile: finish again"
		git merge -q --ff-only "$name" || fail "main cannot fast-forward to $name"
	fi

	if [ $plans = 0 ]; then
		start_job "lane-$name-main" "$main_dir" bash -c "${LANE_BUILD:-make}"
		wait_job "lane-$name-main" || fail "merged, but the build in the main folder failed; the lane is kept"
	fi
	git worktree remove "$dir" || fail "merged, but the worktree is kept: see above"
	git branch -q -d "$name" || fail "merged, worktree removed, but branch $name is kept"
	say "$name: finished, main is $(git log --oneline -1 | cut -c1-80); not pushed (tools/lane.sh push)"
	# Only a warning, when tmp/ is large (plan tmp-size-limit).
	"$tmp_size" --quiet 9>&- || true
}

cmd_push() {
	[ $# -le 1 ] || die "push [TAG]"
	on_main
	lock
	[ $# = 0 ] || git rev-parse -q --verify "refs/tags/$1" >/dev/null || fail "no tag $1"
	start_job lane-push "$main_dir" "$push_check"
	wait_job lane-push || fail "push check failed: not pushed"
	git push -q origin main "$@" || fail "git push failed"
	say "pushed main${1:+ $1}"
}

cmd_list() {
	local dir name state running n=0
	while IFS= read -r dir; do
		name=${dir##*/msr-}
		[ "$dir" = "$(lane_dir "$name")" ] || continue
		n=$((n + 1))
		if [ ! -d "$dir" ]; then
			echo "$name: folder gone (git worktree prune)"
			continue
		fi
		if rebasing "$dir"; then
			state=rebasing
		elif [ -n "$(git -C "$dir" status --porcelain)" ]; then
			state=dirty
		else
			state=clean
		fi
		running=$(jobs_in "$dir")
		printf '%-24s %3d ahead  %-8s  jobs: %s\n' "$name" "$(git -C "$dir" rev-list --count main..HEAD)" "$state" "${running:+${running//$'\n'/ }}"
	done < <(git worktree list --porcelain | sed -n 's/^worktree //p')
	[ "$n" -gt 0 ] || echo "no lanes"
}

cmd=${1:-}
[ $# -ge 1 ] && shift
case $cmd in
start) cmd_start "$@" ;;
finish) cmd_finish "$@" ;;
push) cmd_push "$@" ;;
list) cmd_list ;;
*)
	sed -n '2,9p' "$0" | sed 's/^# \{0,1\}//'
	exit 2
	;;
esac
