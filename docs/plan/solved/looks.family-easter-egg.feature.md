# Easter egg: a father and two sons by the lake

Status: solved 2027-01-02 (play-tested by the user). Was: implemented 2027-01-02, waiting for the user's play-test. Was: draft 2026-12-28, size M, needs nothing first.

## Idea

The user, 2026-12-28: an easter egg, people with faces similar to the user's family, under their own first names, in
any Baltic region. Three Balts: Gediminas (38) and his sons Laurynas (17) and Arnas (12).

References: `docs/plan/references/family/`. Local only (git-ignored): never commit them, never use them or a crop of
them as a texture.

| Picture | Shows | Use it for |
|---|---|---|
| `me-and-kids.jpg` | all three, front, today; the faces are small (800x533 in all) | the family photo: age, build, heights, hair and beard of all three; the only one of the sons |
| `profile-2018-2.JPG` | Gediminas, 2018, large and sharp, head turned a little, a smile | his features: eyes, nose, mouth, ear, hair line, where the beard grows |
| `profile-2018.JPG` | Gediminas, 2018, the man in front (the others are strangers: ignore them), calm | his calm look, jaw and cheeks |
| `image_2019_05_27T13_00_50_440Z.png` | Gediminas, 2019, head turned and tilted, eyes to the side, overexposed | nose and chin from another angle; not for colours |

The user added the last three on 2026-12-30 ("a bit younger"). Take the shape of the features from them, but the
age, the fuller face, the shorter hair and the beard from the family photo.

The user, 2026-12-28: "not a cut-out of the pictures, but make the models as close to the face as it's reasonable." So the
likeness is the point of this plan: modelled faces, recognisable at once, not villagers with the right hair colour.

## People

Three new `ROSTER` entries in `tools/blender/models/villagers.py` (no `people`: Baltic), `walker=True`, each its own
model: a shared one would lose the likeness. Starting values, then tune by eye against the pictures:

| Id | Place in the family photo | age | Build | Face | Hair |
|---|---|---|---|---|---|
| `gediminas` | middle | 0.6 | broad, heavy, strong shoulders | broad and round, full cheeks, calm look | dark brown, very short, high forehead; short goatee and thin moustache, stubble on the jaw |
| `laurynas` | right | 0.32 | tall, slim, the tallest of the three | long and narrow, straight nose, slight smile | dark brown, short, a short fringe; no beard |
| `arnas` | left | 0.21 | a boy, a head shorter | round, soft cheeks, a smile | light brown to dark blond, short, fringe to one side; no beard |

* Eyes: light, blue-grey; check on the pictures (Gediminas: `profile-2018-2.JPG`).
* Clothes: the game's, not the photo's: white linen shirts with the red trim ([design/setting.md](../../design/setting.md), Clothing).
* Heights: Gediminas about 1.80, Laurynas about 1.86, Arnas about 1.52 (guesses from the photo).
* Portraits: `tools/portraits.py --npcs`. Walkers: `tools/blender/models/villager.py`; model names are generic by its
  rule (`boy_1` is taken).

## Likeness

* Shape by MPFB's face targets (`data/targets/`: head, forehead, eyebrows, eyes, nose, mouth, ears, chin, cheek, neck; about
  290). Most villagers use 2 or 3; here set every feature that differs from the photo, left and right apart where the face is
  uneven. The table's words are only the start.
* The Baltic base targets lie under the person's own (`doll_body.PEOPLES`): counter them where the photo differs (the mouth's
  width, the cheekbones, the nose).
* Order: head outline and jaw, then the spacing of eyes, nose and mouth, then each feature, then hair line, brows and beard,
  then skin and eye colour. Outline and spacing carry most of a likeness.
* Compare at each round: a render at the photo's angle and crop beside the photo, in `tmp/` (git-ignored). Measure ratios on
  both (face width to height, eye distance, nose length, mouth width, chin height) instead of judging by eye alone.
* Gediminas: compare with the family photo and both 2018 pictures each round, each at its own angle: a face that fits only
  one of them is wrong in depth (nose, brow, chin). The sons have one front view: their depth is a guess, keep it mild.
