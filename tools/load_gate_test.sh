#!/usr/bin/env bash
# Tests for tools/load_gate.sh and tools/render.sh (plan gate-renders); `make check` runs them, a few seconds: the
# cases run at the same time, each with its own GATE_DIR.
set -u
cd "$(dirname "$0")" || exit 2
tmp=$(mktemp -d)
export GATE_SAMPLE_S=0.2 MIN_FREE_MB=0 MIN_SWAP_FREE_MB=0 JOBS=4
unset GATE_NOTE GATE_STATS GATE_WAIT_FILE
pids=()
cleanup() {
	kill "${pids[@]}" 2>/dev/null
	wait 2>/dev/null
	rm -rf "$tmp"
}
trap cleanup EXIT
fail() { echo "FAIL: $*" | tee -a "$tmp/fails"; }

# A fake /proc/stat ($1: nice or user): every core busy with that kind of time.
fake_load() {
	local n=0 user nice
	while :; do
		n=$((n + 100))
		user=$n nice=0
		[ "$1" = nice ] && user=0 nice=$n
		echo "cpu $user $nice 0 0 0 0 0 0 0 0" >"$tmp/$1.new"
		mv "$tmp/$1.new" "$tmp/$1"
		sleep 0.02
	done
}
for kind in nice user; do
	fake_load $kind &
	pids+=($!)
done

# $1: the case's name, $2: the load, then the command: run with a slot taken (the gate always lets a first job run).
gated() {
	export GATE_DIR="$tmp/gate.$1" PROC_STAT="$tmp/$2"
	mkdir "$GATE_DIR"
	: >"$GATE_DIR/slot.0"
	exec 8>>"$GATE_DIR/slot.0"
	flock 8
	shift 2
	"$@" 8>&-
}

niced_load_plain_job() { timeout 5 ./load_gate.sh run true || fail "niced load holds a plain job back"; }
niced_load_niced_command() { timeout 2 ./load_gate.sh run nice -n 10 true && fail "niced load lets a niced command start"; }
niced_load_niced_gate() { timeout 2 nice -n 5 ./load_gate.sh run true && fail "niced load lets a niced gate start"; }
plain_load_plain_job() { timeout 2 ./load_gate.sh run true && fail "a plain load lets a plain job start"; }

# The note: once, what it waits for; to GATE_NOTE when set.
note_text() {
	local out
	out=$(GATE_NOTE_S=1 timeout 4 ./load_gate.sh run true 2>&1)
	[ "$(grep -c 'load_gate: held back' <<<"$out")" = 1 ] || fail "not one note: $out"
	[[ $out == *"idle cores (0 of the"* ]] || fail "the note does not name the cores: $out"
	[[ $out == *"largest users: "*"(pid "* ]] || fail "the note does not name the users: $out"
}
note_file() {
	local out
	out=$(GATE_NOTE="$tmp/note" GATE_NOTE_S=1 timeout 4 ./load_gate.sh run true 2>&1)
	[ -z "$out" ] || fail "a note on stderr beside GATE_NOTE: $out"
	grep -q 'held back' "$tmp/note" || fail "no note in GATE_NOTE"
}

# render.sh: one at a time, niced, the thread count first so a -t of the caller's wins.
renders() {
	local first
	export GATE_DIR="$tmp/gate.render" BLENDER="$tmp/blender" LOG="$tmp/log"
	cat >"$BLENDER" <<-'EOF'
		#!/bin/bash
		echo "start $(nice) $*" >>"$LOG"
		sleep 0.5
		echo end >>"$LOG"
		exit 3
	EOF
	chmod +x "$BLENDER"
	./render.sh -b one &
	first=$!
	./render.sh -b two &
	wait "$first"
	[ $? = 3 ] || fail "render.sh does not exit with Blender's code"
	wait $!
	[ "$(cut -d' ' -f1 "$LOG" | xargs)" = "start end start end" ] || fail "two renders at once: $(cat "$LOG")"
	grep -q "^start 1[0-9] -t 4 -b one$" "$LOG" || fail "render.sh's threads or niceness: $(cat "$LOG")"
}

sleep 0.1 # the fake loads' first files
cases=()
for c in "niced_load_plain_job nice" "niced_load_niced_command nice" "niced_load_niced_gate nice" \
	"plain_load_plain_job user" "note_text user" "note_file user"; do
	read -r name kind <<<"$c"
	(gated "$name" "$kind" "$name") &
	cases+=($!)
done
(renders) &
cases+=($!)
wait "${cases[@]}"

[ -s "$tmp/fails" ] && exit 1
echo "load_gate_test: ok"
