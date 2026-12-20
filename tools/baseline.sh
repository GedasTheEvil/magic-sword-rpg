#!/usr/bin/env bash
# The baseline: a commit (HEAD by default) checked out in a folder of its own, to build and run "before" next to your
# uncommitted "after" without touching the working tree: no git stash, no worktree.
#
#   tools/baseline.sh [-r REF] [--] CMD...   sync the baseline to REF, then run CMD in it; exits with CMD's code.
#                                            One argument runs in bash -c ('make -j bin/unit && bin/unit -tc=X'),
#                                            several run as they are.
#   tools/baseline.sh sync [REF]             only sync it
#   tools/baseline.sh dir                    print its folder
#
# The folder is tmp/baseline of the main folder (worktrees share it): a local clone that borrows the objects of the
# main repository (git clone --shared). A sync checks out REF there and drops untracked files but keeps the ignored
# build output, and git rewrites only the files that differ, so the next make there is incremental. REF is resolved
# in the current folder (a worktree's HEAD in a worktree). A lock keeps a sync from changing the folder under a running
# CMD: other runs share it, a sync waits for them (at most BASELINE_WAIT seconds, default 600).
# BASELINE_DIR overrides the folder (tests). A long CMD goes in a job: tools/job.sh start NAME -- tools/baseline.sh ...
set -u

die() {
	echo "baseline.sh: $*" >&2
	exit 2
}

baseline_dir() {
	if [ -n "${BASELINE_DIR:-}" ]; then
		echo "$BASELINE_DIR"
		return
	fi
	local common
	common=$(git rev-parse --git-common-dir 2>/dev/null) || die "not in a git folder (or set BASELINE_DIR)"
	echo "$(dirname "$(realpath "$common")")/tmp/baseline"
}

DIR=$(baseline_dir)
WAIT=${BASELINE_WAIT:-600}

# The commit of $1 in the current folder.
resolve() {
	git rev-parse -q --verify "$1^{commit}" 2>/dev/null || die "no commit '$1'"
}

# Checks out commit $1 in $DIR; the caller holds the lock.
checkout() {
	local sha=$1 objects
	if [ ! -d "$DIR/.git" ]; then
		objects=$(realpath "$(git rev-parse --git-common-dir)")
		mkdir -p "$(dirname "$DIR")"
		git clone -q --shared --no-checkout "$(dirname "$objects")" "$DIR" || die "clone into $DIR failed"
	fi
	git -C "$DIR" -c advice.detachedHead=false checkout -q -f --detach "$sha" || die "checkout of $sha in $DIR failed"
	git -C "$DIR" clean -q -fd
	echo "baseline: $(git -C "$DIR" log -1 --format='%h %s' | cut -c1-80) (in $DIR)" >&2
}

# Takes the lock on fd 9: exclusive to sync, then shared while CMD runs.
lock() {
	mkdir -p "$(dirname "$DIR")"
	exec 9>"$DIR.lock"
	flock -w "$WAIT" -x 9 || die "the baseline is busy (another run holds $DIR.lock for more than ${WAIT}s)"
}

case "${1:-}" in
'') die "usage: tools/baseline.sh [-r REF] [--] CMD... | sync [REF] | dir" ;;
dir)
	echo "$DIR"
	exit 0
	;;
sync)
	sha=$(resolve "${2:-HEAD}")
	lock
	checkout "$sha"
	exit 0
	;;
esac

ref=HEAD
if [ "$1" = -r ]; then
	[ $# -ge 2 ] || die "-r needs a REF"
	ref=$2
	shift 2
fi
[ "${1:-}" = -- ] && shift
[ $# -ge 1 ] || die "no command to run"
sha=$(resolve "$ref")
lock
checkout "$sha"
flock -s 9
# CMD runs with fd 9 closed: a process it leaves running (an Xvfb) must not keep the lock.
cd "$DIR" || die "no folder $DIR"
if [ $# -eq 1 ]; then
	bash -c "$1" 9>&-
else
	"$@" 9>&-
fi
