## Process
After writing the code, run `make check`: it builds, fixes links to moved plans, lints the plans and tests the tools,
formats, checks the format, runs tidy on the changed files and the unit tests. Never format by hand: `make format` does
it. Every warning `make tidy` prints is yours (the tree has none): fix it. Code style, false positives:
[docs/development.md](docs/development.md#code-quality-tools).
Where is X: `tools/where.py <term>...` (rows of [docs/where-is-x.md](docs/where-is-x.md); never read it whole).
Waiting for a long command: `tools/job.sh start NAME -- CMD`, then `tools/job.sh wait NAME 3600` with
`run_in_background` (you are told once, when it ends; `start` says how long that kind usually takes). In the foreground
only what ends within 100 s: `tools/job.sh wait NAME 100`, again while it exits 124. A subagent with other work does the
same (it is told of its background command's end while it works); one with nothing else to do waits in the foreground
(not tested: whether it is woken after ending its turn). Never write an `until`/`while ... sleep` loop (a hook blocks it);
a shell that seems to hang: [docs/stuck-processes.md](docs/stuck-processes.md). Before you report "nothing running": `tools/job.sh reap`.
Before vs after (a number, a test, a scenario without your change): `tools/baseline.sh 'CMD'` runs CMD on HEAD (`-r REF`
for another commit) in `tmp/baseline`, with no `git stash` and no worktree (the permission check blocks those).

## The game
A first-person party RPG in the spirit of Might and Magic 6 to 8. What it is and the decisions taken so far:
[docs/design.md](docs/design.md), an index: read only the file of `docs/design/` you need. A design question the doc does not answer is the user's: ask, then write the answer
into the doc. Do not copy names, characters, maps, art, text or music from those games: the world and its content are
our own.

## Origin
The engine, the tools, the models and these docs were forked from `~/Apps/game-dungeon-crawl` (plan engine-bootstrap).
That repo is read-only from here: copy from it when a part is needed (say which plan), never edit it. Its docs and plans
show how a part was built and why; a solved plan there is a good first read before porting its code.

## Glossary
Unsure of a term, or naming a new thing: grep [docs/glossary.md](docs/glossary.md) (one row per term, no need to read it all). Add new terms there.

## Testing
Unit tests (`tests/unit/`, doctest) for every rule; reference: [docs/testing.md](docs/testing.md). To see the game,
`make shot` writes its first frames to `tests/out/shot.png` headless; read the PNG.
Any run of `bin/game` or `bin/model-viewer` by an agent must be headless and bounded:
`xvfb-run -a timeout -k 5 N bin/game --no-sound ...`. Put `timeout` inside `xvfb-run` (outside, it kills only the
wrapper and the game lives on), with `-k` (the game ends on SIGTERM only between frames, not while it loads). Keep
`--no-sound` (`--shot` implies it), or the user hears it.
Maps: no error and no warning from `bin/mapcheck` on any shipped map (`make check` runs it on `content/maps/`; `-v`
for its notes; rules: [design/maps.md](docs/design/maps.md), Checks).

## Scenario tests
To check behaviour or a picture in the running game, write a script (`tests/scenarios/<name>.txt`: `map`, `at`,
`party`, `give`, then `walk`, `turn`, `wait`, `key`, `click`, `shot`, `expect`) and run `make test SCENARIO=...`
(headless, silent, virtual clock; result and shots in `tests/out/<name>/`). A plan's play-test start:
`tests/play/<slug>.txt`, played with `bin/game --play ...`. Commands, fields, output:
[docs/testing.md](docs/testing.md#scenario-tests). Rules go to unit tests first.

## Media groups
Files in `media/` and `content/` lie in group folders (`media/textures/inventory/weapons/dagger.png`,
`content/maps/regions/pagirys/`); code and tables name them without the group. A new file goes into its group (`git mv`);
the groups and rules: [development.md](docs/development.md#media-groups) (`tools/media_check.py` checks them).

## UI screens
Every screen shares one look (`src/render/ui_draw.h`). Canvas, parts, colours, fonts: [docs/ui.md](docs/ui.md).

## Modelling
Models are built procedurally in Blender Python scripts, with Blender 5 only (never the system `blender`). Making one
(Blender path and MCP, steps, tools, format conventions): [docs/modeling.md](docs/modeling.md). The monsters and
characters reused from dungeon-crawl are listed in [docs/design/monsters.md](docs/design/monsters.md).
Every new animated model is a skinned `.glb` ([skeletal models](docs/modeling.md#skeletal-models)), never MD3.

## Quests
Build long quests in stages: each stage has its own goal, pays its share of the experience, and can be played and tested
before the next one exists; the big reward (a promotion, the award, the gold) comes with the last. A quest that needs something not built
yet (a place, a person, a system) is cut there: that part is a later stage with its own draft, never a reason to hold back the
whole quest. Before writing or changing a quest: [docs/design/quests.md](docs/design/quests.md), Stages.

## Maps
Outdoor regions: `tools/map/region_gen.py` writes a region's first draft once. From then on its PNGs (`heights.png`,
`surfaces.png`) are the source, edited in place with `tools/map/terrain.py` (raise, lower, flatten, smooth, paint):
never generate a region again unless asked, that drops every edit since. See it with `tools/map/render.py`.
Dungeons: `tools/map/dungeon_gen.py` writes an `indoor.map` once from a text of rooms and links; from then on edit the map.
Decor: `tools/map/decor.py scatter` (a forest by surface and area) and `place` (a set such as a farmstead), not by hand.

## Command whitelist
These commands do not need confirmation to run
* make check
* make tidy
* make tidy-all
* make tidy-push
* make complexity
* make tidy-fix
* make format-check
* make unit
* make unit-serial
* make format
* make clean
* make shot
* make

## Plans
Writing, refining, reporting on, implementing or solving a plan: read [docs/plans.md](docs/plans.md) first
(lifecycle, model tags and who implements, draft format, plan names in code, play-test commands, moving to "solved/").
When the user leaves an idea for later, save it with `tools/plan.py new <idea-slug> --kind bug|feature|tooling --model
opus|sonet --size S|M|L Title` (`docs/plan/<idea-slug>.<kind>.draft.<model>.md`). Never rename or move a plan by hand:
`tools/plan.py move <slug> ...`. "Draft status": `tools/plan.py status`; "what next": `tools/plan.py next`; a plan by
topic (also solved): `tools/plan.py find <term>...`; "what do I play-test": `tools/plan.py playtest`; the user's
play-test reply: `tools/plan.py verdict`. Then read only the drafts you weigh.
New draft plans can arrive (and get committed) at any time, also in parallel with other work. They are not blocking:
ignore them, don't stop or change the current task because of them, and don't include them in your own commits.

## Git
In this project, commit your changes yourself when a task is done, without asking (`tools/commit.sh`: check, commit,
trailer, `--push`; [version-control.md](docs/version-control.md)). A commit that only adds or edits plans needs no
check and no tidy (`commit.sh` sees it and skips both). Parallel tasks may run in a git worktree on a short-lived task
branch, without asking. Branches, finishing a worktree task (rebase, merge, cleanup):
read [docs/version-control.md](docs/version-control.md) first.
Opus and Fable models push `main` to `origin` without asking, from the main folder only: after a commit there, or after
merging a worktree task into it, after `make tidy-push` passes. Never push from inside a worktree, never push task
branches, never force-push. Other models still ask before pushing.
This overrides the global "no git actions" and "no worktrees" rules for these steps only.
Still ask before other git actions (rewriting `main` history, config, other branches).

## Version
`.version` is `PROUD.DEFAULT.SHAME` ([development.md](docs/development.md#build-and-run)), with a `-dev` suffix
while any plan is implemented and not yet solved (waiting for the user's play-test). The number goes up when a plan
is implemented (`move ... implemented`, which adds `-dev`), counted from the last version without `-dev`: a bug
SHAME +1, a feature DEFAULT +1 and SHAME 0, once per cycle (0.1.0 + bug: 0.1.1-dev; + feature: 0.2.0-dev; + more
features or bugs: still 0.2.0-dev); tooling: none. Solving (`solve` / `verdict`) changes no number; the solve of the
last waiting plan drops `-dev` (0.2.0). A rejected play-test keeps the version.
Never edit `.version` by hand; `plan.py lint` (make check) fails when `-dev` does not match the plans. PROUD is the
user's alone: never change it (0 until the first release they are proud of).
A version without `-dev` that changed gets a git tag named as it (`git tag -a 0.2.0 -m 0.2.0`, no `v`; `solve`
prints the command) on the `main` commit that carries it (for a worktree task: after the merge), pushed with
`main` (`git push origin main 0.2.0`). No tags for `-dev` versions.
Before the first tag of every ten minor versions (0.70.0, 0.80.0, ...) and of a new PROUD, `tools/release_scenarios.sh`
must pass (every solved scenario, as a job: [testing.md](docs/testing.md#release-run)); `solve` says when. The other
tags need the unit tests alone.
Its section in [docs/release-notes.md](docs/release-notes.md) comes with it, written by `plan.py`: never edit that file by hand.

## Save games
The first save format has shipped (plan save-load): old saves must keep loading in later releases. New saved data
gets a new tag and a default for old saves (the dungeon-crawl rule, plan old-saves-load there); each format version
keeps its fixture in `tests/saves/`. Rules: [development.md](docs/development.md#save-games).
