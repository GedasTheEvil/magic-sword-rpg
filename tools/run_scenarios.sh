#!/bin/bash
# Runs scenario scripts through bin/game (plan scenario-runner; dungeon-crawl's, without its batches), each through
# the shared load gate (tools/load_gate.sh: JOBS, RESERVE_CORES, MIN_FREE_MB, MIN_SWAP_FREE_MB), niced, with one
# llvmpipe thread. A game counts as still loading for GATE_LOAD_S seconds (default 10), with GATE_LOAD_MB (default
# 1000) more memory to come.
# Usage: tools/run_scenarios.sh [scenario.txt ...]   (default: tests/scenarios/*.txt)
# A named script that does not exist: an error for each, exit 2, nothing run.
# Headless under xvfb-run, one server per game; HEADLESS=0 (or no xvfb-run) runs real windows, one at a time.
# Output: per script "== PATH", the game's own lines (PASS n/m or FAIL ..., "   exit N" when not 0), then the count.
# Each game's files: tests/out/<name>/ (result.txt, its shots). A game that runs over SCENARIO_TIMEOUT seconds
# (default 120) is killed; when all have run, it runs once more, alone, with the same limit (plan
# scenario-timeout-rerun: a busy machine, not a broken rule), and that result counts: "== PATH (again, alone)". Once one
# times out alone too, the rest are not tried again: the run has failed. A failed command (an expect) never runs again,
# not even when the game timed out after it. The five slowest are listed before the count.
cd "$(dirname "$0")/.." || exit 2

missing=0
for s in "$@"; do
	[ -f "$s" ] && continue
	echo "run_scenarios.sh: no scenario '$s' (a path is needed: tests/scenarios/NAME.txt)" >&2
	missing=1
done
[ $missing -eq 0 ] || exit 2

scenarios=("$@")
[ ${#scenarios[@]} -eq 0 ] && scenarios=(tests/scenarios/*.txt)
[ -e "${scenarios[0]}" ] || {
	echo "no scenarios"
	exit 0
}

headless=0
if [ "${HEADLESS:-1}" != 0 ] && command -v xvfb-run >/dev/null; then
	headless=1
else
	export JOBS=1
fi
jobs=$(tools/load_gate.sh jobs)
export GATE_LOAD_S=${GATE_LOAD_S:-10} GATE_LOAD_MB=${GATE_LOAD_MB:-1000}
export GATE_NOTE=${GATE_NOTE:-/proc/$$/fd/2} # past the captured output below
export LP_NUM_THREADS=${LP_NUM_THREADS:-1}
limit=${SCENARIO_TIMEOUT:-120}

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export GATE_STATS="$tmp/load"

# Runs CMD ($2...) and writes its start (microseconds) to $1: the wait at the gate is not the game's time.
# shellcheck disable=SC2016 # expanded by the inner bash
TIMED='echo "${EPOCHREALTIME//[^0-9]/}" >"$1"; shift; exec "$@"'

# Whether the game of index $1, scenario $2, ended by its limit (exit code $3) with no failed command before that: the
# game writes each result at once to result.txt (one from an earlier run is older than the start).
timed_out() {
	local r
	r=tests/out/$(basename "$2" .txt)/result.txt
	[ "$3" = 124 ] || { [ "$3" = 137 ] && [ "$(cat "$tmp/$1.secs")" -ge "$limit" ]; } || return 1
	! { [ "$r" -nt "$tmp/$1.start" ] && grep -q -e '-> FAIL' "$r"; }
}

# $1 scenario, $2 its index (a distinct display number, so parallel xvfb-run -a does not race for the same one), $3 "again" for the second run
run_one() {
	local out code=0 n=$((300 + $2 * 3)) label=''
	rm -f "$tmp/$2.start"
	# A socket without its lock (plan xvfb-orphans): xvfb-run -a skips a locked display but not this one, and the
	# run then hangs to its timeout. A locked display is fine: -a takes the next one (another agent's run, say).
	if [ $headless = 1 ] && [ -e "/tmp/.X11-unix/X$n" ] && [ ! -e "/tmp/.X$n-lock" ]; then
		out="display :$n in use (an orphaned Xvfb? tools/job.sh reap)"
		code=1
	elif [ $headless = 1 ]; then
		out=$(tools/load_gate.sh run nice -n 10 bash -c "$TIMED" timed "$tmp/$2.start" xvfb-run -a -n $n -s "-screen 0 1280x1024x24" \
			timeout -k 5 "$limit" bin/game "$1" 2>&1) || code=$?
	else
		out=$(tools/load_gate.sh run bash -c "$TIMED" timed "$tmp/$2.start" timeout -k 5 "$limit" bin/game "$1" 2>&1) || code=$?
	fi
	echo "$code" >"$tmp/$2.code"
	local now=${EPOCHREALTIME//[^0-9]/}
	echo $(((now - $(cat "$tmp/$2.start" 2>/dev/null || echo "$now")) / 1000000)) >"$tmp/$2.secs"
	if [ "${3:-}" = again ]; then
		label=' (again, alone)'
	elif timed_out "$2" "$1" "$code"; then
		# No "exit" line: push_check.sh lists those as failed, and this one is not decided yet.
		: >"$tmp/$2.again"
		out+=$'\n'"   timed out after $limit s, runs again alone at the end"
		code=0
	fi
	[ "$code" -ne 0 ] && out+=$'\n'"   exit $code"
	{
		flock 9
		printf '== %s%s\n%s\n' "$1" "$label" "$out"
	} 9>"$tmp/print.lock"
}

for i in "${!scenarios[@]}"; do
	while [ "$(jobs -rp | wc -l)" -gt "$jobs" ]; do
		wait -n
	done
	run_one "${scenarios[$i]}" "$i" &
done
wait

again=0 hopeless=0
for i in "${!scenarios[@]}"; do
	[ -e "$tmp/$i.again" ] || continue
	if [ $hopeless = 1 ]; then
		printf '== %s (not run again)\n   exit %s\n' "${scenarios[$i]}" "$(cat "$tmp/$i.code")"
		continue
	fi
	run_one "${scenarios[$i]}" "$i" again
	again=$((again + 1))
	timed_out "$i" "${scenarios[$i]}" "$(cat "$tmp/$i.code")" && hopeless=1
done

failed=0
for i in "${!scenarios[@]}"; do
	[ "$(cat "$tmp/$i.code" 2>/dev/null)" = 0 ] || failed=$((failed + 1))
done
tools/load_gate.sh report scenarios
echo "== slowest: $(for i in "${!scenarios[@]}"; do
	echo "$(cat "$tmp/$i.secs" 2>/dev/null || echo 0) $(basename "${scenarios[$i]}" .txt)"
done | sort -rn | awk 'NR <= 5 {printf "%s%s %d s", (NR > 1 ? ", " : ""), $2, $1}') (limit $limit s)"
note=''
[ $again -gt 0 ] && note=" ($again timed out and ran again alone)"
echo "== $((${#scenarios[@]} - failed))/${#scenarios[@]} scenarios passed$note"
[ $failed -eq 0 ]
