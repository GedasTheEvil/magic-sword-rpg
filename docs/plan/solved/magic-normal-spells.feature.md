# Magic: casting and the normal-rank spells of the elemental and self schools

Status: solved 2026-12-16 (play-tested by the user). Was: implemented 2026-12-16, waiting for the user's play-test. Was: draft 2026-12-15, size L, needs first: [monster-resistances](monster-resistances.feature.md). Needs first: [monster-info](monster-info.feature.md).

## Idea

The user, 2026-12-15: magic starts with the normal-rank spells of the elemental schools (fire, air, water, earth) and
the self schools (spirit, mind, body). Expert, master and grandmaster spells come later, by rank, in their own plans.
Light and Dark come late in the game (after the third promotion, by the path, design.md The path): not in this plan,
not refined yet. Where spells come from (Christian spell books, Baltic rune stones): design.md open question 1.

Spell damage has a type (the school), so it waits for monster-resistances (damage types and percentages).

## Plan

* `content/tables/spells.tsv`: id, name, school, rank (normal only for now), mana cost, recovery, target (one
  monster, the party, one character, none), effect and its numbers (damage dice + dice per skill level, heal, buff
  size and length), a description, an icon. The validator checks schools against skills.tsv and ranks against
  skill_ranks.tsv. Names and effects are our own (MM's systems, not MM's spell names).
* A spell's effect grows with the caster's skill level ("per level" below) and its rank in the school (normal,
  expert, master, grandmaster): `spells.tsv` holds the numbers per rank.
* **Fire** (the user, 2026-12-15; decided):
  * **Torchlight**: 1 mana. A light around the party; lasts 1 game hour per fire skill level. The rank makes it
    brighter and wider, so the party sees further at night and underground (normal smallest, grandmaster widest; the
    radius and strength per rank: the implementer's, with night-lights' light).
  * **Fire Resistance**: 2 mana, the whole party. Adds fire resistance to every character: per fire skill level
    1 at normal, 2 at expert, 3 at master, 5 at grandmaster. Lasts 1 game hour per fire skill level.
  * **Fire Bolt**: 4 mana, one monster. Never misses; only something between the party and the target (a wall, a
    tree) stops it. Damage: normal 4 + 1 per level; expert 6 + 1d3 per level; master 8 + 1d3+1 (2 to 4) per level;
    grandmaster master's damage, its recovery a quarter of the normal one (4 times faster).
  * Fire has these three at normal rank, no fourth.
* **Air** (the user, 2026-12-15; decided):
  * **Far Sight**: 1 mana, the party. Monsters show on the minimap; lasts 1 game hour per air skill level. Normal:
    monsters as dots; expert: also loot and dropped items; master: hostile and peaceful in different colours;
    grandmaster: also hidden things (traps, secret doors, once
    [traps-secret-doors](../traps-secret-doors.feature.draft.opus.md) is in).
  * **Feather Fall**: 2 mana, the party. No fall damage; lasts 1 game hour per level times 1 at normal, 2 at expert,
    3 at master, 5 at grandmaster.
  * **Sparks**: 4 mana. A fan of small lightning balls flies forward, bouncing off walls; each ball that hits a
    monster deals 2 + 1 per level (air damage). Balls: 3 at normal, 5 at expert, 7 at master, 9 at grandmaster.
  * Air has these three at normal rank, no fourth.
* **Water** (the user, 2026-12-15; decided):
  * **Water Resistance**: 2 mana, the whole party. As Fire Resistance, for water: per water skill level 1 at normal,
    2 at expert, 3 at master, 5 at grandmaster; lasts 1 game hour per level.
  * **Water Jet**: 4 mana, one monster. As Fire Bolt (never misses, the same damage per rank, the grandmaster's 4 times
    faster recovery), water damage.
  * **Life Water**: 5 mana. Raises maximum health for a while (health itself does not rise); lasts 1 game hour per
    level. Normal: one character, +1 per level; expert: the whole party, +1 per level; master: the whole party, +4 per
    level; grandmaster: the whole party, +8 per level. When it ends, health above the maximum drops to it.
  * Water has these three at normal rank.
