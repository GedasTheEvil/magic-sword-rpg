# The hunt in the sacred forest: the Hunter's third promotion for the Order

Status: draft 2026-12-22, size M, needs [path-choice](path-choice.feature.draft.opus.md), [reputation](solved/reputation.feature.md), [order-town](solved/order-town.feature.md), [tier3-perks](solved/tier3-perks.feature.md), [forest-wildlife](forest-wildlife.feature.draft.opus.md) first. On hold: an idea for now, to refine with the user (2026-12-22).

## Idea

The user, 2026-12-22 (an idea for now): the Baltic lands have sacred forests where hunting is forbidden
([game-lore.md](../game-lore.md#sacred-forests)). The Order's side quest for the Hunter's third promotion (Warden of the
Order) is a hunt in one of them. The Balts' hostility grows with it. The quest is optional.

## Plan

* The quest: from the Order (Ritterburg, plan [order-town](solved/order-town.feature.md)), for a party on the
  Christian path (plan [path-choice](path-choice.feature.draft.opus.md)): kill the giant white stag in a sacred forest in
  the Baltic lands. Its reward promotes the Hunter to Warden of the Order.
* The animal (the user, 2026-12-26): a giant white stag, only a texture change. The `stag` model of plan
  [forest-wildlife](forest-wildlife.feature.draft.opus.md) with a white coat: a `coats` entry in `animal_set.py`, a `COATS`
  function, and a monsters.tsv row (`stag_white`) with its `texture` and a bigger `size`, `speed` in the same ratio, as
  `horse_dark` is made. Its health, attack and experience: a quest's single strong beast, as `bear_old`.
* The cost: the sacred forest's penalty with the Balts (plan [reputation](solved/reputation.feature.md)), on top
  of what the path choice took. The talk warns of it, without numbers, so it is a knowing choice.
* Refused or not taken: the Hunter stays a Tracker; nothing else is lost.

## Open questions (to refine with the user)

* Which forest: Pagirys' own, or one in a later region.
* The Pagan path's counterpart (Girinis). The agent's proposal: guard the same forest against the Order's hunters.

## Play-test

* To be written when refined.
