# Inventory screen and paper doll

Status: solved 2026-12-13 (play-tested by the user). Was: implemented 2026-12-11, waiting for the user's play-test. Was: draft 2026-12-11, size L, needs [party-ui](party-ui.feature.md) first.

## Idea

From the party-stats grill (2026-12-11): each character carries an inventory grid of their own, MM's way
([design.md](../../design.md#party)); party-stats stores it with the placement and equipping rules. This is the screen:
the grid and the paper doll of [design.md](../../design.md#items) (Items), with drag and drop.

## Plan

* Click a portrait (fixed camera) for the character's screen: the paper doll with the slots, the grid beside it.
* Drag an item within the grid, onto the doll (party-stats' equipping rule: refused when the skill is missing or the
  slot is taken), onto another portrait (into that character's grid).
* The item pictures at their grid cells (`media/textures/inventory/`), the doll anchors from the item tables.

## Done

* `src/rules/character_screen.*` (GL-free, `tests/unit/character_screen_test.cpp`): the layout on the 160 x 100 canvas
  (page above the party bar and its message line, the doll's wells, the 14 x 9 grid), the hit tests, `pickUp`,
  `dropTarget`, `drop` (grid, doll by `equip`, portrait into that grid's first free cell; refused: back where it came
  from, the message line says why), `equipRefusal`, `itemText` (the tooltip).
* `src/game/character_view.*` draws it with the ui parts; `main.cpp`: a click on the selected one's portrait or I
  opens it, a portrait click on it shows (and selects) that character, Escape closes it, Tab (free look) too, the
  party holds still while it is open; `--character N` starts on it.
* Starting items: party_default.tsv's optional `items` column (`giveStartingItems`, checked by bin/tablecheck): Darius
  has the sword, plate armour, knight's plate and leather armour; the others a few things each.

Choices (the agent's, the user away): the doll is framed wells, no figure (art later); a drop anywhere on the doll goes
to the item's slot (a ring to the ring well under the pointer, else the first free); a taken slot refuses, no swap
(MM swaps into the hand); a click on another portrait while closed still selects, only the selected one's opens it.
In design.md (UI).

## Rework (round 1)

* MM7's layout (`characterScreen`): the 14 x 9 grid left, the buttons Stats, Skills, Inventory (red: this page), Exit
  under it, the paper doll's panel right with the name on a label at its top. Exit closes; Stats and Skills say "The
  Stats page is still to come" (drafts character-stats-page, character-skills-page).
* MM6's paper doll, no wells: `tools/blender/models/paper_doll.py` builds one base body in one pose (primitives
  voxel-remeshed), a figure per portrait (head, hair, beard, headgear and tunic colours read from tools/portraits.py's
  FACES), the worn items fitted on that body, and a room (stone wall in a timber frame, plank floor, a torch, a barrel
  and a chest), all from one camera; `tools/paper_doll.py` renders it (Blender 5, Cycles CPU, about 5 minutes) and
  files `media/textures/doll/room.png`, `<n>/figure.png`, `<n>/hand.png` (the right fist, drawn over the held weapon)
  and the item pictures. The doll's picture is 608 x 656 pixels at the grid's scale (64 a cell).
* One picture per item, its doll layer and its grid picture: cropped to whole cells, its top left on the doll's
  picture written to its row's `doll_offset` (the column's new meaning; empty: centred on its slot's place,
  `dollAnchor`). `tools/item_pictures.py` skips such rows.
* Draw order (`dollLayers`): cloak, ranged (on the back), the figure, body, feet, hands, belt, neck, head, off hand,
  main hand, the fist; rings in a column at the panel's right edge. Dropping anywhere on the panel equips (a ring to
  the first free ring); the pointer takes the topmost item whose picture covers the pixel under it (`dollItemAt`,
  `ItemPictures`, GL-free, unit tested with set shapes).
* New items in armour.tsv for the doll's slots: iron helm, round shield, leather boots, leather belt, wool cloak.
* Scenario setup command `wear N ITEM` (docs/testing.md); tests/play/inventory-screen.txt dresses Darius in the full set.

Choices (the agent's, the user away): new worn items need no skill except body armour and shields (MM's way, now
checked by the table reader); the ranged weapon is slung upright on the back;
rings and gloves are not modelled (rings in a column, gloves would be placeholders on the right fist); the weapons
with a game model reuse its mesh and texture (the bronze sword, the bows); the grid stays the shared linen field;
the portrait face by the title is gone (the bar shows it). Doubts: the faces are small (about 70 pixels a head) and
simple.

## Rework (round 2)

* Weapons upright in the hand, blade up, flat side to the camera, shorter on the doll so their pictures keep MM's
  cells (`WEAPONS` in the Blender script: dagger 1 x 2, sword 1 x 4, club, mace and axe 1 x 3, staff 1 x 5, the spear
  1 x 9, the grid's full height (the user's word; `MAX_ITEM_CELLS` 9); the bows upright on the back, 1 x 5); the
  cloak narrower, the pauldrons closer.
* MM8's relaxed pose: arms down, the main hand forward a little with the weapon upright, the shield forearm forward,
  the weight on the right leg, the left knee bent; the whole figure turned 20 degrees (its shield side to the camera,
  `YAW`), the head turned back 11 degrees (`HEAD_TURN`). All figures and worn items re-rendered; the slots' places
  (`ANCHORS`) follow the new fists.

## Rework (round 3)

* The bodies from MPFB2 (MakeHuman for Blender, CC0; `tools/blender/models/doll_body.py`): one reference human (neutral
  sex) gets MPFB's default rig and the one pose; each portrait is its own MPFB human (sex, age, muscle, weight, race,
  head shape: `MACROS`), scaled to 1.8 m, its arms, hands, lower legs and feet the reference's (so sleeves, weapons
  and boots fit all), posed by the reference's rig. The four women have a woman's body (chest, waist, hips); the old
  man and the old woman their age.
