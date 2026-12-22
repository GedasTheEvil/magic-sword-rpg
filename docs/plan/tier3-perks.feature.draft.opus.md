# Third tier perks: Paladin magic, skill bonuses

Status: draft 2026-12-17, size M, needs first: [class-homelands](solved/class-homelands.feature.md).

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
  row for now (the Hunter's, crossbow or bow, come with plan [crossbow-skill](crossbow-skill.feature.draft.opus.md)).
* Paladin mana: `casting` personality on `fighter_light`, a mana base and gain. The mana counts back over the levels
  the character already has (MM's way: the whole pool at promotion), not only from the promotion on (agent's default).
* `skills.tsv`: `fighter_light` expert in spirit, mind, body and light. He learns spells as anyone does (books need
  letters: [knowledge-per-person](solved/knowledge-per-person.feature.md)).
* Leitis: a higher `health_gain` on `fighter_dark` (balanced in the table; health counts back the same way).
* Unit tests: the bonus in the effective level, not in the trainer's check, not on an unknown skill; Paladin mana at
  promotion; Leitis health.

## Play-test

* A play script with a level-10 Champion promoted to Paladin: mana appears, the Skills page shows heavy armour +5.
* The same promoted to Leitis: more health, spear, medium armour and shield +5.

## Note (architecture review 2026-12-20)

~36 direct `c.skill(...)` / `skills[...]` reads (character.cpp, character_screen.cpp, magic.cpp, shops.cpp,
character_stats.cpp, two game views). Add `SkillLevel effectiveSkill(tables, c, s)` (base plus class bonus, later
enchantments) and use it everywhere except the trainer checks (`canRaiseRank`, `raiseSkill`), which keep the base.
