# Languages: the party talks only with people whose tongue a member speaks

Status: draft 2026-12-14, size L, needs first: [knowledge](knowledge.feature.draft.opus.md).

## Idea

From the user (2026-12-14): a tongue is a knowledge (plan knowledge), learned for gold from someone who speaks it. The
party starts with the Baltic tongue because it is from here. In the Order's (Teutonic-like) towns no one speaks it, so
the party must first find someone who teaches the Order's tongue, likely outside the town (a trader, a runaway
servant, a captive, a converted villager). This belongs in the lore too ([game-lore.md](../game-lore.md#tongues-and-letters-proposal)).

## Plan

* Each resident (plan village-npcs) and each building's people have a `speaks ID...` line (default: the Baltic
  tongue). Talk needs `partyKnows` one of them.
* A resident whose tongue the party lacks: the portrait and name show, the dialog is one line in their voice that
  says nothing ("He speaks words you do not know." / a short phrase in the foreign tongue, our own wording), no
  topics, no quests, no trade, no teaching. Shops: the trader still sells by pointing (implementer's choice: allowed
  at a worse price, or refused; propose allowed, MM-like merchant prices +50 %), say which.
* The tongues to start with: Baltic (start), the Order's tongue; later others as their regions come (Ruthenian-like,
  Polish-like, Latin for the clergy: proposals in game-lore.md). Names are working names; ours, not real ethnonyms in
  the UI if the user prefers (ask at the play-test).
* A teacher of the Order's tongue placed outside an Order town (none exists yet: put one in Laumkiemis for the
  test, a trader who travels to the Order's lands; the real one comes with the first Order map).
* mapcheck: a resident's `speaks` names a known tongue (an error otherwise).
* Unit tests: talk allowed / refused by tongue, any member suffices.
* Lore: game-lore.md's Tongues and letters section (written with this draft, a proposal).

## Play-test

* `bin/game --play tests/play/languages.txt`: a resident who speaks only the Order's tongue: talk shows the
  not-understood line, no topics. Learn the tongue from the trader, talk again: the topics show.
