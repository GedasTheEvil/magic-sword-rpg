# Monster conditions: slowed, stunned, held, frightened, calmed

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-15, size M, needs [magic-expert](../magic-expert.feature.md), [weapon-armour-ranks](weapon-armour-ranks.feature.md) first.

## Idea

Spells and blows that change a monster's state (MM's slow, stun, charm, fear), on the timers of plan
[monster-condition-timers](monster-condition-timers.tooling.md). Refined 2026-12-24 by the skill audit
([skills-audit.md](../../skills-audit.md)). See Life from expert shows the states. May be implemented without the user
(2026-12-23: "drafts AND the implementation"); names and numbers open to change.

## Plan

### The conditions (`MonsterCondition`, `src/world/monsters.h`)

| Condition | Does | Ends |
|---|---|---|
| Slowed | speed / divisor, its recovery x 2 | time |
| Stunned | no move, no blow, no shot | time |
| Held | as stunned | time |
| Frightened | flees, as Turned | time, or a hit |
| Calmed | no longer hostile, goes home; does not notice the party | time, or a hit on it |

* In the queries `canAct`, `speedFactor`, `flees` and one new `calmed`; nothing else reads the timers. The slow's divisor
  is a field beside the timer, as `waste` is.
* **Resisted**: the length x (100 - the monster's resistance to the spell's type) / 100; below one second: "Ooze is not
  slowed". Immune: nothing. The undead resist mind already, so fear and calm slide off them.
* A new one of the same kind renews, never adds up. Not saved (a monster's wounds are not either). In turn mode the
  timers run in the monsters' walk phase, as the wasting's, so a stun always costs the next attack phase.
* A calmed villager or guard stays provoked: calm ends the chase, not the map's `provoked`.
* The info screen names them (`monster_info`); a stunned one stands still in its idle clip, the message line tells.

### The spells (expert; cells expert, master, grandmaster; lengths in game minutes = real seconds)

| id | Name | School | Mana | Recovery | Target | Effect | Size | Length |
|---|---|---|---|---|---|---|---|---|
| heavy_feet | Heavy Feet | earth | 3 | 2 | monster | slow | 2 4 8 (divisor) | 0:10 0:15 0:20 |
| knock_down | Knock Down | earth | 5 | 2.5 | monster | stun | - | 3:0 4:0 5:0 |
| dread | Dread | mind | 5 | 2.5 | monster | frighten | - | 5:1 5:2 5:3 |
| calm | Calm | mind | 6 | 2.5 | monster | calm | - | 30:5 60:10 60:30 |

* They fly as a bolt without damage and set the condition where it lands; angering as a hit does, Calm aside.
* Ice Spear slows its target for 5 seconds by half; Icy Breath too, once plan
  [magic-expert-effects](../magic-expert-effects.feature.md) is in (the later of the two plans adds it).
* Books, stones (earth), scrolls and sticks as plan magic-expert's rules. Sold: earth Visvaldas (M, stones); all four
  books Ambrosius (R); scrolls of Knock Down and Calm, 2 each, Skaistė (K).

### The weapons (plan [weapon-armour-ranks](weapon-armour-ranks.feature.md) left them for here)

* Mace at master, staff at master (on top of what their ranks do since weapon-armour-ranks; say it in `skills.tsv`'s
  text too): a hit that lands stuns for 2 seconds by a chance of the skill's level in percent, at
  most 30. Mace at grandmaster: by the same chance holds for 5 seconds instead. Physical immune: never.
* The chance stands in the skill's text and in the Stats page's damage box: a visible number, no hidden luck.

## Unit tests

`tests/unit/monsters_test.cpp`, `fight_state_test.cpp`: each condition's queries; slow's walk and recovery; a hit ends fear
and calm; resisted lengths, an immune one; a stunned monster misses its attack phase in turn mode; the mace's roll with a
fixed seed; the info's names.

## As built (the implementer's choices, open to change)

* **No endless hold**: each further stun, hold, fright or calm on the same monster lasts half the one before, each kind by
  itself; under a second it does not take ("shakes it off"); forgotten after 60 seconds free of that kind
  (`Monster::suffer`, `HARDENED_SECONDS`). It holds for every monster, no list of bosses. A slow does not wear off so.
* Measured, one expert of level 6 (Bruno 70 mana, Eglė 84, Meditation 4) who does nothing else, nobody striking. The old
  bear's first bite: Knock Down alone 6 s, Dread 27 s, Calm 122 s, all three in a row 152 s. Of the next five minutes it is
  out 8 %, 27 %, 79 %, 83 %; a hit ends the fright and the calm, so a party that fights has only the stuns: 4.5 s a minute.
  Five wolves from 10 m: the first bite after 1.4 s whatever is cast; out 3 %, 6 %, 34 % of the time, the mana gone.
* A frightened one keeps its place: over, it comes again if it sees the party, else goes home. Turn Undead goes by the same
  rule now (before, the turned one made its new home where it had fled to).
* A miss ends neither fright nor calm. A calmed one does not mind its kin being struck. Calm ends a fright, Dread a calm.
* In turns a slowed one strikes every second round. Its legs move slower too. A shot under way is spoilt by a stun.
* spells.tsv's `condition` cell names what an `afflict` spell or a damage spell brings, `length` how long: no new column;
  Great Dread, Ice Burst and the like need a row only.
* A calmed beast of a sacred grove struck counts as prey, as any that had not come for the party.
* Pictures: a snail, a stunned head under stars, a screaming and a sleeping face.
* Prices by plan magic-expert's rule: books 160, 200, 200, 240; stones 135, 170; scrolls 55 to 80; sticks 45, 55.

## Play-test

* `bin/game --play tests/play/monster-conditions.txt`: Eglė an expert of earth and water, Bruno of mind, Darius a master
  with a mace; the wolves 25 m ahead, walk on.
* 4 and Z, Heavy Feet: the wolf limps. 3 and Z, Dread: a wolf runs, and comes back.
* Calm from Bruno's book (C): it goes home until hit. Knock Down from Eglė's: it stands. A second one lasts half as long.
* Darius' mace stuns at times ("; it is stunned"); his Stats page's melee Damage says 12 %.
