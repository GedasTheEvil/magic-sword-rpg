# Skill info box: name, description, what each rank does, bonus (MM8's layout)

Status: solved 2026-12-30 (play-tested by the user). Was: implemented 2026-12-30, waiting for the user's play-test. Was: draft 2026-12-30, size M, needs nothing first.

## Idea

The user, 2026-12-30: a skill's right-click box holds too much and confuses. Use MM8's layout, in this order:

1. Name.
2. Description.
3. What each mastery rank does. A rank the character can never reach: red. A rank that needs a promotion first: yellow-orange.
4. The bonus from items, if any.

Reference: `docs/plan/references/skill-description-tooltip/` (three MM8 pictures; not in git). What they show: a wide box; the
name centred in gold; the description as one paragraph; an empty line; a line per rank, the label in a column of its own
(`Normal :`, `Expert :`, `Master :`, `Grand  :`), a wrapped text indented to the text column, a red rank red as a whole (label
and text); an empty line; `Bonus: +10`. No level, no rank reached, no cost.

Example, Darius the Fighter (tier 1), sword (orange: Master, Grandmaster; the class starts at a highest rank of expert):

    Sword
    Fighting with swords, one-handed and two-handed.

    Normal   Each level adds 1 to the attack
    Expert   Each level takes 2% off the recovery
    Master   A second sword in the off hand
    Grand    Each level adds 1 to the armour class

## Now

* `skillInfo` (`src/rules/character_screen.cpp`) makes one string: `skillText`, then level and rank, next rank and its
  level, the class's highest rank, the next level's cost. `character_view.cpp` gives it to `ui::info`, which knows one colour.
* `lessonInfo` (`src/rules/talk_options.cpp`; a teacher's or trainer's tile) uses `skillText` too, then "Darius: level 4, Normal".
* `skills.tsv` has everything in one `text` cell; `skillText` breaks it at " Expert: ", " Master: ", " Grandmaster: ".

## Plan

* **Table**: `skills.tsv` gets `rank_normal`, `rank_expert`, `rank_master`, `rank_grandmaster` after `text` (plain `expert` is
  a cell's value there). `text` keeps only what the skill is. All four are required. `SkillRow::rankText`, by `Rank`; the
  loader and the header comment follow.
* **Texts**: split the present ones, keep every number. The magic schools and the skills without rank parts today
  (perception, disarm traps, alchemy) need lines: schools "Effects vary by spell" as MM8; for the others take what the code
  does at each rank, never invent an effect.
* **Rule** (`src/rules/`, unit-tested): `RankReach { Open, Promotion, Never }` for a character, skill and rank, from
  `ClassRow::maxRank`. Open: the character's own class row reaches it (learned already or not). Promotion: a row that
  promotes from it does, directly or over two tiers (`ClassRow::from`). Never: none does. Once the party's path is chosen, only that path's
  tier 3 row counts; before, either. So Light and Ancient magic of the other path turn red at the choice.
* **Box**: a struct `SkillInfoBox` (name, description, four lines of label, text and reach, bonus) in place of `skillInfo`'s
  string, as `ItemInfoBox` is for items; drawn by a view of its own beside `item_info_view.*`, sharing its fonts and frame
  where that is simple. Held right button only, over the screen's middle, never over the party bar (docs/ui.md).
* **Colours**: name `palette().title`, ranks `ink`, Never `inkRed`, Promotion a new `Palette` ink (`inkOrange`), one per
  skin: readable on birch's light linen and wood-iron's dark wood, and clearly apart from the red and the gold.
* **Bonus** (the user, 2026-12-30): one line, the final sum, no split by source: class (plan tier3-perks) + hired help
  (plan hirelings) + items. Items do not stack with each other: of several worn items with a bonus to the same skill only
  the highest counts. "Bonus: +5" = `skill(s).level - baseSkill(s).level`, no line at 0. No item has a skill bonus yet (a
  later plan): it goes into `Character::skill()` as that highest one, and then shows by itself. Write the rule in the
  comment there and in `design/skills.md`.
* **Teacher's and trainer's tile**: the same box for the selected character, so both places read alike. `lessonInfo`'s
  "Darius: level 4, Normal" goes from it.
* **What goes**: level and rank (the row shows them), the next level's cost (a click on the row says "Needs 5 skill points"),
  the next rank's level (the trainer's refusal says it), the class's highest rank (the colours say it).
* **Tests**: reach for each case (own class, one promotion, two, never, each path chosen and none); the box's parts; bonus
  0, one source, class and hired help stacked; every shipped skill has four rank texts. Change those that read the old string: `character_screen_test.cpp`,
  `weapon_ranks_test.cpp`, `tier3_perks_test.cpp`, and `lessonInfo`'s.
* **Docs**: `design/screens.md` (the Skills page's right-click), `design/skills.md` (where the text shows), `ui.md` (the box, the
  new ink), a glossary row `skill info box`.
* Scenario with shots on both skins: a skill with white, orange and red ranks, one with a bonus, the longest text (mace), a
  trainer's tile.

Agent's choices, open to change: the teacher's tile gets the box too; the label is "Grand", as in MM8; no legend for the colours.

## Play-test

* Skills page, hold the right button on several skills: name, description, four ranks, nothing else.
* A Fighter's sword: Master and Grandmaster orange. A skill the class can never master: those ranks red.
* A character with a skill bonus: "Bonus: +N" at the bottom; without one, no such line.
* The same box on a teacher's tile. Both skins readable.
