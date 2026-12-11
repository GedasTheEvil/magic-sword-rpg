# Monster, decor, item and enchantment tables with a validator

Status: solved 2026-12-11 (play-tested by the user). Was: implemented 2026-12-11, waiting for the user's play-test. Was: draft 2026-12-11, size L, needs nothing first. Grilled with the user 2026-12-11: every decision below.

## Idea

An RPG lives on its tables: monsters (stats, attacks, resistances, the three tiers of a family, model and texture,
facing), items (kind, slot, damage, armour, value, model), spells (school, rank, cost, effect), classes and skills.
dungeon-crawl kept them as C++ rows (`KINDS`, `ITEMS`); here they are many more and the user tunes them: a text
format in `content/tables/` (TSV or a simple key-value block format) loaded into typed rows, with a validator that
fails `make check` on a bad row (unknown model, missing texture, a stat out of range, a duplicate id).

## Decisions (grill 2026-12-11)

* Scope: the table loader and validator, the monster and decor model tables, and the item tables. Spells, classes and
  skills wait for their design answers (design.md, open questions), each its own plan.
* Items: a directory `content/tables/items/`, a file per kind, one id space over all of them (a duplicate id across
  files is an error): `melee` (a skill column), `ranged` (bows, crossbows; firearms later as a skill value), `armour`
  (a slot column; a `covers` column lists every slot a piece takes, e.g. `body feet`: nothing else goes in those),
  `jewellery`, `reagents`, `potions`, `quest` (not sold, not dropped), `books` (letters, notes, books, spell books: a
  text id; a spell book names the spell it teaches), `misc` (keys, valuables, tools). Not "set" for `covers`: kept for
  matched pieces with a bonus, if they come.
* Item pictures, MM6-8 style: one flat image per item, the same picture at the same size in the inventory grid and on
  the paper doll. Its grid size comes from its pixel size (no column). On the doll it is drawn at its slot's anchor
  (the doll defines one per slot), with an optional per-item `doll_offset` to fix one that sits wrong. The same picture
  for every character; rendered from the item's 3D model at first.
* Paper doll slots (MM7's): main hand (a two-handed weapon also covers off hand), off hand (shield, or a second light
  weapon), ranged (bow, crossbow, later firearm: its own slot, so every character shoots and swings without a swap),
  head, body, cloak, belt, hands, feet, neck (amulet), six rings (MM's, shown in a hand close-up on the doll screen).
* Format: TSV (`.tsv`), every table. A header row names the columns, matched by name in any order; an unknown header is
  an error. `#` lines are comments, an empty cell is the column's default. Every value checked at load (ranges, dice
  `3d4`, references to models, images and other ids), errors as `melee.tsv:12: damage: '3x4' is not dice`.
  `tools/table.py show FILE` prints a table aligned for reading in a terminal. Opens in LibreOffice for balancing.
