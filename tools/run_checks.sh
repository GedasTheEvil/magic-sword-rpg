#!/usr/bin/env bash
# Runs independent check commands at the same time (plan check-plan-stage-parallel; tools/check_stages.sh, stage plan).
#
#   tools/run_checks.sh [-j N] CMD...
#
# Each CMD is one string of shell code; at most N run at once (default 12), started in the given order: put the slow
# ones first. Every one runs to its end, also after another failed. The outputs are printed in the given order when all
# have ended, then the failed commands by name. Exits 1 when one failed.
set -u
limit=12
if [ "${1:-}" = -j ]; then
	limit=$2
	shift 2
fi
[ $# -ge 1 ] || {
	echo "run_checks.sh: no command" >&2
	exit 2
}
out=$(mktemp -d) || exit 2
trap 'rm -rf "$out"' EXIT

i=0
for cmd in "$@"; do
	while [ "$(jobs -rp | wc -l)" -ge "$limit" ]; do wait -n; done
	(
		bash -c "$cmd" >"$out/$i.out" 2>&1 </dev/null
		echo $? >"$out/$i.code"
	) &
	i=$((i + 1))
done
wait

failed=0 i=0
for cmd in "$@"; do
	cat "$out/$i.out"
	code=$(cat "$out/$i.code" 2>/dev/null || echo 'none, killed?')
	if [ "$code" != 0 ]; then
		failed=1
		echo "run_checks.sh: failed (exit $code): $cmd" >>"$out/failed"
	fi
	i=$((i + 1))
done
[ $failed = 0 ] || cat "$out/failed" >&2
exit $failed
