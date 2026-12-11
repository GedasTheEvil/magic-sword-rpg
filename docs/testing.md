# Tests

Unit tests of the library code, and headless shots of the running game. Scenario scripts (a script drives the game,
takes screenshots and checks values, as dungeon-crawl's `tests/scenarios/`) come with plan
[scenario-runner](plan/scenario-runner.tooling.draft.opus.md).

## Unit tests

[doctest](https://github.com/doctest/doctest) (one header, `external/doctest/doctest.h`). `tests/unit/*_test.cpp`
link `build/librender.a`, `build/libmodel.a` and `build/libbase.a` only: no window, no GL context (`gl_core_test.cpp`
checks `Mat4`, `MatrixStack`, `Batch` and the wide lines on the CPU). Besides them the audio mixer
(`src/audio/mixer.cpp`, SDL3) for `mixer_test.cpp`, on SDL's dummy driver (silent). `make unit` builds `bin/unit` and
runs it in parallel shards (`tools/unit_shards.sh`: one seeded random order cut into windows, each shard through the
load gate; a failed shard's output in full, then one summary line). Every test case runs once, in one shard, in its own
process with other cases: a test must not depend on another one's state or order, and a file it writes needs its own
path. `make unit-serial` runs `bin/unit` in one process; `bin/unit -tc="*clip*"` runs the matching test cases. A new
file in `tests/unit/` is picked up by the makefile.

Test the rules there first: a rule (combat, skills, the party, the maps) lives in a GL-free library so a unit test
reaches it. A scenario is for what needs the game running (drawing, timing, input).

## Map check

`bin/mapcheck [-v] MAPDIR...` (plan map-check, design.md Maps, Check details): every map playable, the body moved by
the movement itself. `make check` runs it on `content/maps/`: no error and no warning on a shipped map. The broken maps
in `tests/maps/` are `tests/unit/map_check_test.cpp`'s (a one-way drop, a door behind its own switch, links without a
way back, an arrival in a crawlspace); `bin/mapcheck tests/maps/*` shows their errors.

## Headless shots

`make shot` runs `bin/game --shot tests/out/shot.png` under `xvfb-run` (a few frames, then the last one to the PNG,
then exit); `make shot OUT=path.png` writes elsewhere. Read the PNG to see the change. A map from above: `python3 tools/map/render.py content/maps/NAME` writes
`tmp/map-NAME.png`. `bin/model-viewer ... --shot DIR`
does the same for one model's frames ([modeling.md](modeling.md#tools)).

## Play by hand

`./Play` or `bin/game` from the repo root: the party creation screen (plan party-create; Accept or Enter starts with
the party made), then the test region (`content/maps/test-region`). Any flag below but `--size`, `--ui-skin`,
`--no-sound` and `--frames` skips the screen (the default party), as `--quick` does; `--create` shows it even so (with
`--shot`: a shot of it). `--map DIR` another region,
`--at X Z` and `--yaw DEG` a place in it (also with `--shot`), `--use` uses the door in reach or takes a dialog's
first option after the first frame (with `--shot --frames 6`: the building screen, the map behind a door, the
neighbour after the travel prompt), `--no-sound` silent (`--shot` is too). Keys: W S or up and
down walk, left and right turn, A D turn (free look: strafe), Q E strafe, Shift runs, Space jumps, Page Up and Page
Down look, End looks ahead, Tab switches free look and the fixed camera (the right mouse button held looks), 1 to 4
select a character (or a click on its portrait), a click on the selected one's portrait or I opens its screen (drag items
in its grid, onto its doll, onto a portrait; a portrait shows that character), C opens the spellbook (or its button),
Escape closes them, else quits. `--character N` starts on character N's screen (1 to 4), `--skill N SKILL RANK` gives
character N a skill at a rank for a play-test (`--skill 1 plate expert`). `--without ITEM` takes an item from the party (a locked door without its key: `--without crypt_key`); with `--use`, a switch or a mover's face in reach is used too (`--frames 120` to see it move). Portraits (plan portraits): H hurts the
selected character by 3 (a debug key until combat), `--hurt N HP` hurts character N after the first frame (`--shot
--frames 3`: its hurt face), `--condition N CONDITION` sets a condition (`--condition 2 poisoned`).

## Output

`tests/out/` (not tracked): shots and, later, scenario results. `game.log` in the repo root: the last run's log.
