# Unit test sources compile with -O1

Status: solved 2026-12-24. Was: draft 2026-12-24, size S, needs nothing first.

No behaviour of the game changes and tests cover it: may be implemented without the user.

## Problem

The unit test sources (109 of the 264 compiled files, 24,000 lines) compile with the game's `-O3`. CPU seconds of one
compile, 2026-12-24:

| Test | -O3 | -O1 |
|---|---|---|
| `fight_state_test` | 22.1 | 15.4 |
| `magic_test` | 21.6 | 13.0 |
| `talk_options_test` | 16.9 | 11.4 |
| `quests_test` | 16.2 | 10.7 |
| `order_shops_test` | 5.3 | 3.4 |

A change to `src/world/tables.h` recompiles 85 of them, one to `src/rules/character.h` 62.

## Plan

* A rule or a target-specific `CXXFLAGS` in the makefile for `$(BUILD)/tests/unit/%.o`: `-O1` in place of `-O3`, all
  else the same. The libraries under test keep `-O3`: the tests run the game's own objects. Not `-O0`: hardly faster
  than `-O1` on small files, and the test loops get slow.

## Must not change

The flags of `src/` and `tools/`, the number of tests and assertions, their results.

## Check

* `make unit`: the same count of cases and assertions, all passed; its time before and after here (at most 20 %
  longer).
* `touch src/world/tables.h && make NO_CCACHE=1`, before and after, on an otherwise idle machine; both numbers here.

## Saves

About a third of the tests' compile time, for every plan that changes a header. Works together with
[gate-cache-hits](gate-cache-hits.tooling.md) (same makefile, do them one after the other).

## Risk

Low. An inline function that both a test and a library use is linked once, perhaps from the test's `-O1` object: only
`bin/unit` is affected, never the game. A test that compares floats exactly could show a last-bit difference; fix that
test with `doctest::Approx`.

## Result (2026-12-24)

* CPU seconds of eight test sources compiled in turns (load 8 to 19): 116.7 with `-O3`, 64.7 with `-O1`. `fight_state_test`
  35.0 and 21.5, `magic_test` 25.8 and 9.0, `talk_options_test` 9.4 and 6.6, `quests_test` 9.4 and 5.6.
* `make unit`: 862 cases, 410356 assertions, all passed, the same before and after; CPU 25.1 s before, 23.0 s after.
* `make -n`: the 109 test sources have `-O1`, the other 153 compiles `-O3`.
* Not measured: the whole `tables.h` rebuild. With five lanes at work it was stopped after 7 minutes, still in the
  `-O3` half; its wall time would have shown the other lanes, not the flag.
