# Monsters can attack other monsters

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-26, size L, needs [animals-fight-back](../animals-fight-back.feature.md) first.

## Idea

The user, 2026-12-26: different kinds of monsters can attack other monsters. Two things wait for it: wolves that hunt deer
([wolves-hunt-deer](../wolves-hunt-deer.feature.draft.opus.md)) and a mind spell of the higher ranks, Bound Will
([magic-grandmaster](../magic-grandmaster.feature.draft.opus.md): "one living monster fights for the party, 10 seconds a
level"). This plan is the base for both: the fight itself. On shipped maps nothing changes yet, no kind has an enemy.

## Today

The party is the only enemy, all through the code: `Monsters::update` and `think` (`src/world/monsters.cpp`) take one
`PartySpot` to see, chase, reach, face and flee from; the `Bite` and `Shot` events name only the attacker and
`FightState::bite` / `shoot` (`src/rules/fight_state.cpp`) pick a character; a monster's `Missile::target` is a character;
`strikers` / `strike` (turn mode) assume the party; `hit` turns the victim and its kind on the party.

## Rule

* A monster has one target at a time: the party (as now) or another monster. Its states (chase, attack, shoot, flee) work the
  same on both: sight, reach, give up after `GIVE_UP`, nerve.
* Who is whose enemy: a new column in monsters.tsv, `enemies` (families), empty on every row here; and a spell's
  override for a time (whom it fights for), which the spell's own plan casts.
* Choice of target: the nearest enemy it sees, the party before a monster at a like distance; whoever hits it becomes its
  target. Not changed every tick: it keeps one until that is dead, lost, or it is hit by another.
* A blow on a monster: the same hit roll and dice, against its `armour`, less its resistance. Its victim turns on the
  attacker, or flees from it (`timid`, nerve; [animals-fight-back](../animals-fight-back.feature.md)), its kin as on
  the party's blow but at the attacker. The party's standing does not change by it: no one turns hostile to the party.
* Arrows and spells of a monster at a monster: they fly at it and hurt it alone.
* Turn mode: a monster on another strikes in the same round order.

**Experience: the last hit decides** (the user, 2026-12-26). The party gets a monster's experience only when the party lands the
killing blow, whoever hurt it before: then all of it. A monster's kill gives none, also when the party hurt the
victim, and also when the killer fights for the party by a spell (Bound Will). The agent's choices: a drain, a spark or an
arrow of the party's is the party's hit; the corpse and its loot are there either way; reputation (a sacred forest) falls
only for the party's own kill.

## Plan

* `src/world/monsters.*`: a `Spot` for whatever is fought (place, feet, eye, radius), made from the party or a monster, in
  place of `PartySpot` in `think`, the chase and attack in `update`, `sees`, `mayShoot`, `distanceTo`. The party's own
  uses stay (`shy`, `rise`, territory). `Monster` gets its target (none, party, monster index) and who hurt it last.
* The events carry the target; `hit` takes who struck. Step one is this refactor alone, every test and scenario unchanged.
* `src/rules/fight_state.*`: a monster's blow and missile on a monster beside those on a character; the death with or
  without experience. A message only when the party can see it, or none for a hit and one for a death (implementer).
* Reach between two bodies counts both radii; they stop short of each other. Two monsters on each other must not push or stick.
* Cost: enemies are looked for a few times a second, only by monsters with `enemies` or a spell on them, near the party.
  `game/bench` before and after on Pagirys.
* The spell seam: `fightsFor` with seconds left on the monster, tested here, cast by no spell yet.
* Saves: the target is not saved, loaded monsters are calm or on the party as now; health already is, if it is today.
* Unit tests (`monsters_test.cpp`, `fight_state_test.cpp`): two enemy families fight to a death; the party first; a hit
  changes the target; a timid victim flees from the attacker; nerve; an archer at a monster; turn mode; experience and
  reputation by the rule; without `enemies` nothing changes.
* A test map row or a scenario with a wolf pack against rats, enemies of each other there only.
* Docs: design.md Combat (temper, targets, experience), glossary.md, where-is-x.md.

## Play-test

* `bin/game --play tests/play/monsters-fight-monsters.txt` (a test map): wolves and rats that are enemies there. Watch from afar:
  they notice each other, fight, one side dies or flees.
* Walk in, hit one: it turns on you, the others go on or join as you come near.
* The same in turn mode.
