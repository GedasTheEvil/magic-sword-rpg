#!/usr/bin/env bash
# Tests for tools/baseline.sh; `make check` runs them, a second or two.
set -u
tool=$(realpath "$(dirname "$0")/baseline.sh")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
fails=0

fail() {
	echo "FAIL: $*"
	fails=$((fails + 1))
}

# $1: the wanted exit code, then the baseline.sh arguments. Output (stdout and stderr) in $out.
run() {
	local want=$1 code
	shift
	out=$("$tool" "$@" 2>&1)
	code=$?
	[ "$code" = "$want" ] || fail "baseline.sh $* exited $code, want $want: $out"
}

repo=$work/repo
export BASELINE_DIR=$work/baseline BASELINE_WAIT=5
git init -q "$repo"
cd "$repo" || exit 1
git config user.email t@t
git config user.name t
printf 'bin/\n' >.gitignore
echo one >a.txt
echo same >b.txt
git add . && git commit -q -m first
first=$(git rev-parse HEAD)
echo two >a.txt
git commit -q -am second
echo uncommitted >a.txt

# HEAD, without the uncommitted change; the command runs in the baseline folder.
run 0 'cat a.txt; pwd'
[[ $out == *two* && $out != *uncommitted* ]] || fail "baseline of HEAD: $out"
[[ $out == *"$BASELINE_DIR"* ]] || fail "not run in the baseline folder: $out"
[ "$(cat a.txt)" = uncommitted ] || fail "the working tree changed"
[ -z "$(git stash list)" ] || fail "a stash was made"

# Ignored build output survives a sync, an untracked file does not; unchanged files keep their time.
mkdir -p "$BASELINE_DIR/bin"
echo built >"$BASELINE_DIR/bin/game"
echo stray >"$BASELINE_DIR/stray.txt"
before=$(stat -c %y "$BASELINE_DIR/b.txt")
run 0 -r "$first" -- cat a.txt
[ "$out" != "${out%one}" ] || fail "-r REF: $out"
[ -f "$BASELINE_DIR/bin/game" ] || fail "the ignored build output was dropped"
[ ! -e "$BASELINE_DIR/stray.txt" ] || fail "the untracked file stayed"
[ "$(stat -c %y "$BASELINE_DIR/b.txt")" = "$before" ] || fail "an unchanged file was rewritten"

# The command's exit code; several arguments run as they are.
run 3 -- bash -c 'exit 3'
run 0 printf '%s|' 'a b' c
[[ $out == *'a b|c|'* ]] || fail "arguments: $out"

# sync, dir, errors.
run 0 sync
[ "$(cat "$BASELINE_DIR/a.txt")" = two ] || fail "sync to HEAD"
run 0 dir
[ "$out" = "$BASELINE_DIR" ] || fail "dir: $out"
run 2 -r nosuchref -- true
run 2 -r
run 2

# A sync waits for a running command, and gives up after BASELINE_WAIT.
"$tool" 'sleep 3' >/dev/null 2>&1 &
sleep 1
BASELINE_WAIT=1 run 2 sync
wait

# A process the command leaves running does not keep the lock.
"$tool" 'sleep 30 & echo $! >"'"$work"'/leftover.pid"' >/dev/null 2>&1
flock -n "$BASELINE_DIR.lock" true || fail "a leftover background process holds the baseline lock"
kill "$(cat "$work/leftover.pid")" 2>/dev/null

if [ "$fails" -gt 0 ]; then
	echo "baseline_test: $fails failed"
	exit 1
fi
echo "baseline_test: ok"
