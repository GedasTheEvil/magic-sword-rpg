#!/usr/bin/env bash
# Tests for tools/tmp_size.sh (plan tmp-size-limit), on a folder of their own; `make check` runs them, a second or two.
set -u
tool=$(realpath "$(dirname "$0")/tmp_size.sh")
work=$(realpath "$(mktemp -d)")
sleeper=
trap '[ -z "$sleeper" ] || kill "$sleeper" 2>/dev/null; rm -rf "$work"' EXIT
fails=0

fail() {
	echo "FAIL: $*"
	fails=$((fails + 1))
}

# $1: the wanted exit code, then the tmp_size.sh arguments. Output (stdout and stderr) in $out.
run() {
	local want=$1 code
	shift
	out=$(timeout 20 "$tool" "$@" 2>&1)
	code=$?
	[ "$code" = "$want" ] || fail "tmp_size.sh $* exited $code, want $want: $out"
}

tmp=$work/tmp
export TMP_SIZE_DIR=$tmp

# 100 KiB in file $1, last changed $2 days ago (the folders above it up to tmp too).
file() {
	mkdir -p "$(dirname "$1")"
	head -c 102400 /dev/zero >"$1"
	local p=$1
	while [ "$p" != "$tmp" ]; do
		touch -d "$2 days ago" "$p"
		p=$(dirname "$p")
	done
}

# A fresh folder: an old finished job, the baseline, an older and a newer entry, notes, a link out.
setup() {
	rm -rf "$tmp" "$work/outside"
	mkdir -p "$work/outside"
	echo keep >"$work/outside/keep.txt"
	file "$tmp/older/a" 9
	file "$tmp/newer one/a" 1
	file "$tmp/baseline/a" 20
	file "$tmp/jobs/finished/log" 3
	echo 0 >"$tmp/jobs/finished/exit"
	touch -d '3 days ago' "$tmp/jobs/finished"
	file "$tmp/note.md" 30
	file "$tmp/mixed/notes/n.md" 30
	file "$tmp/mixed/data" 30
	ln -s "$work/outside" "$tmp/link"
	: >"$tmp/baseline.lock"
	total=$(du -s -k "$tmp" | cut -f1)
}
there() { for p in "$@"; do [ -e "$tmp/$p" ] || fail "gone: $p ($out)"; done; }
gone() { for p in "$@"; do [ ! -e "$tmp/$p" ] || fail "kept: $p ($out)"; done; }
all() { there older/a 'newer one/a' baseline/a jobs/finished/log note.md mixed/data mixed/notes/n.md link; }

# Under: no warning, --quiet says nothing, --trim deletes nothing.
setup
export TMP_SIZE_WARN=$((total + 100)) TMP_SIZE_MAX=$((total + 200))
run 0
[[ $out == *older* && $out != *arning* ]] || fail "under: $out"
run 0 --quiet
[ -z "$out" ] || fail "quiet under: $out"
run 0 --trim
all

# Over the warning, and over the limit: it warns, exits 0, deletes nothing.
export TMP_SIZE_WARN=$((total - 50))
run 0 --quiet
[[ $out == *"warning: over"* && $out != *"Drop first"* ]] || fail "over 8: $out"
export TMP_SIZE_MAX=$((total - 20))
run 0
[[ $out == *"Drop first"* ]] || fail "over 10: $out"
all

# The order: the old job, then the baseline, then the entries, the longest untouched first; only as far as needed.
run 0 --trim
gone jobs/finished
there jobs baseline/a older/a mixed/data
setup
export TMP_SIZE_WARN=$((total - 150))
run 0 --trim
gone jobs/finished baseline
there older/a 'newer one/a' mixed/data baseline.lock
setup
export TMP_SIZE_WARN=$((total - 250))
run 0 --trim
gone jobs/finished baseline mixed/data
there older/a 'newer one/a' mixed/notes/n.md
setup
export TMP_SIZE_WARN=$((total - 350))
run 0 --trim
gone mixed/data older
there 'newer one/a'

# Everything that may go: notes, lock and jobs stay, a link goes but not what it points to.
export TMP_SIZE_WARN=1
run 0 --trim
gone 'newer one' link
there note.md mixed/notes/n.md jobs baseline.lock
[ "$(cat "$work/outside/keep.txt")" = keep ] || fail "followed the link: $out"
[[ $out == *"still not under"* ]] || fail "nothing left to drop: $out"

# A held lock keeps the baseline, and any entry with a lock of its own.
setup
: >"$tmp/older.lock"
exec 7>>"$tmp/baseline.lock" 6>>"$tmp/older.lock"
flock 7
flock 6
run 0 --trim
there baseline/a older/a
gone 'newer one'
[[ $out == *"baseline.lock is held"* ]] || fail "lock: $out"
exec 7>&- 6>&-

# A running job: its folder stays, and so does the entry it works in or names.
setup
sleep 60 &
sleeper=$!
mkdir -p "$tmp/jobs/live"
echo "$sleeper" >"$tmp/jobs/live/pid"
echo "$tmp/older" >"$tmp/jobs/live/cwd"
echo 'tool --out tmp/newer\ one tmp/mixed' >"$tmp/jobs/live/cmd"
touch -d '3 days ago' "$tmp/jobs/live"
run 0 --trim
there jobs/live/pid older/a mixed/data 'newer one/a'
gone jobs/finished baseline
kill "$sleeper"
sleeper=

# --trim refuses what is not a tmp folder. A large limit: nothing would go even if it did not.
export TMP_SIZE_WARN=999999999999
mkdir -p "$work/other" "$work/home/tmp" "$work/linked"
ln -s "$work/other" "$work/linked/tmp"
TMP_SIZE_DIR='' run 2 --trim
TMP_SIZE_DIR=/ run 2 --trim
TMP_SIZE_DIR=/tmp run 2 --trim
TMP_SIZE_DIR=$work/other run 2 --trim
TMP_SIZE_DIR=$work/linked/tmp run 2 --trim
HOME=$work/home/tmp TMP_SIZE_DIR=$work/home/tmp run 2 --trim
TMP_SIZE_DIR=$work/none/tmp run 0 --trim
run 2 --force

if [ $fails -gt 0 ]; then
	echo "tmp_size_test: $fails failed"
	exit 1
fi
echo "tmp_size_test: ok"