* One armour for all 8: the trunk's sections (`TRUNK`) and the joints (`J`) are measured on the envelope, per vertex
  the outermost of the 8 posed bodies, so each piece fits the widest body at each part; boots and the helm are grown
  from the envelope's legs and head; the stand-in (shadows, holdouts) is the envelope's skin.
* The figures: MPFB's skin (the lips and brows painted on it, the stubble too), our eyes on MPFB's eye helpers, hair,
  beards and headgear grown from the MPFB head (a hairline round the head, the mouth bare in a beard), clothes from
  MPFB's tights and skirt helpers: a tunic, a dress-like one to mid-calf for women, trousers and shoes; their edges
  smoothed (`smooth_edges`).
* Portrait 4 (Darius) no longer wears a helmet: short black hair and his beard, on the figure and in the portraits.
* The staff is 1 x 8 (sword 1 x 4, axe 2 x 3: the fists are nearer the camera now, the lengths shortened to keep the
  cells); `ANCHORS` follow the new fists.
* The portraits are rendered from these figures (plan portraits, change note there).

Choices (the agent's): no MPFB asset packs are installed and none were downloaded (the user's word): skins, hair,
eyebrows, eyes and clothes are our own materials and meshes. The packs that would help: MakeHuman's "system assets"
(skins with textures, eyebrows, eyelashes, eyes, hair) and its clothes pack. Freckles and the two scars of the painted
portraits are gone (a vertex colour is too coarse for them).

## Play-test

`bin/game --play tests/play/inventory-screen.txt`: Darius's screen, dressed in the full set:
* MM7's layout: the grid left, Stats, Skills, Inventory, Exit under it, the tall doll panel right; Darius stands in a
  dim room in cloak, knight's plate, helm, boots, belt, amulet, with the sword and the round shield (his face as on
  his portrait). Stats: "The Stats page is still to come"; Exit closes.
* Drag the helm off his head into the grid, then the shield; drop them anywhere on the figure: they go back on.
* Click Ruta's portrait: her figure (red braids, a woman's body in a blue dress); drag the boots, helm and cloak from
  her grid onto her: the same pictures fit her as Darius.
* Darius: no helmet in his face (portrait) nor on his bare figure; a staff (Egle's) takes 1 x 8 cells.
* Drag the plate armour from Darius's grid onto Gintaras's portrait, then onto his figure: "Gintaras has no Plate
  skill", it stays in the grid.

## Play-test feedback

### Round 1 (2026-12-12)

Decided with the user for the rework (2026-12-12):

* A paper doll per portrait (8): the figure's head matches its portrait's face (hair, skin, beard, headgear), MM6's
  way. Armour looks the same on every body (MM6, not MM7's per-sex armour): all 8 share one base body, pose and
  proportions, so one picture per item fits them all.
* Made in Blender (docs/modeling.md): the posed bodies, and the armour and weapons modelled to fit the base body, all
  rendered from one camera so the layers line up; an item's doll picture and its grid picture are the same render.
* A rendered room behind the figure (our own dim interior), in the doll panel.
* MM7's layout: the grid on the left, the tall doll panel on the right, buttons under the grid: Stats, Skills,
  Inventory, Exit. Only Inventory and Exit work in this plan; Stats and Skills are drafts (character-stats-page,
  character-skills-page).
* No slot wells: items are drawn on the body at their slot's place; a drop anywhere on the figure equips.

- [x] the look is rejected, no slot wells: a real paper doll like MM6 (references in docs/plan/references/: mm6-inventory-naked.png, mm6-inventory-full.png, mm7-inventory.jpg), layout and buttons like MM7 (grid left, a tall doll panel right, Stats, Skills, Inventory, Exit buttons under the grid)

### Round 2 (2026-12-12)

- [x] weapons are drawn tilted and take too many cells (a sword 2x5, it should be about 1x4): weapons upright and tight, MM's sizes
- [x] the pose is stiff, like a T-pose: a relaxed MM8 pose (references: docs/plan/references/mm8-paper-dolls.webp, mm8-stats+paper-doll.webp): arms down, the body turned a little, weight on one leg

### Round 3 (2026-12-12)

- [x] the women's figures do not look like women (one blocky body for all): a female body like MM8's references, armour still the same on both
- [x] Darius looks like he wears a helmet when he does not (portrait 4 paints one into the face and the figure's head): no headgear that reads as armour in a portrait or a figure
- [x] the staff takes 1x8 cells