* Hair and beard: the nearest MPFB assets; if none gives Gediminas' goatee with short stubble round it, combine a small beard
  asset with painted stubble (design.md, Hair).
* Expression: the calm look and the two slight smiles belong to the likeness; small mouth targets (`mouth-angles-up`), if
  the neutral portrait allows it.
* The portrait is where the likeness counts most. The walker takes the same head; raise its `verts` (default 2400) if the
  decimate loses the face.
* Reasonable: stop when a round no longer brings it visibly closer. No sculpted heads, no new face system.
* The user judges it: show the three portraits beside the pictures before building camp and talk.

## Place

Pagirys, the shore of Laumežeris (centre 170, 392, radius 40) across the water from the pier (about 202, 367): the
south-west side, off every road and path. The player finds them only by walking round the lake. No quest, map note or
villager points there.

* Three `walker` lines standing close together (`yaw` to the water or to each other), Gediminas in the middle as in the photo.
* A small camp from decor that exists: `camp_fire_old`, `bench`, a `boat` at the water. No new decor models.
* No monster's wander or chase area reaches the camp; it stands clear of the bog and the hummock.

## Talk

`npcs.tsv` rows and `content/talk/laumkiemis/{gediminas,laurynas,arnas}.txt`, a greeting and one or two topics each.
Warm and light, a wink at the maker without breaking the world. Proposal:

* Gediminas ("a father"): he knows this land as if he had laid every stone and tree of it himself. "If you find a hole
  in the world, tell me. I will mend it in the evening."
* Laurynas ("the elder son"): dry humour about his father, who says "one more small thing" and is gone until night.
* Arnas ("the younger son"): wants to hear about the party's monsters, asks which one was the biggest.
* Never in the game or its files: the surname, exact ages, or anything else about the real people.
* No trade, reward, quest or hire; `fights` stays empty.

## Checks

* Unit test (plan family-easter-egg): the three rows load, each has its portrait and a talk that parses, and Pagirys places
  each once.
* `bin/mapcheck` clean on Pagirys.
* A shot of the three walkers together, compared with the family photo, before the plan is moved.
* `docs/design.md`: one line under Pagirys, so no later plan builds over the spot.

## Open

* More pictures of Laurynas and Arnas (larger, one turned to the side) would help their likeness; not blocking.
* The talk is a proposal: real family jokes from the user would be better.

## Built

2027-01-02. The user judged the portraits in rounds: Laurynas and Arnas accepted ("last picture of round 5 is OK"), Gediminas without an objection.

* A third child was tried and dropped again: the user liked none of the renders.
* Camp at (139, 427); the boat floats at (146.5, 420.5). Portraits with the lake behind them (`media/textures/scenes/lake.png`, a game shot).
* New: strand hair (`doll_strands.py`), face options and `pose`, `soft`, `scene`, `baked` in `villagers.py`, the fit tool `tools/face_fit.py`; how and
  what failed: [modeling.md](../../modeling.md#a-real-persons-face).
* Decisions for every new NPC (the user, 2027-01-02): turned heads, a place behind them; written into [people.md](../../design/people.md#portraits) and
  [modeling.md](../../modeling.md#a-new-npcs-portrait), tried on Vaidotas, Zieda and Rimgailė too. The blind critic stays out: a new NPC has no photo to be held to.
* Likeness by a face recogniser (below 0.6 the same person): Gediminas 0.54, Laurynas 0.72, Arnas 0.70. Blind critics gave at most 3 of 10.
* The walkers keep hair, beard and build; at their size the face is only hinted at. The talk is the agent's.

## Added

* The user, 2027-01-02: the three idled in step, as if dancing. Every villager now starts its clips at a frame of its own and idles up to 12 % faster or slower
  than the next (`Villagers::dress`, `IDLE_PACE_PERCENT`), so no two fall in step again.

## Play-test

* Start by the camp on the lake's far shore: three people stand together, the father in the middle.
* Talk to each: does the portrait look like him? Does the walker?
* Watch them for a while: does each stand and look about in his own time?
* Read the topics: anything that does not sound right?
