#!/usr/bin/env bash
# How big is tmp/, and on request make it smaller (plan tmp-size-limit). tmp/ is a cache that stays, under 10 GB.
#
#   tools/tmp_size.sh            its size and largest entries; over 8 GB a warning, over 10 GB what to drop first.
#                                Deletes nothing, exits 0 either way (a full cache blocks no commit or merge)
#   tools/tmp_size.sh --quiet    the same, but says nothing up to 8 GB (tools/lane.sh finish)
#   tools/tmp_size.sh --trim     delete until it is under 8 GB, in this order: finished jobs older than a day
#                                (tools/job.sh clean), tmp/baseline (tools/baseline.sh makes it again), then the other
#                                entries, the longest untouched first. Never: tmp/jobs itself, *.md files, *.lock files,
#                                an entry whose lock (NAME.lock) is held, an entry a running job works in or names.
#
# The folder is tmp/ of the main folder (worktrees too, found as job.sh does). TMP_SIZE_DIR overrides it, TMP_SIZE_WARN
# and TMP_SIZE_MAX (KiB) the limits (tests). --trim refuses a folder that is not named tmp, /, /tmp and the home folder,
# and deletes symlinks themselves, never what they point to.
set -u

die() {
	echo "tmp_size.sh: $*" >&2
	exit 2
}

trim=0 quiet=0
case "$#:${1:-}" in
0:) ;;
1:--trim) trim=1 ;;
1:--quiet) quiet=1 ;;
*) die "usage: tools/tmp_size.sh [--quiet | --trim]" ;;
esac

job=$(dirname "$(realpath "$0")")/job.sh
warn=${TMP_SIZE_WARN:-$((8 * 1024 * 1024))}
max=${TMP_SIZE_MAX:-$((10 * 1024 * 1024))}

if [ -n "${TMP_SIZE_DIR+set}" ]; then
	given=$TMP_SIZE_DIR
else
	common=$(git rev-parse --git-common-dir 2>/dev/null) || die "not in a git folder (or set TMP_SIZE_DIR)"
	given=$(dirname "$(realpath "$common")")/tmp
fi
[ -n "$given" ] || die "the folder is empty text"
while [[ $given == ?*/ ]]; do given=${given%/}; done
if [ ! -d "$given" ]; then
	[ $quiet = 1 ] || echo "tmp_size.sh: no folder $given"
	exit 0
fi
dir=$(realpath -e -- "$given") || die "cannot resolve $given"

if [ $trim = 1 ]; then
	home=$(realpath -m -- "${HOME:-/}")
	case $dir in
	/ | /tmp | /var/tmp | "$home") die "will not trim $dir" ;;
	esac
	[ "${dir##*/}" = tmp ] && [ "${given##*/}" = tmp ] || die "will not trim $given: not a folder named tmp"
fi

# One du for everything: the total and, per entry, its KiB, the newest change inside it and its path. It follows no
# symlink.
scan() {
	total=0
	entries=()
	local size time path
	while IFS=$'\t' read -r -d '' size time path; do
		if [ "$path" = "$dir" ]; then total=$size; else entries+=("$size"$'\t'"$time"$'\t'"$path"); fi
	done < <(du -0 -a -k -d1 --time --time-style=+%s -- "$dir" 2>/dev/null)
}

gib() { numfmt --from-unit=1024 --to=iec "$1"; }

report() {
	local size time path
	echo "$dir: $(gib "$total")"
	[ ${#entries[@]} -gt 0 ] || return 0
	while IFS=$'\t' read -r -d '' size time path; do
		printf '  %7s  %s\n' "$(gib "$size")" "${path##*/}"
	done < <(printf '%s\0' "${entries[@]}" | sort -z -rn | head -z -n 8)
}

scan
if [ $trim = 0 ]; then
	[ $quiet = 1 ] && [ "$total" -le "$warn" ] && exit 0
	report
	if [ "$total" -gt "$max" ]; then
		echo "tmp_size.sh: WARNING: over $(gib "$max"). Drop first: finished jobs older than a day (tools/job.sh clean), then" \
			"tmp/baseline, then the oldest entries: tools/tmp_size.sh --trim does that, down to $(gib "$warn")"
	elif [ "$total" -gt "$warn" ]; then
		echo "tmp_size.sh: warning: over $(gib "$warn") (limit $(gib "$max")); tools/tmp_size.sh --trim makes room"
	fi
	exit 0
fi

# The cwd and command of every running job, one job per line.
running_jobs() {
	local d pid
	for d in "$dir"/jobs/*/; do
		[ -f "$d/pid" ] && [ ! -f "$d/exit" ] || continue
		read -r pid <"$d/pid"
		kill -0 "$pid" 2>/dev/null || continue
		printf '%s/ %s\n' "$(cat "$d/cwd" 2>/dev/null)" "$(cat "$d/cmd" 2>/dev/null)"
	done
}

# A running job works in entry $1 (its cwd) or names it in its command.
in_use() {
	[[ $busy == *"$1/"* || $busy == *"tmp/${1##*/}"* ]]
}

# Deletes entry $1. A folder keeps its *.md and *.lock files and the folders that hold them; baseline goes whole.
delete() {
	if [ -L "$1" ] || [ ! -d "$1" ]; then
		rm -f -- "$1"
	elif [ "$1" = "$dir/baseline" ]; then
		rm -rf --one-file-system -- "$1"
	else
		find -P "$1" -xdev -depth ! -name '*.md' ! -name '*.lock' \( ! -type d -o -empty \) -delete
	fi
}

# delete under the entry's lock (NAME.lock), when it has one; false when that is held.
delete_unlocked() {
	if [ -e "$1.lock" ] || [ "$1" = "$dir/baseline" ]; then
		(
			flock -n 8 || exit 1
			delete "$1"
		) 8>>"$1.lock"
	else
		delete "$1"
	fi
}

before=$total
if [ "$total" -ge "$warn" ] && [ -d "$dir/jobs" ] && [ ! -L "$dir/jobs" ]; then
	JOB_DIR=$dir/jobs "$job" clean
	scan
fi
busy=$(running_jobs)
busy=${busy//\\/} # job.sh writes the command shell-quoted: a space is "\ "
base=$dir/baseline
if [ "$total" -ge "$warn" ] && [ -e "$base" ]; then
	if in_use "$base"; then
		echo "kept baseline: a running job uses it"
	elif delete_unlocked "$base"; then
		echo "removed baseline"
		scan
	else
		echo "kept baseline: $base.lock is held"
	fi
fi
if [ "$total" -ge "$warn" ] && [ ${#entries[@]} -gt 0 ]; then
	# Oldest first.
	while IFS=$'\t' read -r -d '' size time path; do
		[ "$total" -ge "$warn" ] || break
		case ${path##*/} in
		jobs | baseline | *.md | *.lock) continue ;;
		esac
		in_use "$path" && continue
		delete_unlocked "$path" || continue
		left=0
		if [ -e "$path" ]; then
			left=$(du -s -k -- "$path" | cut -f1)
		fi
		[ "$left" -lt "$size" ] || continue
		total=$((total - size + left))
		echo "removed ${path##*/} ($(gib $((size - left))))"
	done < <(printf '%s\0' "${entries[@]}" | sort -z -t $'\t' -k2,2n)
fi
scan
echo "tmp_size.sh: $(gib "$before") -> $(gib "$total") in $dir"
[ "$total" -lt "$warn" ] || echo "tmp_size.sh: still not under $(gib "$warn"): nothing more that may go"
