# Alchemy: a mix keeps more of its stronger potion, by the brewer's skill

Status: draft 2027-01-02, size S, needs nothing first.

## Idea

The user, 2027-01-02: two potions mixed take the average of their powers today (`brewPower`, `src/rules/alchemy.cpp`), so a strong one is soon diluted. The result should move to the
stronger side, by the Alchemy skill.

## Rule

* result = max(the brewer's Alchemy power, weaker + (stronger - weaker) x keep), rounded down.
* keep = 50 % at normal, 60 % at expert, 70 % at master, 80 % at grandmaster (the user), **+ 1 % per 2 Alchemy levels** (the user), at most 95 % (the agent's).
* A reagent in a bottle stays as it is: the brewer's power + the reagent's.

With Alchemy 10 at grandmaster (power 50, keep 85 %), a flower of power 100 in a bottle makes 150; mixed twice with a potion of 50: 135, then 122.

## Plan

* `brewPower` alone; whole numbers, no floats. The level is the one every effect reads (with bonuses), as the brewer's power does.
* `skills.tsv`: each rank's text says what a mix keeps.
* Tests: every rank; the level's part; the cap; equal powers unchanged; the brewer's own power as the floor; the numbers above. `alchemy_elements_test.cpp` tests the average today.
* Docs: design/alchemy.md (The elements, Power).

## Play-test

* `tests/play/alchemy-dilution.txt`: a master with a strong and a weak potion. The mix's "Power" in its info box is nearer to the strong one.
