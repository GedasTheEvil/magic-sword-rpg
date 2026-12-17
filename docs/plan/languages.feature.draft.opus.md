# Languages: the party talks only with people whose tongue a member speaks

Status: draft 2026-12-14, size L, needs first: [knowledge-per-person](solved/knowledge-per-person.feature.md).

## Idea

From the user (2026-12-14): a tongue is a knowledge (plan knowledge; each character's own since plan
[knowledge-per-person](solved/knowledge-per-person.feature.md)), learned for gold from someone who speaks it. A Balt
knows Baltic from birth. In the Order's (Teutonic-like) towns no one speaks
it, so the party must first find someone who teaches Germanic, likely outside the town (a trader, a runaway servant, a
captive, a converted villager). This belongs in the lore too
([game-lore.md](../game-lore.md#tongues-and-letters)).

## Plan

* Four tongues (the user, 2026-12-14): **Baltic** (a Balt's from birth), **Slavic** (the lands east and south), **Germanic**
  (the Order), **Latin** (the clergy, the church's books; reading also needs letters, plan
  [letters-runes](letters-runes.feature.draft.opus.md)).
* The Olden tongue (the user, 2026-12-17; plan [knowledge-per-person](solved/knowledge-per-person.feature.md)):
  every party member speaks it; teachers of tongues, travellers and scholars speak it fluently, traders only its basics,
  villagers not at all.
* Each resident (plan village-npcs) and each building's people have a `speaks ID...` line (default Baltic). Talk
  needs a conscious member who knows one of them (`knows(party, id)`).
* A resident whose tongue the party lacks: the portrait and name show, every dialog option says only "You don't
  understand Baltic." (the resident's tongue; the user, 2026-12-17), no topics, no quests, no teaching.
* Trade without a shared tongue is possible (traders know the Olden tongue's basics, so no haggling): prices 30 % worse than the party's current price, on top
  of the merchant skill's (buy × 1.3, sell × 0.7 of what it would get), even with a grandmaster merchant (the user,
  2026-12-14). The rule in the trade code of plan [village-shops](village-shops.feature.draft.opus.md) if it lands
  first, else this plan adds the factor where prices are computed.
* The path teacher (the user, 2026-12-17): a path leads from Laumkiemis to the region's exit (to the next region);
  along it, apart from the village, lives a Germanic missionary (a lone house) who speaks Olden, Baltic and Germanic
  and teaches Baltic and Germanic. A party without a Balt learns Baltic there; nothing in the first region is
  mandatory, so it may also leave. If the region has no such path yet, this plan draws it (`tools/map/terrain.py`
  paint, never regenerate). Slavic and Latin teachers come with their maps (a Latin one: a monk or a priest).
* mapcheck: a resident's `speaks` names a known tongue (an error otherwise).
* Unit tests: talk allowed / refused by tongue; the trade factor with and without a shared tongue, at grandmaster
  merchant too.
* Lore: game-lore.md's Tongues and letters section (a proposal).

## Play-test

* `bin/game --play tests/play/languages.txt` (a party without a Balt): in Laumkiemis every dialog option says "You
  don't understand Baltic."; trading costs 30 % more.
* Walk the path to the missionary's house, learn Baltic (100 gold): the villagers' topics show, prices normal.
