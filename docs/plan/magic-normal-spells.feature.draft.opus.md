# Magic: casting and the normal-rank spells of the elemental and self schools

Status: draft 2026-12-15, size L, needs first: [monster-resistances](monster-resistances.feature.draft.opus.md).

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
    1 at normal, 2 at expert, 3 at master, 5 at grandmaster. Lasts a while (length: open question).
  * **Fire Bolt**: 4 mana, one monster. Never misses; only something between the party and the target (a wall, a
    tree) stops it. Damage: normal 4 + 1 per level; expert 6 + 1d3 per level; master 8 + 1d3+1 (2 to 4) per level;
    grandmaster master's damage with a faster recovery.
  * A fourth fire spell at normal rank: none for now.
* The other schools' normal-rank spells: still a proposal, settled school by school with the user like fire:
  * Air: a lightning spark (bolt), a far sight (monsters on the minimap for a while).
  * Water: a frost shard (bolt), a cure of a minor condition, or a water-to-drink utility.
  * Earth: a thrown stone (bolt), stone skin (armour class up for a while).
  * Spirit: a blessing (attack up for a while), a ghost arrow (spirit damage).
  * Mind: steady mind (cures afraid), a mind blast (mind damage).
  * Body: mend (heal one character), draw poison (cures poisoned). (design.md: Baltic rune stones teach body at
    normal rank only: poison and low healing.)
  Spells that change a monster's state (slow, stun, sleep) wait for monster conditions: not here.
* Knowing a spell: per character, a set of spell ids. A character with a school's skill knows that school's first
  spell (MM's). The others are learned from an item that teaches one spell (a spell book or a rune stone; `teaches`
  column in the items tables), used from the inventory: it needs the school's skill at the spell's rank. The reading
  checks (letters, tongue, rune lore) come with letters-runes; the shops that sell them with village-shops.
* Casting: the spellbook (key C, the bar's button) shows the acting character's schools as tabs and the known spells
  with their mana cost; a click picks the spell, a known target spell casts at once, a monster spell aims like an
  attack (the closest in view, or a click on a monster), a character spell asks for a portrait click. Not enough
  mana, not ready (recovering), unconscious: says why in the message line and casts nothing.
* Quick spell: each character sets one (a button in the spellbook); a key (MM's S) casts it like Q attacks. The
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

* The spell list of air, water, earth, spirit, mind and body (fire is decided).
* Fire Resistance: how long it lasts. Fire Bolt at grandmaster: how much faster its recovery.
* Does knowing a school's skill teach its first spell for free (MM's), or does every spell come from a book or
  stone?
* Quick spell key: S (MM's) or another.

## Play-test

* `tests/play/magic-normal-spells.txt`: a party with fire, water, body and mind skills and enough mana, near rats.
* Open the spellbook (C), cast a fire bolt at a rat: the missile flies, mana drops, the rat burns.
* Hurt a character, cast mend on its portrait: health goes up, not past its maximum.
* Set a quick spell, press its key: it casts at the closest monster.
