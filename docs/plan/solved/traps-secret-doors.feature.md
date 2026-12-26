# Traps and secret doors: perception and disarm traps get their use

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-15, size M, needs [dungeon-chests](../dungeon-chests.feature.md) first.

## Idea

Two skills taught by six people do nothing at any rank: no code reads `Skill::Perception` or `Skill::DisarmTraps`. From
the magic talk (2026-12-15): Far Sight at grandmaster also shows traps and secret doors on the minimap. Refined 2026-12-24
by the skill audit ([skills-audit.md](../../skills-audit.md)). May be implemented without the user (2026-12-23: "drafts AND
the implementation"); numbers open to change.

## Plan

* **Power** as Identify item's (`identifyPower`): level x 1, 2, 3 by rank, a grandmaster anything. A difficulty of 1 to 20
  on the thing. Enough power or not: no roll, no hidden luck (MM rolls).
* **Perception** is the party's best conscious member's; it works by itself. **Disarm traps**: the selected character's.
* **Traps**: a table `content/tables/traps.tsv`:

| id | Name | Type | Damage | Hits | Condition |
|---|---|---|---|---|---|
| needle | Poisoned needle | poison | 2d6 | the one who opens | poisoned |
| flame | Flame trap | fire | 4d6 | the party | |
| frost | Frost trap | water | 4d6 | the party | |
| stones | Falling stones | earth | 3d8 | the party | |
| foul_air | Foul air | body | 2d6 | the party | weak |

  Through `damageCharacter`, so the resistances count. One whose own perception power reaches the difficulty takes half.
* **On a chest**: `trap KIND DIFFICULTY` at the chest's line. Perceived within 4 m: the hint says "Chest: a poisoned needle
  in the lock (Space to disarm)". Space then: enough power disarms it for good, "Darius disarms the poisoned needle", and
  the next opens; too little sets it off. Shift + Space opens without trying. Not perceived: the hint says nothing, opening
  sets it off, then the chest opens all the same. The selected one is who opens.
* **On the floor**: `trap ID SECTOR KIND DIFFICULTY` in indoor.map; a step onto the sector's floor sets it off, once.
  Perceived within 5 m and in sight: it shows (a decor `trap_plate`, a stone set lower, with a faint glint), the hint names
  it; Space within 2 m disarms or sets it off. Monsters never set one off. No trap kills outright: a full health party of
  the dungeon's level loses at most a third.
* **Secret doors**: `mover ... secret DIFFICULTY` on a mover with `trigger use` whose faces keep the wall's texture.
  Perceived within 5 m, in sight: the hint "A hollow wall: Space to open" and a thin dark line round it. Unperceived it opens
  too for who presses Space at it (a careful player needs no skill), but nothing tells of it. It stays open (`stay`).
* **Far Sight at grandmaster**: traps red and secret doors white on the minimap within its radius.
* **Saved**: `MapState::traps`: sprung or disarmed by id, a chest's by the chest's id; seen ones too. A new tag, an old
  save: all armed. The map checker: a trap's sector exists, a secret door leads somewhere reachable, nothing a quest
  needs lies behind one.
* **Placed**:

| Map | What |
|---|---|
| bat-cave | the chest: needle 2 |
| bog-cave | the nook's chest: needle 4; the bank's chest: foul_air 8; a floor trap in the narrow way: stones 6 |
| fire-proving-grounds | the nook's chest: flame 8; a floor trap in the way east: flame 5 |
| bog-cave | a secret door off the root chamber's dry east side, difficulty 6, a small room of peat, a chest of level 3 |
| fire-proving-grounds | a secret door in the west side of the hall of the first fire, difficulty 8, a keeper's cell, a chest of level 3 |

* `skills.tsv` texts of both skills; design.md Party and Maps; docs of the map format.

## As built (the agent's choices, open to change)

* A chest's trap disarmed with too little power goes off and the chest stays shut until the next Space. A trap that goes
  off on opening: two lines on the message line, what it did and what was found.
* Flame and frost do 3d6 (not 4d6), stones 2d8+2 (not 3d8): the worst roll of the plan's dice took 40 % of a level 10
  party's health (242), over the plan's own third.
* A trap never takes a character past unconscious (as a fall).
* A floor trap's sector is at most 1.6 m wide and dry; both placed plates can be walked round. The bog cave's narrow way
  lies under water: a dry sill was built across it for the plate.
* Secret doors all have one size, 1.6 x 2.1 m: the crack round them is one model. They stay open always (no `stay` word).
* The needle is for chests only. In a chest the foul air is a "jar of foul air".
* The checker also asks, indoors, that lying items are in reach, and that no monster, item, mark or exit is behind a
  secret door only.
* Far Sight at grandmaster shows them perceived or not. The minimap and the map screen leave out a room behind a shut
  secret door.
* Scenario fields `traps` (armed) and `found`.

## Unit tests

`tests/unit/traps_test.cpp`: power against difficulty at each rank; perceived or not; disarmed, failed, sprung once; half for
the perceptive; the resistance cuts; the damage at most a third for the dungeon's level; the secret door both ways; save round
trip, an old save; every shipped trap and secret door by the checker.

## Play-test

* `tests/play/traps-secret-doors.txt`: a party with a Hunter, perception 4 and disarm traps 4 at expert, before the bog
  cave's nook.
* The chest's needle is seen and disarmed. In the narrow way a stone plate shows; stepped on, stones fall. In the root
  chamber a hollow wall opens.
* `traps-secret-doors.blind.txt`: the same without the skills: nothing is told, the needle stings.
