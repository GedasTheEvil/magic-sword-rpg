# Character portraits with expressions

Status: solved 2026-12-13 (play-tested by the user). Was: implemented 2026-12-11, waiting for the user's play-test. Was: draft 2026-12-11, size L, needs [party-ui](party-ui.feature.md) first.

## Idea

Plan party-ui draws placeholder portraits (a class-coloured silhouette with an initial). This plan gives each class
and sex a real portrait, MM's way, with expressions: the face reacts to what happens (hurt, afraid, poisoned,
unconscious, dead), as the user asked in the party-ui refine (2026-12-11). Our own faces, never MM's.

## Plan

* 8 portraits, tied to no class (user, 2026-12-11): any member may have any of them, all four the same one too.
  Painted 2D, drawn procedurally in code (user, 2026-12-11; not Blender busts).
* Expressions per portrait: neutral, hurt (a hit), afraid, sick (poisoned, diseased), unconscious, dead, stoned; picked
  by the worst condition, a short hurt face on damage. The choice GL-free and unit-tested.
* `Character::portrait` names one (party-create later lets the player pick).

## Choices (implementer, 2026-12-11)

* The painter: `tools/portraits.py` (PIL, numpy, scipy), 3x supersampled soft masks, skin lit as an ellipsoid from the
  upper left, strand-noise hair and beards, painted backdrop and grain; 192 x 192 PNGs (the bar's face is about 170
  pixels at 1080 lines; mipmapped), `media/textures/portraits/<n>/<expression>.png`. The 8: a young man with stubble,
  a young woman with red braids and freckles, an old bald man with a long grey beard and a scarred eye, a dark-skinned
  woman in a headscarf with gold earrings, a bearded man in a nasal helmet, an old woman with a silver bun, a young
  dark-skinned man with curls and a cheek scar, a blonde woman in a green hood.
* The expressions: hurt squeezes the eyes, bares the teeth, a fresh cut and a red edge; afraid wide eyes and raised
  brows, pale, sweat; sick green-grey, half-shut eyes, dark rings, sweat; unconscious shut eyes, the head tilted,
  dimmed; dead the same greyer and bluer on a dark ground; stoned grey stone with grain and cracks, blank eyes.
* The face rule (`src/rules/portrait.h`, tested in `tests/unit/portrait_test.cpp`): weak, poisoned, diseased sick;
  afraid, insane, paralysed afraid; cursed neutral; unconscious, dead, stoned their own. The hurt face shows
  `HURT_FACE_MS` (0.7 s) after any drop of health (`HurtFaces` compares each frame's health with the last), only while
  the face is neutral, afraid or sick. The bar no longer tints the face (the face and the icon say it).
* Nothing deals damage yet: the debug key H hurts the selected character by 3 (`loseHealth`, which also sets
  unconscious and dead), `--hurt N HP` after the first frame, `--condition N CONDITION` at the start.
* The default party's portraits (party_default.tsv): Darius 4 (helmet), Ruta 1 (braids), Gintaras 2 (old beard),
  Egle 5 (silver bun). The creation screen shows the neutral faces (`loadPortraits`).
* The character's screen shows its face left of the title.

## Change (2026-12-12, plan inventory-screen round 3)

* The user's word: the portraits are now rendered from the paper doll's MPFB figures, replacing the painted faces
  (the plan's "not Blender busts" is superseded). `tools/blender/models/portrait_bust.py` renders each figure's head
  and shoulders, one framing for all (straight at the face, `VIEW_H` 0.33 m tall); `tools/portraits.py` runs it and
  finishes each: the painted backdrop, a brushy filter (mode filter), the colour looks, 192 x 192 as before.
* The expressions from MPFB's expression targets (`LOOKS`): hurt squints, the brows down, the mouth pulled; afraid the
  eyes wide, the brows raised, the mouth open; sick half-shut eyes, the mouth down, green-grey; unconscious and dead
  the eyes shut, the mouth slack, the head tilted (the rig's neck), dead grey on a dark ground; stoned the neutral
  face in stone with cracks. The face rule and the file layout are unchanged.
* Gone with the painted faces: the hurt face's cut, the sweat drops, the freckles and the scars.
* Portrait 4 has no helmet (short black hair), the user's word in the inventory-screen play-test.

## Play-test

`bin/game --quick --condition 2 poisoned --condition 3 afraid`

* The four members show painted faces; Ruta looks sick, Gintaras afraid, with their condition icons.
* Press H: the selected character's face winces (hurt, red edge) for a moment, then back. Keep pressing: unconscious
  (eyes shut, head tilted), then dead (grey, dark).
* Press I: the character's screen shows the same face left of the name.
* `bin/game --create`: the portrait arrows step through the 8 painted faces.
