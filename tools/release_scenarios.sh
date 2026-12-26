#!/usr/bin/env bash
# The release run (plan solved-scenarios): every solved scenario, tests/scenarios/solved/*.txt, before a release tag (a
# version without "-dev"), as `tools/plan.py solve` says beside the tag command. They run neither in `make check` nor at
# a push, so this is where a script that rotted is seen. About 43 minutes for 232 scripts on a shared, busy machine,
# so start it as a job:
#
#   tools/job.sh start solved -- tools/release_scenarios.sh
#   tools/job.sh wait solved 100        (again while it exits 124; the failed ones are at the end of its log)
#
# Usage: tools/release_scenarios.sh [scenario.txt ...]   (default: all the solved ones; paths from the repo's root)
# Builds first (the games run the built binary), then tools/run_scenarios.sh with SCENARIO_TIMEOUT=300 (unless set).
# Ends with each failed script and its first FAIL line (else its exit code), and exits with the runner's code: 0 all
# passed, 1 one failed, 2 a script that does not exist (nothing run). RELEASE_BUILD overrides make (tests; empty: no
# build).
set -u
cd "$(dirname "$0")/.." || exit 2

scenarios=("$@")
[ ${#scenarios[@]} -gt 0 ] || scenarios=(tests/scenarios/solved/*.txt)

build=${RELEASE_BUILD-make}
if [ -n "$build" ]; then
	bash -c "$build" || {
		echo "release_scenarios.sh: build failed" >&2
		exit 1
	}
fi

out=$(mktemp)
trap 'rm -f "$out"' EXIT
SCENARIO_TIMEOUT=${SCENARIO_TIMEOUT:-300} tools/run_scenarios.sh "${scenarios[@]}" 2>&1 | tee "$out"
code=${PIPESTATUS[0]}

# The runner prints "== PATH", the game's lines, "   exit N" when not 0. A script that ran again has two blocks: the
# last one counts.
awk '
	/^== .*\.txt( \(.*\))?$/ { name = $2; if (!(name in seen)) order[++n] = name; seen[name] = 1
		first[name] = ""; status[name] = ""; next }
	/^== / { name = ""; next }
	name == "" { next }
	/^FAIL line / { if (first[name] == "") first[name] = $0; next }
	/^   exit / { status[name] = $2 }
	END {
		for (i = 1; i <= n; i++) if (status[order[i]] != "") failed++
		if (!failed) exit
		printf "release_scenarios.sh: %d of %d failed:\n", failed, n
		for (i = 1; i <= n; i++) {
			s = order[i]
			if (status[s] != "") printf "  %s: %s\n", s, first[s] != "" ? first[s] : "exit " status[s] ", no FAIL line"
		}
	}
' "$out"
[ "$code" -ne 0 ] || echo "release_scenarios.sh: ${#scenarios[@]} of ${#scenarios[@]} passed"
exit "$code"
