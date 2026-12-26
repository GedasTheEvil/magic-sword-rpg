#!/usr/bin/env bash
# Tests for tools/job.sh (plan wait-job-tool); `make check` runs them, a few seconds.
set -u
job=$(realpath "$(dirname "$0")/job.sh")
JOB_DIR=$(mktemp -d)
export JOB_DIR
planted=()
cleanup() {
	local p
	for p in "${planted[@]}"; do kill "$p" 2>/dev/null; done
	for p in "$JOB_DIR"/*/pid; do [ -f "$p" ] && kill -KILL -- "-$(cat "$p")" 2>/dev/null; done
	rm -rf "$JOB_DIR"
}
trap cleanup EXIT
fails=0

fail() {
	echo "FAIL: $*"
	fails=$((fails + 1))
}

# $1: the wanted exit code, then the job.sh arguments. Output in $out.
run() {
	local want=$1 code
	shift
	out=$("$job" "$@" 2>&1)
	code=$?
	[ "$code" = "$want" ] || fail "job.sh $* exited $code, want $want: $out"
}

# Success, failure and a SIGTERM all write the exit file.
run 0 start ok -- bash -c 'echo hello'
run 0 wait ok 5
[[ $out == *hello* ]] || fail "wait ok: no log tail: $out"
run 0 start bad -- bash -c 'echo oops; exit 3'
run 3 wait bad 5
run 0 start term -- sleep 30
pid=$(cat "$JOB_DIR/term/pid")
kill -TERM "$pid"
run 143 wait term 5
kill -0 "$pid" 2>/dev/null && fail "term: wrapper still alive"
pgrep -f "^sleep 30$" -g "$pid" >/dev/null && fail "term: sleep 30 left behind"

# Over 110 s the note says a foreground call is cut off sooner (plan job-wait-limit); not at 110 or below.
note="foreground call may be cut off"
run 0 wait ok 111
[[ $out == *"$note"* ]] || fail "wait ok 111: no note: $out"
for secs in 100 110; do
	run 0 wait ok "$secs"
	[[ $out == *"$note"* ]] && fail "wait ok $secs: a note: $out"
done

# A deadline: 124 in time, the job runs on, no waiter left behind.
slow=slow-$$ # its own name: another make check may run this test at the same time
run 0 start "$slow" -- sleep 30
t0=$SECONDS
run 124 wait "$slow" 1
[ $((SECONDS - t0)) -le 3 ] || fail "wait $slow 1 took $((SECONDS - t0)) s"
[[ $out == running:* ]] || fail "wait $slow: $out"
pgrep -f "job.sh wait $slow" >/dev/null && fail "a waiter was left behind"

# start refuses a running name; a finished one moves to NAME.prev.
run 2 start "$slow" -- true
run 0 start ok -- true
[ -f "$JOB_DIR/ok.prev/exit" ] || fail "ok.prev missing"
run 0 stop "$slow"
[ "$(cat "$JOB_DIR/$slow/exit")" = 143 ] || fail "stop: exit $(cat "$JOB_DIR/$slow/exit")"

# kill -9 leaves no exit file: died.
run 0 start hard -- sleep 30
kill -KILL -- "-$(cat "$JOB_DIR/hard/pid")"
sleep 0.2
run 125 wait hard 5
[[ $out == died:* ]] || fail "wait hard: $out"

run 0 status
[[ $out == *"exit 3"* && $out == *died* ]] || fail "status: $out"

# status with many kept jobs starts no process per job: 500 in a few seconds (a thousand took 54 s). Its fields.
many=$(mktemp -d)
mkdir "$many"/j{1..500}
for i in {1..500}; do
	echo 100 >"$many/j$i/start"
	echo "/some dir/$i" >"$many/j$i/cwd"
	echo 999999999 >"$many/j$i/pid"
	echo "$((i % 3))" >"$many/j$i/exit"
	printf 'a\nb\n' >"$many/j$i/log"
done
touch -d @165 "$many"/*/exit
rm "$many/j7/exit" "$many/j8/exit" "$many/j8/pid" "$many/j8/log"
echo $$ >"$many/j9/pid"
rm "$many/j9/exit"
out=$(JOB_DIR=$many timeout 5 "$job" status) || fail "status of 500 jobs failed or took over 5 s"
[ "$(wc -l <<<"$out")" = 500 ] || fail "status of 500 jobs: $(wc -l <<<"$out") lines"
[ "$(grep '^j5 ' <<<"$out" | tr -s ' ')" = 'j5 exit 2 1m05s 2 lines /some dir/5' ] || fail "status fields: $(grep '^j5 ' <<<"$out")"
[[ $(grep '^j7 ' <<<"$out") == *' died '*' 2 lines '* ]] || fail "status died: $(grep '^j7 ' <<<"$out")"
[[ $(grep '^j8 ' <<<"$out") == *' none '*' 0 lines '* ]] || fail "status none: $(grep '^j8 ' <<<"$out")"
[[ $(grep '^j9 ' <<<"$out") == *' running '* ]] || fail "status running: $(grep '^j9 ' <<<"$out")"
[ "$(JOB_DIR=$many "$job" status j5)" = "$(grep '^j5 ' <<<"$out")" ] || fail "status of one job differs"
rm -rf "$many"
[ -z "$(JOB_DIR=$many "$job" status)" ] || fail "status without a job folder: $(JOB_DIR=$many "$job" status 2>&1)"
run 0 log bad 5
[[ $out == oops ]] || fail "log: $out"

# reap finds a planted wait loop in an agent shell and leaves other shells alone (only this test's processes).
mark=job_test_$$
bash -c ": shell-snapshots $mark; until false; do sleep 1; done" &
loop=$!
bash -c ": shell-snapshots $mark; sleep 30" &
other=$!
planted+=("$loop" "$other")
sleep 0.3
out=$(REAP_AGE=0 REAP_ONLY=$mark "$job" reap)
[[ $out == *"pid $loop,"* ]] || fail "reap missed the loop: $out"
[[ $out == *"pid $other,"* ]] && fail "reap listed a plain shell: $out"
REAP_AGE=0 REAP_ONLY=$mark "$job" reap --kill >/dev/null
sleep 0.3
kill -0 "$loop" 2>/dev/null && fail "reap --kill left the loop"
kill -0 "$other" 2>/dev/null || fail "reap --kill killed a plain shell"

# reap lists an Xvfb whose parent is not xvfb-run and kills it; an Xvfb under an xvfb-run parent stays. The fake
# servers are scripts named Xvfb and xvfb-run, in a folder named after the mark.
fake=$(mktemp -d)/$mark
mkdir -p "$fake"
printf '#!/bin/bash\nsleep 30 &\nwait\n' >"$fake/Xvfb"
printf '#!/bin/bash\n"$@" &\nwait\n' >"$fake/xvfb-run"
chmod +x "$fake/Xvfb" "$fake/xvfb-run"
"$fake/Xvfb" :77 &
orphan=$!
"$fake/xvfb-run" "$fake/Xvfb" :78 &
owner=$!
planted+=("$orphan" "$owner")
sleep 0.3
owned=$(pgrep -P "$owner" -x Xvfb)
out=$(REAP_ONLY=$mark "$job" reap)
[[ $out == *"pid $orphan,"* ]] || fail "reap missed the orphaned Xvfb: $out"
[[ $out == *"pid $owned,"* ]] && fail "reap listed an Xvfb of a live xvfb-run: $out"
REAP_ONLY=$mark "$job" reap --kill >/dev/null
sleep 0.3
kill -0 "$orphan" 2>/dev/null && fail "reap --kill left the orphaned Xvfb"
kill -0 "$owned" 2>/dev/null || { ps -o pid,ppid,stat,args -p "$owned,$owner"; fail "reap --kill killed the Xvfb of a live xvfb-run "; }
kill "$owner" 2>/dev/null
rm -rf "$(dirname "$fake")"

if [ $fails -gt 0 ]; then
	echo "job_test: $fails failed"
	exit 1
fi
echo "job_test: ok"