* **Earth** (the user, 2026-12-15; decided):
  * **Stone Skin**: 3 mana. Armour class up; lasts 1 game hour per earth skill level. Normal: one character, +1 per
    level; expert: the whole party, +1 per level; master: the whole party, +2 per level; grandmaster: the whole
    party, +3 per level.
  * **Tremor**: 5 mana. Every monster on the ground within a radius of the party takes 2 + 1 per level (earth damage);
    flying monsters (bats) are immune. Radius: 4 m at normal, 6 m at expert, 8 m at master, 10 m at grandmaster.
  * Earth has these two at normal rank.
* **Spirit** (the user, 2026-12-15; decided). The spirit length: 1 game hour + per spirit skill level 5 minutes at
  normal, 15 at expert, 30 at master; grandmaster: 1 game day + 1 hour per level.
  * **See Life**: 1 mana, the party; lasts the spirit length. A monster's info screen (right-click, plan monster-info)
    shows its health left. From expert up it also shows the states on it (fleeing, turned, and later monster
    conditions; the user confirmed expert).
  * **Bless**: one character at normal, the whole party from expert; lasts the spirit length. Attack +1 + 1 per level
    (normal, expert), + 2 per level (master), + 3 per level (grandmaster). 2 mana.
  * **Turn Undead**: 4 mana; every undead monster the party sees at the cast (MM's). The turned flee from the party
    without attacking for the spirit length. Normal: only undead the party has not hurt yet; a hit ends it on that one.
    Expert: hurt undead too; hurting one again ends it on that one. Master: first 5 + 1 per level spirit damage to
    each, then they flee; grandmaster: 10 + 2 per level. The spell's own damage does not end the fleeing.
    `monsters.tsv` gets an `undead` column (mummies and other undead rows); fleeing uses the nerve rule's running
    away (design.md Monsters).
  * Spirit has these three at normal rank.
* **Mind** (the user, 2026-12-15; decided):
  * **Steady Mind**: 1 mana. Cures afraid: one character at normal, the whole party from expert. From master up it
    also guards against fear for the spirit length (Spirit, above).
  * **Mind Blast**: 4 mana, one monster. Never misses (as Fire Bolt), mind damage, Fire Bolt's numbers per rank.
  * **Strong Mind**: as Life Water, for maximum mana:
    5 mana; lasts 1 game hour per level; normal: one character, +1 per level; expert: the whole party, +1; master:
    +4; grandmaster: +8. When it ends, mana above the maximum drops to it.
  * Mind has these three at normal rank.
* **Body** (the user, 2026-12-15; decided):
  * **First Aid**: 1 mana, one character. Heals a roll that the skill level does not change: 4 to 12 at normal,
    6 to 25 at expert, 10 to 40 at master, 15 to 50 at grandmaster.
  * **Cure Weakness**: 2 mana, always one character. Cures weak only when it set in less than a limit ago: 15 game
    minutes per level at normal, 1 hour per level at expert, 1 day per level at master; no limit at grandmaster.
    Too old: the cast fails, the mana is spent, the message line says so. A condition keeps the game time it set in.
  * **Heal**: one character. Normal 5 + 2 per level; expert 10 + 3 per level; master 15 + 4 per level; grandmaster
    20 % of the maximum health + 15 + 4 per level. 4 mana.
  * Healing never raises health past the maximum. Body has these three at normal rank.
* Later ranks and schools: [magic-expert](../magic-expert.feature.draft.opus.md),
  [magic-master](../magic-master.feature.draft.opus.md), [magic-grandmaster](../magic-grandmaster.feature.draft.opus.md),
  [magic-light-dark](../magic-light-dark.feature.draft.opus.md). Monsters dealing the resisted damage:
  [monster-spells](../monster-spells.feature.draft.opus.md).
* Spells that change a monster's state (slow, stun, sleep) wait for [monster-conditions](../monster-conditions.feature.draft.opus.md): not here (Turn Undead's
  fleeing aside).
