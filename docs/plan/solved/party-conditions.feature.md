# Monsters cause conditions on characters, and what each condition does

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs nothing first.

## Idea

Found 2026-12-20: the characters' conditions (weak, afraid, poisoned, diseased, cursed, insane, paralysed, stoned)
exist and show on the faces, rest and spells cure them, but nothing in play causes them, and most have no effect
("Their effects and cures come with the plans that cause them", [design.md](../../design.md#party)). This plan makes
monsters cause them and gives each its effect.

## Plan

* `monsters.tsv`: an `inflicts` column, MM's: a condition and a chance per hit (`poisoned 20%`), the character's
  resistance of its type lowers the chance (poison, body; mind for afraid and insane). First rows: the plague rat
  diseased, the vampire bat weak, the bog dead afraid or diseased (once plan bog-dead is in), a scorpion's reuse poisoned.
* Effects (MM's, numbers in `conditions.tsv`): weak halves damage, spells included
  (the user, 2026-12-22; plan [weak-half-damage](../weak-half-damage.feature.draft.sonet.md) does it); afraid cannot attack in melee; poisoned and
  diseased lose health over time (the timers of monster-condition-timers) and diseased heals no health on rest;
  cursed fails some actions; insane hits at random and cannot cast; paralysed and stoned already stop actions.
* Cures that exist (Cure Weakness, the Antidote, rest) then have work; Steady Mind guards against afraid.
* Save: conditions are saved already; their timers if new: a tag and a default.
* Unit tests: the chance with resistance, each effect, the cure.

## As built

* `rules/afflictions.*`; numbers in `conditions.tsv` (`resist`, `drain`, `every`, `fumble`), `monsters.tsv` `inflicts`.
* The drain never takes the last health point. No new save data: it follows `conditionSince` and the clock; `drainedTo`
  is not saved (a load starts at its clock).
* Added: the herb woman's cure (30 gold, `buildings.tsv` `cure`), as Pagirys has no temple yet. A party all paralysed or
  stoned wakes at the village freed (it would be down again at once).
* Left out: weak's half damage (plan weak-half-damage).
* The open question (too harsh early): no monster paralyses or stones; a unit test holds that until it is decided.

## Play-test

* `bin/game --play tests/play/party-conditions.txt`: a plague rat ahead. Fight it: "... is diseased" on the message line,
  the sick face, 1 health lost every 30 game minutes; a rest (R) gives mana but no health.
* `bin/game --play tests/play/party-conditions.herb.txt`, F: Žieda's tile "Cure the party for 30"; after it all are well.
* In the second one, character 3 is cursed and stays so: only a church or temple lifts that.
