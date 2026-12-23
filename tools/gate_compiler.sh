#!/usr/bin/env bash
# The compiler behind the load gate, as ccache's prefix command (CCACHE_PREFIX, set by the makefile's compile rules; plan
# gate-cache-hits): ccache runs `gate_compiler.sh COMPILER ARG...` only when it has no cached object, so a cache hit
# never waits at the gate. A file of its own: ccache takes each word of the prefix as a program.
exec "$(dirname "$0")/load_gate.sh" run "$@"