* Knowing a spell: per character, a set of spell ids. No spell comes free with a skill: every spell is learned from an item that teaches one spell (a spell book or a rune stone; `teaches`
  column in the items tables), used from the inventory: it needs the school's skill at the spell's rank. The reading
  checks (letters, tongue, rune lore) come with letters-runes; the shops that sell them with village-shops.
* Starting spells (the user, 2026-12-15): a new character with a magic skill starts with the book or rune stone of
  that school's cheapest normal spell in its inventory (Torchlight, Far Sight, Water Resistance, Stone Skin, See
  Life, Steady Mind, First Aid): a rune stone where rune stones teach it (design.md open question 1), else a book.
  This plan adds the schools' rows to skill-starting-items' table (or its own rule if that plan is not in yet).
* Casting: the spellbook (key C, the bar's button) shows the acting character's schools as tabs and the known spells
  with their mana cost; a click picks the spell, a known target spell casts at once, a monster spell aims like an
  attack (the closest in view, or a click on a monster), a character spell asks for a portrait click. Not enough
  mana, not ready (recovering), unconscious: says why in the message line and casts nothing.
* Set spell (the user, 2026-12-15): C opens the spellbook to cast; each character sets one spell (a button in the
  spellbook), and Z casts it like Q attacks. The
  Stats page's Quick Spell field (character-stats-page left it out) shows it.
* A cast spends the mana, starts the caster's recovery (the spell's, less the speed bonus as for weapons), shows a
  visible missile for bolts (a coloured sprite or light per school, as the ranged attack's missile) and a sound.
* Damage = the spell's dice, rolled once per skill level where the spell says so (MM's "per level"), then the
  monster's resistance to the school's damage type. Spells never miss (MM's); a bolt can still hit a wall.
* Buffs on the party (stone skin, blessing, far sight, light) have a length in game minutes, shown as icons over the
  view or in the bar; resting ends none early. Save data: none yet (no save format).
* The casting attribute (intellect for elemental, personality for self, design.md Party) sets the mana pool already;
  no extra bonus to spell power in this plan.
* Unit tests: mana spend and refusal, damage roll by skill level, resistance applied, heal capped at max, buff
  length, learning refused without the skill. A scenario: cast a fire bolt at a rat, its health drops by the rolled
  damage.
* design.md: answer open question 1's "first spells" part; the spell list in a Magic section.

## Open questions (the user's)

* None left from the user. The implementer's: Torchlight's radius per rank; the starting party's reading of its
  starting books and stones if letters-runes is in first (they must be usable).

## Play-test

* `bin/game --play tests/play/magic-normal-spells.txt`: rats ahead. Press 4, then Z: Egle's Fire Bolt flies, her mana drops, a rat burns.
* C, pick a school tab, click a spell: monster spells aim (click a rat, or Q), character spells ask for a portrait; Stone Skin, Bless show icons and change the stats; Torchlight lights the ground round the party (clearest at night).
* Drop Ruta's Water Jet book and Egle's Tremor rune stone on their dolls: learned, used up.
* `bin/game --play tests/play/magic-normal-spells.undead.txt`: Gintaras's Turn Undead (C, the spell): the mummy flees.

## Play-test feedback

### Round 1 (2026-12-16)

- [x] spellbook: MM6's look, a parchment page with its binding left (as MM6), one school at a time, a 3 x 4 grid (the school's picture first, each spell a fixed slot), square pictures with no circles or ovals, the name under each in a small font, an unknown spell's slot empty
- [x] spellbook: a spell full colour when hovered, greyscale at 0.75 opacity otherwise
- [x] spellbook: the school tabs as bookmarks down the right edge, a picture only, a tooltip on hover; the known schools only
- [x] spellbook: the right-click info like MM6: the picture, the school and the mana left; the name, the text and a line per rank right
- [x] spellbook: buttons at the bottom: set the quick spell, close; Z on a hovered spell sets it too
- [x] books and rune stones: one picture per school and rank (every normal fire book alike, every normal fire stone alike), not one per spell

### Round 2 (2026-12-16)

- [x] sparks: as MM6-8, they bounce down and lie on the ground 4 s real time (4 game minutes), then fade; a monster coming near sets one off, like a mine
