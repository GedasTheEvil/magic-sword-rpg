# Alchemy: the grandmaster's rare mixes and the memory of failures

Status: draft 2026-12-20, size M, prio low, needs [alchemy-base](solved/alchemy-base.feature.md) first. On hold: only a third tier Herbalist reaches grandmaster (skills.tsv), so nobody can use it before [third-promotions](mechanics.third-promotions.feature.draft.opus.md); the rare rows wait for the user.

## Idea

The user, 2026-12-20: the grandmaster alchemist keeps a list of failed combinations and refuses to mix one that
would explode a second time. Found by trial and error: an unknown pair explodes the first time. Only pairs tried
after reaching grandmaster count. Split from the former alchemy-mixes.

## Plan

* **The memory of failures**: a character with Alchemy at grandmaster keeps a list of the pairs that exploded in
  their hands since they reached grandmaster (failures before do not count). A pair on the list is refused,
  nothing lost: the message line says why ("Darius remembers: these two explode"). An unknown pair still explodes
  the first time. Per character, the brewer's own list (another character, or the same before grandmaster, explodes
  as before). Saved: a new tag, an empty list for old saves.
* **The rare rows** at grandmaster: one or two (candidates: MM's permanent +1 to an attribute, a long chain each).
* design.md Alchemy; unit tests: the first try explodes, the second is refused, a failure before grandmaster is not
  listed, another character's list is its own, the save round trip and an old save.

## Proposal (the skill audit, 2026-12-24)

* Two rare rows, each drunk once in a character's life, as MM's: potion_attack + potion_damage = Potion of the old oak,
  + 5 might for good; potion_armour + potion_mana = Potion of the clear spring, + 5 intellect and personality for good.
  A list of the ones drunk is saved per character. The memory of failures as planned: `Character::failedMixes`.
* The teacher: Milda, as she is, once the Herbalist's third promotion exists.

## Open questions (to refine with the user)

* The rare rows; permanent attribute potions: yes or no, how many per character.

## Play-test

* `bin/game --play tests/play/alchemy-grandmaster.txt` (a grandmaster alchemist with a few essences): mix an
  unknown pair: it explodes; the same pair again: refused, nothing lost.
