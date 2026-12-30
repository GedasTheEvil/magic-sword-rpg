# Rune stone looks by rank: rendered stones, more signs the higher the rank

Status: solved 2026-12-30 (play-tested by the user). Was: implemented 2026-12-30, waiting for the user's play-test. Was: draft 2026-12-29, size M, needs nothing first.

## Idea

The user, 2026-12-29: a better look for the expert, master and grandmaster rune stones. The stone is a Blender model, the
runes are rendered into it. All show the school's (element's) symbol; the rank adds signs from `media/textures/runes/signs/`:

| Rank | Stone | Signs besides the school's symbol |
|---|---|---|
| normal | the cheap one, fine as it is; "perhaps re-rendered as well" | 0 |
| expert | more polished | 1 |
| master | (between the two) | 2 |
| grandmaster | the most expensive looking | 3 |

Today: flat drawings by `rune()` in `tools/textures/spells.py`, `rune_<school>_<rank>.png`, 128 x 128 (2 x 2 cells). Normal for
all seven schools; expert for fire, air, water, earth, body (the same outline, darker, a silver ring). No master or
grandmaster stone exists.

## Which stones exist (the user, 2026-12-30)

Rune stones: the elements up to grandmaster, the self schools up to master; books: the elements up to master, the self
schools up to grandmaster. (The first version of this plan, 2026-12-29, had the self schools without stones from expert
up, Cure Poison aside: a line of 2026-12-15 kept on by mistake, not the user's rule.) So 25 pictures:

| Rank | Schools | Items |
|---|---|---|
| normal | all seven | there |
| expert | all seven | elements and Cure Poison there; the other self ones plan [rune-stones-self-expert](../rune-stones-self-expert.feature.draft.sonet.md) |
| master | all seven | plan [rune-stones-master](../rune-stones-master.feature.draft.sonet.md) |
| grandmaster | fire, air, water, earth | plan [magic-grandmaster](../magic-grandmaster.feature.draft.opus.md) |

All 25 are rendered and shipped here, so the item plans only name them.

## Plan

The points below without "the user" are the agent's proposals.

* **Script**: `tools/blender/models/rune_stones.py` (Cycles, orthographic, transparent, as `ui_icons.py`), run by a small
  `tools/rune_stones.py [--sheet] [NAME...]` through `tools/render.sh`; reuse `fit` of `tools/ui_icons.py`. Same file names and
  size, so no code and no table's `picture` changes. Fixed seed. Light, camera and helpers in a module of their own, shared
  with the books (plan [spell-book-looks](../spell-book-looks.feature.draft.opus.md)); whichever plan comes first makes it.
* **Free hand** (the user: stones and books are both 2 x 2 cells, "a bit of artistic freedom"): outline, tilt and
  arrangement are the implementer's, as long as the stone fills its 2 x 2 cells well.
* **Normal re-rendered too** (the user left it open; recommended): beside rendered stones the flat one looks like another
  game's. Same idea: rough grey river stone, the symbol alone, shallow and painted.
* **Stones**, one per rank, the same for every school (the school is the symbol and its colour):
  * normal: rough, matt, uneven, a chip or two;
  * expert: ground smooth, dark slate, a soft sheen, bevelled edge;
  * master: polished dark stone with fine veins, a regular shape, the cuts filled with silver;
  * grandmaster: near-black, mirror polish, amber veins and an amber inset (the Baltic treasure), the cuts filled with gold.
* **Symbol and signs**: the symbol stays large and in the school's colour (`SIGNS` in `interior_props.py`, the shapes of
  `school_sign` in `spells.py`). The signs are smaller, cut into the stone from the PNGs (their alpha as a bump or
  displacement mask, at a higher resolution from `tools/textures/runes.py` if 64 pixels show steps). Expert: one below the symbol; master: one each side
  below; grandmaster: three in an arc below. Never turned, mirrored or altered (the ugniavijas only in the user's form).
* **Which signs**: fixed per school and rank, never per spell: one look per school and rank, a picture does not tell its spell (the user,
  2026-12-16). Each rank keeps the lower one's and adds one. No moon among these added signs; a moon drawn anywhere on
  a Baltic item is light, never dark: the dark moon is the Saturnians' (the user, 2026-12-29). Few-stroke signs only (no `land_ploughed`, `light_full`). Start:

  | Element | expert | master adds | grandmaster adds |
  |---|---|---|---|
  | fire | fire_cross | sun | ugniavijas |
  | air | bird | winds_cross | sky_fork |
  | water | rain_straight | rain_hill | time_waves |
  | earth | land_crossed | grain | tree |
  | body | snake | grass | - |
  | spirit | bird | star | - |
  | mind | odd_eye | time_knot | - |

  The info box's sign line (`signs` in `runes.tsv`) stays the spell's own.
* **Readable in the grid**: check at the size the inventory draws, not only at 128 pixels. If three signs blur, make them bigger and
  the symbol smaller, before dropping detail elsewhere. Ranks must differ at a glance, without counting signs.
* **Old marks go**: the silver ring and the rank's notches. The expert stones' descriptions in `runes.tsv` say "in a ring of
  silver": rewrite them to the new look.
* Remove `rune()` from `spells.py` so `--only items` cannot paint over the renders; keep `rune_stick` and the books.
* Sheet: `tests/out/rune_stones.png`, the 25 stones by school and rank, at 128 pixels and at the grid's size. Show it to the
  user before the pictures are final.
* Docs: design/magic.md (Learning: the looks), modeling.md (the script's row), development.md, where-is-x.
* Not in it: the master and grandmaster items, rune sticks (plan [rune-stick-looks](../rune-stick-looks.feature.draft.opus.md)), the stones in the shop interiors (`rune_stone` in `interior_props.py`).

## Done

* `tools/rune_stones.py` paints a face mask per stone (red the symbol, green the signs, blue both blurred for the cuts'
  depth), `tools/blender/models/rune_stones.py` builds the rank's stone (a lens on a seeded outline) and sinks the mask
  into its face; `tools/blender/models/item_stage.py` is the shared stage (round area lights, the fill not mirrored, so
  the polished faces stay dark). 25 pictures, `--sheet` writes `tests/out/rune_stones.png` (at 128 and 72 pixels).
* Signs drawn at 1024 from `runes.py`'s strokes, not the 64-pixel PNGs. Expert signs in chalk, master silver,
  grandmaster gold; the grandmaster's amber bead in a gold bezel sits at the stone's top.
* Left as they were: the normal body, spirit and mind descriptions name the grass snake, a bird and the moon, while their
  pictures show the school's symbol (a figure, a sun, a head) as before.

## Play-test

* `tests/play/rune-stone-looks.txt`: a pack with a normal and an expert stone of each school that has them, books and sticks beside. The
  expert ones look more polished and carry one sign; the ranks and schools are told apart at a glance.
* Right-click a stone: the picture in the info box is sharp, the description fits it.
* `tests/out/rune_stones.png`: master with two signs, grandmaster with three and the most precious stone.
