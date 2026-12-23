#!/usr/bin/env bash
# Tests for tools/run_checks.sh; `make check` runs them, a few seconds.
set -u
tool=$(realpath "$(dirname "$0")/run_checks.sh")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work" || exit 2
fails=0
fail() {
	echo "FAIL: $*"
	fails=$((fails + 1))
}
# $1: the wanted exit code, then the arguments. Output in $out.
run() {
	local want=$1 code
	shift
	out=$("$tool" "$@" 2>&1)
	code=$?
	[ "$code" = "$want" ] || fail "'$*' exited $code, want $want: $out"
}

# At the same time (each waits for the other's file), printed in the given order.
run 0 'touch a; timeout 10 bash -c "until [ -e b ]; do sleep 0.05; done"; sleep 0.2; echo first' \
	'touch b; timeout 10 bash -c "until [ -e a ]; do sleep 0.05; done"; echo second'
[ "$out" = $'first\nsecond' ] || fail "order: $out"

# Every failure counts, wherever it stands, is named, and stops no other command.
run 1 'echo broken; exit 3' 'sleep 0.2; touch ran' 'false'
[ -e ran ] || fail "a command after the failed one did not run"
[[ $out == *broken* && $out == *"failed (exit 3): echo broken; exit 3"* && $out == *"failed (exit 1): false"* ]] || fail "names: $out"
run 1 true false
run 1 false true
run 1 nosuchcommand
# shellcheck disable=SC2016 # expanded by the command's bash
run 1 'kill -KILL $$'

# At most N at once.
run 0 -j 1 'mkdir one; sleep 0.2; rmdir one' '[ ! -e one ]'
run 2

[ $fails = 0 ] && echo "run_checks_test: OK"
[ $fails = 0 ]