* No weight: the inventory grid is the only limit on carrying (MM's way).
* Unidentified items exist: shown as "Unknown" and the type ("Unknown sword", "Unknown ring"), the type from the
  item's skill, slot or kind (no name column for it). What an unidentified item does: plan
  [unidentified-items](../unidentified-items.feature.draft.opus.md).
* Enchantments, MM's random bonuses on a base item ("Long sword of Fire"): one file `content/tables/enchantments.tsv`,
  data only (rolling them: the loot plan; their effects in play: the combat plan). Columns: id, name (suffix "of
  Fire"), applies, effect (a closed list in the code), amount (a number or dice), levels (the range it rolls at),
  price factor. `applies` is one of three groups: `weapon` (melee and ranged alike), `worn` (armour and jewellery: the
  magical protections), `any` (both; most enchantments). Base items stay plain; an artifact is a row in its kind's
  file with fixed bonuses.
* Combat numbers in the item tables now, MM's system, as data (the combat plan gives them meaning and may add columns):
  melee and ranged: `skill` (sword, axe, bow...), `damage` (dice), `attack` (the to-hit bonus), `two_handed`; armour:
  `skill` (its type: leather, chain, plate, shield), `armour` (the armour value). Any rank of the skill uses an item;
  a rank requirement may come later: plan [item-skill-ranks](../item-skill-ranks.feature.draft.opus.md).
* Monsters: `content/tables/monsters.tsv`, one row per tier (MM's families of three: rat, giant rat, plague rat), a
  `family` and a `tier` column linking them. Model columns: `model`, `texture`, `size` (largest dimension, metres;
  replaces `MONSTER_SIZE` in main.cpp), `facing`, `clips` (the clip list of `model_info`). Combat columns as data, MM's:
  `hp`, `armour`, `attack`, `damage` (dice), `speed`, `xp`, a resistance per element. Sounds by the model's name, no
  column. Names of this world for rat and bat (three tiers each) first, from game-lore.md once confirmed; the other
  reused models keep plain working names (Scorpion, Giant scorpion) until then.
* Ids: readable lower_snake strings, fixed once a map or another table uses them; the `name` may change freely (the
  lore renames, no map breaks). A family's base tier is the family's name alone, the others family and a descriptor
  of the creature: `rat`, `rat_giant`, `rat_plague`; never `normal`, `small` or a number. The validator checks that an
  id starts with its family. Decor the same: `tree_oak`, `stump`, `rock_small`.
* Decor: `content/tables/decor.tsv`: `id`, `name` (what a look shows: "Oak"), `model`, `texture`; real metres, no size.
  Plan object-collision adds its box columns here.
* region.map names table rows, not files: `monster ID` a monsters.tsv row, and `model` becomes `decor ID` (a decor.tsv
  row). An unknown id is a load error with its line. The test region and design.md (Maps) change with it.
* Code (the implementer's call, written down): the TSV reader and the tables in the `world` library (maps refer to
  them; a later `rules` library sits on top). The game refuses to start on a table error, printing them all.
  `bin/tablecheck` loads every table and every map and checks every model, texture and image file exists; `make check`
  runs it.
* Content in this plan, about 40 rows (the tables are easy to extend later): monsters rat and bat (three tiers each)
  and one base row per other reused model with a working name (the test region keeps loading); decor `tree_oak`,
  `tree_pine`; melee dagger, club, mace, spear, sword (models exist) and a hunting knife and an axe of our own look,
  the Egyptian ones (khopesh, was sceptre, epsilon and duckbill axes) left out; ranged bow, composite bow, sling;
  armour one leather armour with a placeholder picture; jewellery `ring_band`, `ring_gem`, a plain amulet; reagents
  chanterelle, bilberry, lingonberry (game-lore.md) and a herb; potions two or three on the flask model; quest, books,
  misc one row each; enchantments five or six over the three groups. Inventory pictures rendered flat from the item
  models (model viewer `--shot`), placeholders where no model exists. Numbers: first MM-like guesses, tuned with combat.
* Reagents and potions: common columns only; their alchemy columns wait for the mixing rules (design.md, open
  question 7).

## Plan

* The TSV reader in `src/world/`: header by name, comments, defaults, typed cells (numbers with ranges, dice, ids,
  enumerations), errors with file, line and column. Unit tests.
* The tables as typed rows: monsters, decor, the item kinds (one id space), enchantments; their checks (family prefix,
  `covers` slots, `applies` groups, effects list). Unit tests of each check.
* region.map: `decor ID` replaces `model NAME`, `monster ID` names a monster row; the game draws them from the rows
  (model, texture, size, facing); `MONSTER_SIZE` goes. The test region, design.md and `tools/map/render.py` follow.
* `bin/tablecheck` (every table, every map, every file they name) in `make check`.
* `tools/table.py show FILE`.
* The content rows above; the inventory pictures rendered from the item models.
* Docs: design.md (Items, the slots; Maps, the keywords), glossary (item kinds, slots, enchantment, tier, family),
  where-is-x.

## Implemented (2026-12-11)

The implementer's calls, beyond the decisions above:

* Code: `src/world/tsv.*` (reader, `TsvReader` typed cells, `Dice`), `src/world/tables.*` (rows, checks,
  `loadTables`, `checkTableFiles`); `tools/tablecheck/` (`bin/tablecheck`, in `make check`'s plan stage); the game
  checks the files too, so a missing model or picture also stops it.
* Monster resistances: the four elements (`resist_fire`, `_air`, `_water`, `_earth`, 0 to 200, 200 immune); the
  combat plan adds more if the schools need them. `speed` in metres a second. `facing` in degrees (all 0 for now: the
  monsters stand at random yaws until AI).
* Skills: melee sword, dagger, axe, spear, mace, staff; ranged bow (bows and crossbows) and sling (a skill of its own,
  open for the skills plan); armour leather, chain, plate, shield (a shield is the off hand's, and only it).
* Enchantment effects: MM's seven attributes, hit and spell points, armour, a resistance and a damage per element
  (damage a weapon's alone). Levels: MM's treasure levels 1 to 6.
* Pictures: `media/textures/inventory/<picture>.png` (`picture` column, default the id), 64 pixels a cell, at most 6
  cells a side; `tools/item_pictures.py` renders them (matted from a black and a white viewer shot, so glass stays
  see-through; the viewer got `--background` and any category texture for `--texture`). Placeholders (a tile with
  initials): hunting knife, axe, leather armour, the reagents, the key, the note, the whetstone. The hunting knife and
  the axe of our own look still need their models (a modelling task).
* The plague rat's texture: `rat_giant.png` desaturated and tinted (no third rat texture existed).
* Other reused models: one tier 1 row each with a working name; the mimic family has the cursed chest as tier 2, the
  mummy family the priest as tier 2.
* The test region places a giant rat pair, a plague rat and a giant bat next to their base tiers.

## Play-test

Command: `bin/game --at 143 247 --yaw 280` (the rats).

* The rats in front: rats, darker and larger giant rats, one sickly yellow-green plague rat. The trees and the other
  monsters stand as before.
* Break a cell in `content/tables/items/melee.tsv` (the sword's damage `3d3` to `3x4`): `bin/game` refuses to start
  and prints `content/tables/items/melee.tsv:12: damage: '3x4' is not dice ...`; `bin/tablecheck` the same. Undo it.
* `python3 tools/table.py show content/tables/items/melee.tsv`: the weapons in aligned columns.
* Open `content/tables/monsters.tsv` in LibreOffice (tab separated): one row per tier.
