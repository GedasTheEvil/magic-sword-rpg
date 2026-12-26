#!/bin/bash
# The benchmark (plan perf-tools; docs/development.md, Performance): bin/game --bench on every spot of tests/bench/ (or
# the named ones), one after the other in a window with VSync off, at most about two minutes in all. Writes one
# summary, tests/out/bench/summary.txt: a line a spot, then each spot's table of passes. Leave the window in front and
# the machine idle meanwhile; numbers compare only at the same window size.
# Usage: tools/bench.sh [--size WxH] [SPOT...]     (default 1920x1080; spots: village, forest, hills, dungeon;
#   by name only: walls, mill, the towns medvegalis, belozersk, ritterburg, and night, mist)
#   HEADLESS=1   under xvfb-run, in software: relative numbers only (agents).
# `make bench` builds first.
cd "$(dirname "$0")/.." || exit 2

args=()
if [ "${1:-}" = --size ]; then
	[ $# -ge 2 ] || {
		echo "bench.sh: --size needs WxH" >&2
		exit 2
	}
	args=(--size "$2")
	shift 2
fi
spots=("$@")
[ ${#spots[@]} -eq 0 ] && spots=(village forest hills dungeon)
for s in "${spots[@]}"; do
	[ -f "tests/bench/$s.txt" ] || {
		echo "bench.sh: no spot '$s' (tests/bench/$s.txt)" >&2
		exit 2
	}
done

out=tests/out/bench
mkdir -p $out
if [ "${HEADLESS:-0}" = 1 ]; then
	run=(xvfb-run -a -s "-screen 0 1920x1080x24" timeout -k 5 120)
else
	run=(timeout -k 5 120)
	export SDL_VIDEO_DRIVER="${SDL_VIDEO_DRIVER-}" # set, though empty: the game's own choice, not a script run's x11
fi

done=()
heads=()
failed=0
for s in "${spots[@]}"; do
	echo "== $s"
	if "${run[@]}" bin/game --bench "tests/bench/$s.txt" "${args[@]}"; then
		done+=("$s")
		heads+=("$(head -n 1 "$out/$s.txt")")
	else
		echo "bench.sh: $s failed" >&2
		heads+=("$s: failed")
		failed=1
	fi
done

{
	echo "Benchmark $(date '+%Y-%m-%d %H:%M'), commit $(git describe --always --dirty 2>/dev/null)"
	printf '%s\n' "${heads[@]}"
	for s in "${done[@]}"; do
		echo
		cat "$out/$s.txt"
	done
} >$out/summary.txt
echo "Summary: $PWD/$out/summary.txt"
exit $failed
