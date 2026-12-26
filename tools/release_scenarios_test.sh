#!/usr/bin/env bash
# Tests for tools/release_scenarios.sh (plan solved-scenarios); `make check` runs them, some seconds. A fake game in a
# scratch folder under the real runner: the default is the solved scripts, the failed ones are listed at the end with
# their first FAIL line, the exit code is the runner's.
set -u
cd "$(dirname "$0")/.." || exit 2
fails=0
fail() { echo "FAIL: $*" && fails=$((fails + 1)); }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/tools" "$work/bin" "$work/tests/scenarios/solved"
cp tools/release_scenarios.sh tools/run_scenarios.sh tools/load_gate.sh "$work/tools/"
# The scenario's word is what the game does: pass, fail (two failed commands) or crash. It notes its time limit.
cat >"$work/bin/game" <<'GAME'
#!/usr/bin/env bash
echo "$SCENARIO_TIMEOUT" >limit
case $(cat "$1") in
pass) echo "PASS 1/1" ;;
fail) printf 'FAIL 0/2\nFAIL line 3: first\nFAIL line 4: second\n' && exit 1 ;;
*) exit 139 ;;
esac
GAME
chmod +x "$work/bin/game"
echo pass >"$work/tests/scenarios/solved/good.txt"
echo fail >"$work/tests/scenarios/solved/bad.txt"
echo crash >"$work/tests/scenarios/solved/crash.txt"
echo crash >"$work/tests/scenarios/kept.txt"

# $1: the wanted exit code, then the arguments. Output in $out. RELEASE_BUILD from the caller, else none.
release() {
	local want=$1 code
	shift
	out=$(env -u GATE_STATS -u GATE_WAIT_FILE -u SCENARIO_TIMEOUT HEADLESS=0 GATE_DIR="$work/gate" GATE_SAMPLE_S=0.1 \
		RESERVE_CORES=0 MIN_FREE_MB=0 MIN_SWAP_FREE_MB=0 GATE_LOAD_S=0 RELEASE_BUILD="${RELEASE_BUILD-}" \
		"$work/tools/release_scenarios.sh" "$@" 2>&1)
	code=$?
	[ $code = "$want" ] || fail "'$*' exited $code, want $want: $out"
}
has() { [[ $out == *"$1"* ]] || fail "no '$1' in: $out"; }
hasnt() { [[ $out != *"$1"* ]] || fail "'$1' in: $out"; }

release 1 # all the solved ones, and no kept one
has '== 1/3 scenarios passed'
has 'release_scenarios.sh: 2 of 3 failed:'
has '  tests/scenarios/solved/bad.txt: FAIL line 3: first'
has '  tests/scenarios/solved/crash.txt: exit 139, no FAIL line'
hasnt 'solved/good.txt:'
hasnt 'second
release_scenarios.sh'
hasnt 'kept.txt'
[ "$(cat "$work/limit")" = 300 ] || fail "time limit $(cat "$work/limit"), want 300"

release 0 tests/scenarios/solved/good.txt
has 'release_scenarios.sh: 1 of 1 passed'
hasnt 'failed:'

release 2 tests/scenarios/solved/no-such.txt
hasnt 'passed'

RELEASE_BUILD=false release 1 tests/scenarios/solved/good.txt
has 'build failed'
hasnt '== '

[ $fails -eq 0 ] && echo "release_scenarios_test: OK"
[ $fails -eq 0 ]
