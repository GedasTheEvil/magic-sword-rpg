#!/usr/bin/env bash
# Tests for tools/run_scenarios.sh; `make check` runs them, some seconds. A named script that does not exist fails and
# runs nothing (the good path in the list comes with a missing one, so no game starts). A timed-out scenario runs again
# once, alone; a failed one never (plan scenario-timeout-rerun; a fake game in a scratch folder).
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

fail() { echo "FAIL: $*" && fails=$((fails + 1)); }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/tools" "$work/bin" "$work/tests/scenarios" "$work/runs"
cp tools/run_scenarios.sh tools/load_gate.sh "$work/tools/"
# The scenario's words are what the game does, run by run: pass, fail, hang, or failhang (a failed command, then a hang).
cat >"$work/bin/game" <<'EOF'
#!/usr/bin/env bash
name=$(basename "$1" .txt)
echo "$name" >>runs/order
read -ra acts <"$1"
act=${acts[$(($(grep -cx "$name" runs/order) - 1))]:-pass}
mkdir -p "tests/out/$name"
: >"tests/out/$name/result.txt"
case $act in
fail | failhang) echo 'tick 00001 L1 expect x -> FAIL (y)' >>"tests/out/$name/result.txt" ;;
esac
case $act in
pass) echo "PASS 1/1" ;;
fail) echo "FAIL 0/1" && exit 1 ;;
*) exec sleep 30 ;;
esac
EOF
chmod +x "$work/bin/game"

# $1: the wanted exit code, then "NAME: ACT..." per scenario. Output in $out, the games started in $order.
play() {
	local want=$1 code s paths=()
	shift
	rm -rf "$work/tests/scenarios" "$work/runs"
	mkdir -p "$work/tests/scenarios" "$work/runs"
	for s in "$@"; do
		echo "${s#*: }" >"$work/tests/scenarios/${s%%:*}.txt"
		paths+=("tests/scenarios/${s%%:*}.txt")
	done
	out=$(env -u GATE_STATS -u GATE_WAIT_FILE HEADLESS=0 SCENARIO_TIMEOUT=1 GATE_DIR="$work/gate" GATE_SAMPLE_S=0.1 \
		RESERVE_CORES=0 MIN_FREE_MB=0 MIN_SWAP_FREE_MB=0 GATE_LOAD_S=0 "$work/tools/run_scenarios.sh" "${paths[@]}" 2>&1)
	code=$?
	order=$(xargs <"$work/runs/order")
	[ $code = "$want" ] || fail "'$*' exited $code, want $want: $out"
}
has() { [[ $out == *"$1"* ]] || fail "no '$1' in: $out"; }
# The scenarios push_check.sh would name as failed.
listed() { awk '/^== tests\//{name=$2} /^   exit /{print name}' <<<"$out" | xargs; }

play 0 'a: hang pass' 'b: pass'
[[ $(tr ' ' '\n' <<<"$order" | sort | xargs) == 'a a b' && $order == *a ]] || fail "not a, b, then a again at the end: $order"
has '== tests/scenarios/a.txt (again, alone)'
has '== 2/2 scenarios passed (1 timed out and ran again alone)'
has '== slowest: '
[ -z "$(listed)" ] || fail "a pass on the second run is listed as failed: $out"

play 1 'a: hang hang pass'
[ "$order" = 'a a' ] || fail "a second timeout: ran '$order'"
[ "$(listed)" = tests/scenarios/a.txt ] || fail "a second timeout is not listed: $out"
has '== 0/1 scenarios passed'

play 1 'a: hang fail pass'
[ "$order" = 'a a' ] || fail "a failure on the second run: ran '$order'"

play 1 'a: fail pass' 'b: pass'
[ "$(grep -o a <<<"$order" | wc -l)" = 1 ] || fail "a failed expect ran again: $order"
[ "$(listed)" = tests/scenarios/a.txt ] || fail "a failed expect is not listed: $out"
has '== 1/2 scenarios passed'

play 1 'a: failhang pass'
[ "$order" = a ] || fail "a failed expect before the timeout ran again: $order"

# After one that hangs alone too, the others are not tried: still failed, still listed.
play 1 'a: hang hang' 'b: hang pass'
[[ $(tr ' ' '\n' <<<"$order" | sort | xargs) == 'a a b' ]] || fail "ran '$order' after a hopeless one"
[ "$(listed)" = 'tests/scenarios/a.txt tests/scenarios/b.txt' ] || fail "listed '$(listed)' after a hopeless one"

[ $fails -eq 0 ] && echo "run_scenarios_test: OK"
[ $fails -eq 0 ]
