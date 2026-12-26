# Windmill sails turn

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-18, size S, prio low, needs nothing first.

## Idea

The smock mill north of Laumkiemis's barns ([village-props](village-props.feature.md)) stands with its four lattice
sails still in an X. A mill whose sails turn slowly reads as alive from the village and from the hill fort road.

## Plan

Decided (2026-12-18): the sails are their own model, baked as MD3 frames; no skinned `.glb`, no new spin system.

* What the engine already does: a decor MD3 with several frames loops them on the game clock, blended between
  frames (`AnimatedModel` loop defaults on; `Standing::playback`, `Advance` in `world_scene.cpp`), shadows too. Only
  its speed is fixed: `speed` 1, 1/25 frame per 100 ms step, far too slow.
* Split `windmill` in `tools/blender/models/village.py`: `windmill` keeps the base, tower, cap, windshaft and hub
  (static, one frame, the box); `windmill_sails` is the four sails (and the hub's front, so the turning part looks
  whole), its origin the mill's own (the ground at the tower's middle), so both lines in `region.map` carry the same
  X Z yaw. Its frames: a quarter turn round the windshaft's axis (the four sails repeat every 90 degrees), 12 frames,
  the last one short of 90 so the loop has no doubled frame. Export the frames as `md3_export.py` does for a clip
  (shape keys or a keyframed rotation, frame_start/frame_end). Sails only: a few hundred KB, not the whole mill per
  frame.
* decor.tsv: a `windmill_sails` row, name `Windmill`, box `none` (the base's box blocks; the sails stay above the
  party: a sail pointing down clears the ground by 2.8 m); a new optional `speed` column (frames a second; empty: the
  model's default) read into `DecorRow` and given to the model (`setSpeed` takes speed in 1/25 frames per step: convert),
  documented in the table's header. About 8 turns a minute: 12 frames per quarter turn at ~6.4 frames a second.
* `region.map`: `decor windmill_sails 186 194 yaw 25` beside the mill's line. `bin/mapcheck` and `--boxes` unchanged.
* Unit test: the `speed` column parses (and a bad value is a table error), in the decor table tests.
* The post mill (`windmill_post`, Slavic or Germanic villages, placed nowhere) keeps its still sails: its sail down
  would reach 1.2 m (hub 7.4 m, sails 6.2 m), under the party's 1.8 m; split it the same way when it is first placed,
  its trestle raised or its sails shortened.

## As built

* `tools/blender/turn_sails.py` cuts the committed whole mill (`windmill`, `windmill_post`, now placed nowhere) into
  `<name>_still` and `<name>_sails`: no new bake, so texture, normal map and detail stay the approved ones. The decor
  ids `windmill` and `windmill_post` draw the still part; `windmill_sails` and `windmill_post_sails` are lines of their
  own at the same place on all five regions with a mill and on test-buildings.
* First play-test (the user, 2026-12-26): the sails turned a quarter, then jerked back. The loop was a quarter turn, and
  the game blends the last frame into the first corner by corner, so each sail swung back 82 degrees in one frame's
  time; still shots did not show it. Now 48 frames of a whole turn, the same speed; a unit test compares the step from
  each frame to the next, the last to the first too.
* The four sails are one sail four times (same texels). The hub stays with the mill:
  its ten sides do not repeat every quarter turn.
* Smock mill: the sails' axis rises 5 degrees to the front. Upright, a sail pointing down cut into the tower, wider at
  its foot. Lowest point 2.6 m.
* Post mill: its sails 16 % shorter and narrower, lowest point 2.02 m (it was 1.0 m), over the party's 1.8 m; the ground
  before the three placed ones is level (2.04 m left).
* They turn clockwise seen from the front, the lattice behind its stock; 6.7 frames a second, 8.4 turns a minute.
* The sun's shadow maps have no cache, every caster is drawn each frame: a turning one costs what a still one does.

| | before | after (still + sails) |
|---|---|---|
| smock mill, triangles | 1856 | 848 + 1008 |
| post mill, triangles | 2336 | 1568 + 768 |
| draw calls a mill, a pass | 1 | 2 |
| `tests/bench/mill.txt`, draw calls a frame | 1208 | 1212 |
| texture | 1024, one | the same picture, loaded once per part |
| frames in memory (positions, normals) | 1 | 48: about 2.3 MB (smock), 1.8 MB (post) |

## Play-test

* `bin/game --play tests/play/windmill-sails.txt`: start on the hill fort road facing the mill (as village-props's).
* The sails turn slowly and evenly, about 8 turns a minute, the hub fixed on the cap; no jump or stutter where the loop
  starts over; tower and cap stay still.
* Their shadow on the ground turns with them.
* Kernavė's post mill (Slavic quarter): walk under its turning sails, they pass over the party's head.
