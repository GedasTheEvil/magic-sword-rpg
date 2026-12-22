# Monsters cause conditions on characters, and what each condition does

Status: draft 2026-12-20, size M, needs nothing first.

## Idea

Found 2026-12-20: the characters' conditions (weak, afraid, poisoned, diseased, cursed, insane, paralysed, stoned)
exist and show on the faces, rest and spells cure them, but nothing in play causes them, and most have no effect
("Their effects and cures come with the plans that cause them", [design.md](../design.md#party)). This plan makes
monsters cause them and gives each its effect.

## Plan

* `monsters.tsv`: an `inflicts` column, MM's: a condition and a chance per hit (`poisoned 20%`), the character's
  resistance of its type lowers the chance (poison, body; mind for afraid and insane). First rows: the plague rat
  diseased, the vampire bat weak, the bog dead afraid or diseased (once plan bog-dead is in), a scorpion's reuse poisoned.
* Effects (MM's, numbers in `conditions.tsv`): weak halves damage, spells included
  (the user, 2026-12-22; plan [weak-half-damage](weak-half-damage.feature.draft.sonet.md) does it); afraid cannot attack in melee; poisoned and
  diseased lose health over time (the timers of monster-condition-timers) and diseased heals no health on rest;
  cursed fails some actions; insane hits at random and cannot cast; paralysed and stoned already stop actions.
* Cures that exist (Cure Weakness, the Antidote, rest) then have work; Steady Mind guards against afraid.
* Save: conditions are saved already; their timers if new: a tag and a default.
* Unit tests: the chance with resistance, each effect, the cure.

## Open questions

* Which effects are too harsh early (paralysed, stoned: later monsters only)?

## Play-test

* A play script among plague rats: a character catches the disease, the face shows it, health drips; the herb
  woman's or the temple's cure, or an Antidote for poison.
