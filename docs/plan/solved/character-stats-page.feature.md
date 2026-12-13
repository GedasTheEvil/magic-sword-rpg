# Character screen: the Stats page

Status: solved 2026-12-13 (play-tested by the user). Was: implemented 2026-12-13, waiting for the user's play-test. Was: draft 2026-12-12, size L, needs [right-click-info](right-click-info.feature.md) first.

## Idea

The Stats button under the character screen's grid (plan inventory-screen's rework, user 2026-12-12), MM8's look
([reference](../references/mm8-stats-screen.png)): the page in place of the grid, the paper doll panel stays. No luck
(design.md Party), no Quick Spell (no spells yet), no Awards button.

## Decisions (refine with the user, 2026-12-13)

* **Current / base**, MM's way: worn, identified items' enchantments count from now on (the first effect of
  enchantments in play). The current number green when above the base, red when below, plain when equal.
* **Attack and damage**: MM7's formulas, provisional until the combat plan decides hit and damage (the page shows
  whatever the rule says then).
* **Age**: shown only, no ageing and no effect yet.
* **Resistances, six**: fire, air, water, earth, poison, body. Spirit, mind, light and dark have no resistance
  number (the Light path's flat percentages: plan [light-path-resistances](../light-path-resistances.feature.draft.opus.md),
  later). Monsters keep their nine school resistances (monsters.tsv); which attack hits which character resistance
  comes with the combat plan.

## Plan

**Rules** (GL-free, `src/rules/character.*`, unit tests each):

* `Resistance` enum and `RESISTANCE_NAMES` (fire, air, water, earth, poison, body); `Character::resist` becomes
  `std::array<int, RESISTANCES>`. classes.tsv: `resist_spirit`, `resist_mind`, `resist_light`, `resist_dark` go,
  `resist_poison` comes (empty in every row today); the loader, the validator, `--party-dump` follow.
* Enchantment effects (`EFFECT_NAMES`, tables.h): drop `luck` (no row uses it), add `resist_poison` and `resist_body`.
* The gear bonus: per effect, the sum of the worn (doll) items' enchantment amounts, identified items only (an
  unidentified item's magic does not work, plan unidentified-items). `currentAttribute(tables, c, a)`, the current
  resistances, max health (`hit_points`) and max mana (`spell_points`) add it. Max health and mana from the current
  endurance and casting attribute (MM's). Health and mana are clamped to the new max when an item comes off.
* Armour class: the worn items' armour values + the `armour` enchantments + the current speed's bonus + each worn
  armour piece's skill level (light, medium, heavy, shield; MM7's Normal rank: +1 a level).
* Melee attack: the main-hand weapon's attack bonus + the current accuracy's bonus + its skill level; damage: its
  dice's min to max + the current might's bonus (both hands' weapons when two are held; the fist 1 to 3 without a
  weapon). Shoot: the bow's (sling's) attack bonus + the accuracy bonus + its skill level; its damage: its dice alone
  (MM7: no might for bows). No bow: "N/A" for both rows.
* Age: `Character::age`; party_default.tsv gets an `age` column, a character made on the creation screen starts at
  the class's `age` in classes.tsv (one number per tier 1 row; the promotions keep it).

**The page** (`src/rules/character_screen.*` layout, the shared look `ui_draw`, [ui.md](../../ui.md)):

* The Stats button works and is lit while the page is on; I opens the screen on the page last shown.
* The header: "Name the Class" left, "Skill points: N" right (N green when above 0).
* Left column, three panels: the six attributes (current / base); Health, Mana (current / max), Armour class
  (current / base: base without enchantments); Condition (the worst, coloured by severity).
* Right column, three panels: Age, Level, Experience (green when enough for the next level; the training hall's
  rule, party-stats); Attack, Damage, Shoot, Damage; the six resistances (current / base).
* A right-click on a row shows its info box (plan right-click-info; no hover tooltip): what the number does and where it comes from ("Might 25
  / 22: +3 from the Gem ring of Might"); the attribute's bonus; for armour class and attack the sum's parts.
* A portrait on the party bar shows that character's page; the paper doll stays and still takes items on and off,
  and the numbers follow at once.

**Tests**: unit tests for the gear bonus (identified only, worn only), armour class, attack and damage, the clamp, the
tables' new columns; a scenario `tests/scenarios/solved/character-stats-page.txt` (`wear` a ring of Might, `key I`, a click
on Stats, `shot`); docs: design.md Party already says it, glossary rows (gear bonus, armour class, attack, current
/ base), Where is X rows.

## Done

* Rules in `src/rules/character_stats.*` (gear bonus, current / base, `updateMaxima` with the gear, armour class,
  attack, damage, `experienceFor`, the page's rows and their info); the layout in `character_screen.*`
  (`CharacterPage`, `statsPage`, `statRowAt`); drawn by `CharacterView::stats`.
* classes.tsv: `resist_spirit`, `resist_mind`, `resist_light`, `resist_dark` dropped (their tier 3 numbers went with
  them: plan light-path-resistances), `resist_poison` and `age` added; party_default.tsv `age`. A tier 1 row without
  an age: 20.
* The experience a level needs had no rule yet: MM's (1000 for level 2, then 2000 more, 3000 more...).
* Armour class never shows below 0 (a slow character without armour); the armour skills are still leather, chain,
  plate and shield (their rename is plan character-skills-page's).
* The maxima follow the gear every frame (main.cpp), so taking an item off clamps health and mana at once.
* On the Stats page the grid is gone: nothing is picked up from or dropped onto it (`gridCellAt` says none); the
  doll still takes items on and off.
* Tests: `tests/unit/character_stats_test.cpp`; scenario `tests/scenarios/solved/character-stats-page.txt`.

## Play-test

* `bin/game --play tests/play/character-stats-page.txt`: Egle's screen. Click Stats: her numbers, MM8's page
  without luck; the Stats button red.
* Right-click the ring on the doll (bottom right): she identifies it, Might shows green 10 / 7. Drag it off the doll:
  back to plain 7 / 7.
* Click another portrait: theirs; hold the right button on a row: its info box. Inventory: the grid again; Escape
  and I: the Stats page again.
