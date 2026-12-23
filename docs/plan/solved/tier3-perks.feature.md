# Third tier perks: Paladin magic, skill bonuses

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-17, size M, needs first: [class-homelands](class-homelands.feature.md).

## Idea

The user, 2026-12-17: the Fighter's third tier is more than a name.

* **Paladin** (Christian): gains mana, the self schools (spirit, mind, body) up to expert, holy (the Light skill,
  placeholder name) up to expert, and +5 to heavy armour.
* **Leitis** (Pagan): no magic; a larger health gain per level, +5 spear, +5 medium armour, +5 shield.

A skill bonus works like an item enchantment's and stacks with them.

## Plan

* Skill bonus (new mechanism, MM's rule; the agent's default, the user did not object): a bonus raises a skill's
  effective level, what every effect reads. It does not count toward a trainer's level check for the next rank, and
  does nothing on a skill the character does not know (level 0). The Skills page shows it as `level +bonus`. Item
  enchantments may use the same sum later.
* `classes.tsv`: a `skill_bonus` column (`heavy_armour+5`, `spear+5 medium_armour+5 shield+5`); empty for every other
  row for now (the Hunter's, crossbow or bow, come with plan [crossbow-skill](crossbow-skill.feature.md)).
* Paladin mana: `casting` personality on `fighter_light`, a mana base and gain. The mana counts back over the levels
  the character already has (MM's way: the whole pool at promotion), not only from the promotion on (agent's default).
* `skills.tsv`: `fighter_light` expert in spirit, mind, body and light. He learns spells as anyone does (books need
  letters: [knowledge-per-person](knowledge-per-person.feature.md)).
* Leitis: a higher `health_gain` on `fighter_dark` (balanced in the table; health counts back the same way).
* Unit tests: the bonus in the effective level, not in the trainer's check, not on an unknown skill; Paladin mana at
  promotion; Leitis health.

## As built (2026-12-22)

* `Character::skill()` is the level with the bonus (what every effect reads); `baseSkill()` the one learned, for the
  trainers, the skill points and the Skills page. `updateMaxima` sets the bonus from the class row: nothing new saved.
* `changeClass` is the promotion's mechanism (plan [promotion-quests](../promotion-quests.feature.draft.opus.md) calls it): the
  whole pool of mana and health at once, the wounds stay.
* Paladin: mana 5, +2 a level, by personality. Leitis: 8 health a level (Paladin 6). The agent's numbers, in classes.tsv.
* The Paladin's Meditation stays unknown to him (not in the idea).
* Setup command for scripts: `class N CLASS [LEVEL]`.

## Play-test

* `bin/game --play tests/play/tier3-perks.txt` (Darius a level 10 Paladin): he has mana, the Skills page shows Heavy
  armour 4 +5; a right-click on it says the same.
* `bin/game --play tests/play/tier3-perks.leitis.txt` (a Leitis): no mana, more health; Spear, Medium armour and Shield +5.
