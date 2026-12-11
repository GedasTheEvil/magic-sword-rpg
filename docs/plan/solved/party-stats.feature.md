# Party stats: characters, classes, attributes, skills

Status: solved 2026-12-11 (play-tested by the user). Was: implemented 2026-12-11, waiting for the user's play-test. Was: draft 2026-12-11, size L, needs nothing first.

## Idea

The party's data and rules, GL-free, as the party UI (plan party-ui), the creation screen (plan party-create) and the
inventory screen (plan inventory-screen) will show and change them. Grilled with the user 2026-12-11: every decision
is in [design.md](../../design.md#party) (Party); this plan builds it. No screen here: the party bar is party-ui's.

## Plan

* **Tables** in the data-tables format (`content/tables/`, TSV, a comment header per file, loaded and checked as the
  item and monster tables are):
  * `classes.tsv`: the five classes and their promotions (a row per tier: id, name by sex, the class it promotes
    from, tier); base attributes with min and max, health and mana base and gain per level, the casting attribute(s),
    the base resistances, the two fixed starting skills and the list to pick two from. The tier 2 and 3 rows with
    working names (tier 3: a Light and a Dark row).
  * `skills.tsv`: every skill of design.md (weapon, armour, magic, misc; its group), and a column per class tier with
    its maximum rank (empty: cannot learn). The rank thresholds (skill level for expert, master, grandmaster) as
    data too.
  * `conditions.tsv`: id, name, severity (the worst shows), colour.
  * `attribute_bonus.tsv`: MM's stepped table, attribute value to bonus.
  * `party_default.tsv`: the default party: Warrior, Herbalist, Seer, Witch, names, sexes, portraits (placeholder ids
    until party-ui renders them), attributes, chosen skills.
  * A `staff` row in `items/melee.tsv` (the new staff skill needs one weapon).
* **The library** (`src/core/` or a new `src/party/`, no GL): `Character` (name, portrait, sex, class and tier,
  attributes, level, experience, skills as level and rank, health and mana current and maximum, conditions as a set,
  resistances, equipped items by slot, an inventory grid), `Party` (four characters, the purse). Rules, each a pure
  function with a unit test:
  * maximum health and mana from class, level and attributes (the bonus table);
  * the worst condition; unconscious at health 0 or below, dead at minus endurance or below;
  * a skill's rank can rise only within the class maximum and once its level reaches the threshold;
  * creation: the bonus point pool within the class min and max, the fixed and picked starting skills (the rule
    party-create's screen calls);
  * equipping: the item's skill known (any rank: plan item-skill-ranks may add one), its slot and covered slots free
    (a two-handed weapon takes the off hand);
  * the inventory grid: an item fits at a cell or not (its cells from its picture size), no overlap; move between
    characters.
* `bin/game` loads the default party at start (nothing shows it yet; a log line or `--party-dump` prints it).
* Glossary rows (character, class, promotion tier, attribute, skill level, skill rank, condition, resistance, purse,
  inventory grid, default party) and Where is X rows.

## Implemented

* A new GL-free library `src/rules/` (`build/librules.a`, between world and render; `make layers` knows it):
  `party_tables` (the six tables, loaded and checked across files), `character` (`Character`, `Party`, the rules),
  `inventory` (the grid, 14 x 9 as MM7's). `Skill` (`world/tables.h`) now lists every skill of design.md.
* Health and mana: the base plus, per level, the gain and the attribute bonus (MM's; design.md's sentence says so
  now), at least 1 a level. Mana of the Herbalist: the mean of the intellect and personality bonuses.
* Class rows: attributes as `BASE MIN-MAX`, a promoted row's empty cells its class's. Working names for the tiers 2
  and 3 (Veteran, Tracker, Oracle, Storm Witch, Wise Woman; Light and Dark rows). The default party's names are
  ASCII (Ruta, Egle): the fonts draw ASCII only.
* A staff row in melee.tsv (two-handed, 2d4) with a placeholder picture.
* `bin/game --party-dump` prints the party and exits; the start logs it (`game.log`). bin/tablecheck checks the party
  tables too. Unit tests: `tests/unit/party_test.cpp`.
* Left for their plans: skill effects, experience to levels (the training hall), the purse's starting gold (0 now).

## Play-test

* `bin/game --no-sound --party-dump`: the four characters (Darius the Warrior, Ruta the Herbalist, Gintaras the Seer,
  Egle the Witch) with class, attributes and their bonus, health, mana, skills, resistances and condition (Good).
* The numbers match the tables: `tools/table.py show content/tables/classes.tsv` (and `party_default.tsv`).
* Break a table (a default character's might over its class's range): `bin/game` refuses to start, naming the file,
  the line and what is wrong.
* The party bar showing them is plan party-ui's play-test.
