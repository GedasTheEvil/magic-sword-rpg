#!/usr/bin/env bash
# Tests for tools/run_scenarios.sh: a named script that does not exist fails and runs nothing; `make check` runs them.
# The good path in the list comes with a missing one, so no game starts.
set -u
cd "$(dirname "$0")/.." || exit 2
fails=0

# The scripts named must be refused: exit 2, the last one in the error, none run.
refused() {
	local out code
	out=$(tools/run_scenarios.sh "$@" 2>&1)
	code=$?
	[ $code = 2 ] || { echo "FAIL: '$*' exited $code, want 2" && fails=$((fails + 1)); }
	[[ $out == *"no scenario '${*: -1}'"* && $out != *"=="* ]] || { echo "FAIL: '$*' said: $out" && fails=$((fails + 1)); }
}

refused smoke
refused tests/scenarios/no-such.txt
refused tests/scenarios/smoke.txt smoke
[ $fails -eq 0 ] && echo "run_scenarios_test: OK"
[ $fails -eq 0 ]
