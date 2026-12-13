# Monsters that move and fight, and the party fighting them

Status: draft 2026-12-13, size L, needs nothing first. On hold: design questions first: grill the user (see To decide).

## Idea

The first map's quests clear rats and bats; today monsters only stand. design.md Combat: real time by default, a
turn mode on a key; hit and damage rules, recovery times, ranged and magic, what the turn mode freezes: to decide.
The monster table already holds MM's numbers (hp, armour, attack, damage dice, speed, xp, resistances), the Stats
page MM7's provisional attack and damage formulas.

## To decide with the user first (grill)

* Hit and damage: MM7's formulas as on the Stats page, or our own?
* Recovery: per character after an action (MM's), its length from the weapon and speed?
* Turn mode: MM's (monsters and party take turns by recovery order, movement frozen), on which key?
* Monster AI: wander, notice the party (range, sight), chase, attack in reach, flee at low hp (rats MM-like), bats
  flying.
* Death: monster corpses, loot (the loot plan), xp split; the party's: unconscious, dead, the whole party down.
* Ranged (bows, slings) in this plan or later; magic later (open question 1).

## Plan

* After the grill: write the decisions into design.md Combat and this plan's points, then resize.

## Play-test

* `bin/game --map content/maps/test-region`: rats come at the party and bite; the party hits back and kills them,
  gaining experience.
