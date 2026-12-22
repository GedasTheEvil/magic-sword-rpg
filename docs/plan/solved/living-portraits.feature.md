# Living portraits: blinks, glances and yawns at random

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-21, size L, prio low, needs nothing first.

## Idea

The user, 2026-12-21: the party bar's portraits look like dead pictures. They should live: now and then, at random,
a character blinks, glances left, right, up or down, rolls their eyes, yawns. MM6-8's portraits did that too.

Today a portrait is one still PNG per expression (`media/textures/portraits/<n>/<expression>.png`, plan portraits),
picked by `expressionOf` (worst condition, the hurt face for 0.7 s). No idle motion.

## Plan

* **Idle frames, rendered** (`tools/portraits.py`, `tools/blender/models/portrait_bust.py`): new looks next to
  `LOOKS`' expressions, all of the neutral face, same camera, light and finish, so a frame swap shows no jump:
  * `blink_half`, `blink` (`eye-{s}-closure` 0.5 and 1.0);
  * `look_left`, `look_right`, `look_up`, `look_down`, `look_up_left`, `look_up_right`: the whole head turns (the
    user, 2026-12-21), not the eyes: MPFB has no gaze units. `doll_body.tilt_head` already turns `neck02` about the
    face's forward axis; add yaw (about the up axis) and pitch (about the side axis) the same way, about 15 to 20°
    sideways, 8 to 12° up or down; the diagonals both. The camera stays where the neutral face put it (frame it from
    the untilted head, as `tilt` in `LOOKS` does today), else the turn would not show. Check the collar and hair
    follow the neck without a gap (hair fitted after the pose: `doll_hair.fitted`); look down may need the lids a bit
    lower (`eye-{s}-closure` small);
  * `yawn_1`, `yawn_2`, `yawn_3`: `mouth-open` rising to wide, the eyes squeezing (`eye-{s}-slit`/`closure`), the
    brows up, the head back a few degrees at the peak (the `tilt` of `LOOKS`).
  * A 15 to 20° snap in one frame may jump: if it does, a half-turn frame for left and right (`look_left_half`,
    `look_right_half`) played on the way there and back.
  * 11 frames a portrait (13 with the half turns), 24 portraits: 264 PNGs, about 14 MB more at today's 192 px (9 MB now). Agent's call
    whether some frames cost too much; never drop the blink.
  * The 20 NPC portraits (`--npcs`) stay still (building screen, talk box): not in this plan.
* **Idle acts** (a GL-free rule, `rules/portrait.*` next to `HurtFaces`, e.g. `IdleFaces`): a frame sequence with a
  time per step:
  * blink: half, closed, half (about 60, 80, 60 ms); sometimes a double blink;
  * glance (a head turn): one look frame held 0.6 to 1.5 s, a blink half-frame on the way back now and then;
  * head roll (the eye roll's stand-in, an exasperated look): up_left, up, up_right (about 120 ms each), then back
    to neutral; rare;
  * yawn: yawn_1, 2, 3 held about 1 s, 2, 1 (about 2 s in all); rare, more often at night (22:00 to 5:00 game
    time) and when the character is weak (agent's choice whether weak's sick face yawns; see below).
* **When** (tuning constants with the rule, like `HURT_FACE_MS`): each member its own timer and random stream, so
  the four never act in step. A blink every 2 to 6 s; another act every 8 to 25 s (glance most likely, roll and yawn
  rare). Idle acts only on the neutral face (good, cursed): never over the hurt face (hurt cuts an act short),
  sick, afraid, unconscious, dead, stoned. Real (UI) time, the `now` the bar already gets: they keep living in turn
  mode, in the character screen, while the world waits.
* **Drawing**: `PartyHud::draw` asks `IdleFaces` for the frame when `expressionOf` says neutral; `PortraitPictures`
  loads the idle frames lazily like the expressions (`portraitPicture` takes a look name or a wider enum; keep
  `Expression` for conditions, the idle frames a separate enum). A missing idle frame falls back to neutral.
* **Seeded**: the random stream takes a seed, so unit tests and scenarios are repeatable (scenarios run a virtual
  clock). No save data: idle state is never saved.
* **Off switch**: none unless the agent finds a reason (an Options toggle would be a design question for the user).
* Unit tests (`tests/unit/`): an act's frame sequence and timing; neutral only; hurt cuts it; members not in step;
  the same seed the same frames. A scenario with shots at chosen times to see a blink and a glance on the bar.
* Docs: design.md Party (portraits come alive: acts, when), glossary (idle face/act), where-is-x row for portraits,
  modeling.md if the eye turn needs a note.

## As built

* 13 idle frames a portrait, the half turns for left and right among them (an 18° snap in one frame is a jump): `IDLE`
  in `portrait_bust.py`, rendered with `tools/portraits.py --looks idle`. The neutral face rendered anew equals the
  shipped one to the pixel, and the camera is the neutral face's, so only what moves differs.
* Turns: 18° aside, 10° up, 11° down (the lids a little lower), the diagonals 80 % of both. Left and right are the
  picture's. Half a blink is closure 0.35: at 0.5 the eye looked shut already.
* Garments and headgear are cut out of the body by where its vertices stand, so a turned head moved the neckline a
  little and pushed shards out of a veil. An idle frame cuts them by the neutral head (`CUT_BY` in `paper_doll.py`).
* The yawn opens the mouth 0.35, 0.75, 0.85: from about 1 on the inside of the mouth pokes through the cheeks.
* 312 PNGs, 17 MB more.
* The rule: `IdleFaces` in `rules/portrait.*`, tuning in `IdleTuning`. After any act the next blink waits its 2 to
  6 s. Of the acts 12 % are head rolls, 10 % yawns (35 % at night), the rest glances. The head roll goes through the
  half turns.
* A weak character does not yawn: its sick face stays still, as every face but the neutral one.
* `PartyHud` owns the `IdleFaces`, seeded by the clock (a script or `--shot`: always 1). No save data, no off switch.
* Still: the creation screen's, the save slots' and the villagers' portraits.

## Play-test

`bin/game --play tests/play/living-portraits.txt` (the village by day);
`bin/game --play tests/play/living-portraits.night.txt` (23:00: more yawns; the second member poisoned)

* Watch the party bar for a minute: each face blinks now and then, turns its head aside, rarely
  rolls it or yawns; no two in step.
* Frames match: no jump in light, hair or framing between the still face and a blink or a glance.
* Hit a member (key H): the hurt face shows, no blink over it; a sick or unconscious member stays still.
