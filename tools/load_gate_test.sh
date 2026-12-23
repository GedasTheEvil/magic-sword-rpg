#!/usr/bin/env bash
# Tests for tools/load_gate.sh, tools/gate_compiler.sh and tools/render.sh (plans gate-renders, gate-cache-hits); `make check` runs them, a few seconds: the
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

# gate_compiler.sh behind ccache: a real compile goes through the gate, a cached object does not.
compiles() {
	local d="$tmp/ccache" out
	command -v ccache >/dev/null || return 0
	export GATE_DIR="$d/gate" # no job there: the real gate lets the compile start at once
	mkdir "$d" "$GATE_DIR"
	cp gate_compiler.sh "$d/"
	cat >"$d/load_gate.sh" <<-'EOF'
		#!/bin/bash
		echo "$1" >>"$GATE_LOG"
		shift
		exec "$@"
	EOF
	chmod +x "$d/load_gate.sh"
	export CCACHE_DIR="$d/cache" CCACHE_PREFIX="$d/gate_compiler.sh" GATE_LOG="$d/log"
	unset CCACHE_DISABLE CCACHE_RECACHE CCACHE_READONLY
	: >"$GATE_LOG"
	echo 'int f() { return 1; }' >"$d/a.cpp"
	echo 'int f() { return nothing; }' >"$d/bad.cpp"
	gate_calls() { # $1: the calls wanted so far, $2: what for
		[ "$(grep -c '^run$' "$GATE_LOG")" = "$1" ] || fail "$2: $(wc -l <"$GATE_LOG") gate calls, want $1"
	}
	ccache g++ -c "$d/a.cpp" -o "$d/a.o" || fail "a compile behind the gate failed"
	gate_calls 1 "a first compile"
	rm "$d/a.o"
	ccache g++ -c "$d/a.cpp" -o "$d/a.o" || fail "a cached compile failed"
	[ -s "$d/a.o" ] || fail "no object from the cache"
	gate_calls 1 "a cached compile"
	out=$(ccache g++ -c "$d/bad.cpp" -o "$d/bad.o" 2>&1)
	[ $? = 1 ] || fail "a failing compile does not exit 1"
	[[ $out == *nothing* ]] || fail "a failing compile lost its error: $out"
	gate_calls 2 "a failing compile"
	CCACHE_DISABLE=1 ccache g++ -c "$d/a.cpp" -o "$d/a.o" || fail "a compile with ccache switched off failed"
	gate_calls 3 "a compile with ccache switched off"

	# A note the real gate has to write to stderr is not cached with the object: a hit does not repeat it.
	export CCACHE_PREFIX="$PWD/gate_compiler.sh" GATE_NOTE_S=1 GATE_NOTE=/nonexistent/note
	echo 'int g() { return 2; }' >"$d/b.cpp"
	exec 7>"$GATE_DIR/start.lock"
	flock 7
	(sleep 2.5 && flock -u 7) &
	out=$(timeout 20 ccache g++ -c "$d/b.cpp" -o "$d/b.o" 2>&1 7>&-) || fail "a held back compile failed"
	[[ $out == *'held back'* ]] || fail "a held back compile says nothing: $out"
	out=$(ccache g++ -c "$d/b.cpp" -o "$d/b.o" 2>&1)
	[ -z "$out" ] || fail "a cached object repeats the gate's note: $out"
}

# The makefile's compile rules: behind ccache as above, without ccache the gate in front of every compile.
rules() {
	local out n
	unset MAKEFLAGS MAKELEVEL MFLAGS
	out=$(make -C .. -n BUILD="$tmp/build" BIN="$tmp/bin" NO_CCACHE=1 all 2>&1 | grep -e ' -c ')
	n=$(wc -l <<<"$out")
	[ "$n" -gt 100 ] || fail "make -n lists $n compiles"
	[ "$(grep -c '^\./tools/load_gate\.sh run g++ ' <<<"$out")" = "$n" ] || fail "a compile without the gate (NO_CCACHE=1)"
	command -v ccache >/dev/null || return 0
	out=$(make -C .. -n BUILD="$tmp/build" BIN="$tmp/bin" all 2>&1 | grep -e ' -c ')
	[ "$(grep -c '^CCACHE_PREFIX=/[^ ]*/tools/gate_compiler\.sh [^ ]*ccache g++ ' <<<"$out")" = "$n" ] ||
		fail "a compile without the gate behind ccache"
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
(compiles) &
cases+=($!)
(rules) &
cases+=($!)
wait "${cases[@]}"

[ -s "$tmp/fails" ] && exit 1
echo "load_gate_test: ok"
