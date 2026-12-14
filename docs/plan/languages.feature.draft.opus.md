# Languages: the party talks only with people whose tongue a member speaks

Status: draft 2026-12-14, size L, needs first: [knowledge](knowledge.feature.draft.opus.md).

## Idea

From the user (2026-12-14): a tongue is a knowledge (plan knowledge, party-wide), learned for gold from someone who
speaks it. The party starts with Baltic because it is from here. In the Order's (Teutonic-like) towns no one speaks
it, so the party must first find someone who teaches Germanic, likely outside the town (a trader, a runaway servant, a
captive, a converted villager). This belongs in the lore too
([game-lore.md](../game-lore.md#tongues-and-letters-proposal)).

## Plan

* Four tongues (the user, 2026-12-14): **Baltic** (the start), **Slavic** (the lands east and south), **Germanic**
  (the Order), **Latin** (the clergy, the church's books; reading also needs letters, plan
  [letters-runes](letters-runes.feature.draft.opus.md)).
* Each resident (plan village-npcs) and each building's people have a `speaks ID...` line (default Baltic). Talk
  needs the party to know one of them (`knows(party, id)`).
* A resident whose tongue the party lacks: the portrait and name show, the dialog is one line that says nothing
  ("She speaks words you do not understand." / a short phrase of her own, our own wording), no topics, no quests, no
  teaching.
* Trade without a shared tongue is possible (by pointing): prices 30 % worse than the party's current price, on top
  of the merchant skill's (buy × 1.3, sell × 0.7 of what it would get), even with a grandmaster merchant (the user,
  2026-12-14). The rule in the trade code of plan [village-shops](village-shops.feature.draft.opus.md) if it lands
  first, else this plan adds the factor where prices are computed.
* Teachers: a Germanic teacher outside an Order town (none exists yet: put one in Laumkiemis for the test, a trader who
  travels to the Order's lands; the real one comes with the first Order map). Slavic and Latin teachers come with
  their maps (a Latin one: a monk or a priest).
* mapcheck: a resident's `speaks` names a known tongue (an error otherwise).
* Unit tests: talk allowed / refused by tongue; the trade factor with and without a shared tongue, at grandmaster
  merchant too.
* Lore: game-lore.md's Tongues and letters section (a proposal).

## Play-test

* `bin/game --play tests/play/languages.txt`: a resident who speaks only Germanic: talk shows the not-understood
  line, no topics; trading with them costs 30 % more. Learn Germanic from the trader, talk again: the topics show,
  prices normal.
