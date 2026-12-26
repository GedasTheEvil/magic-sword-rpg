# Second-tier promotion: a quest per class

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs, [bog-cave](bog-cave.feature.md), [alchemy-elements](alchemy-elements.feature.md) first. Needs first: [pagan-town](pagan-town.feature.md). Needs first: [order-town](order-town.feature.md). Needs first: [slavic-town](slavic-town.feature.md).

## Idea

Found 2026-12-20: the classes have three tiers ([design.md](../../design.md#party): the second by a quest, the third
by the path), the promotion awards exist (`awards.tsv`, `promotion_*`), but nothing changes a character's class.
This plan builds the promotion and the five second-tier quests.

## Plan

* The mechanism: a quest's reward `promote CLASS_ROW` moves every party member of the class's tier-1 row to its tier-2
  row (MM's: the whole party's members of that class), gives the award, counts the new row's health and mana back
  over the levels (as plan tier3-perks says), raises the class's skill maximums. The Stats page shows the new name.
* Five quests (`quests.tsv`), one per class: Fighter to Champion, Hunter to Tracker, Missionary to Cleric, Sorcerer
  to Elementalist, Herbalist to Alchemist. A level the party reaches around 10 (agent's default); the texts our own.
* Where (the user, 2026-12-20): none in Laumkiemis; the givers live in the three regions the duke's errand sends the
  party to (plan [dukes-errand](dukes-errand.feature.md)). By homeland (confirmed by the user, 2026-12-23):
  Medvėgalis (the pagans, plan pagan-town): Sorcerer and Herbalist; Ritterburg (the Order, plan order-town):
  Fighter; Belozersk (the Slavs, plan slavic-town): Hunter. The task itself may lead elsewhere (the Fighter's to the
  bog cave in Pagirys).
* The Missionary's (the user, 2026-12-23; before, the fort's church): given by a monk in Kernavė's church (building
  `town_church`; Father Dietmar keeps it already: him, or a monk beside him, the implementer's choice). The task
  (the user, 2026-12-23): bring a broken bell, left beside the road (a `bring` goal).
  * The bell is only the first part of the second promotion (the user, 2026-12-23). The monk takes it for repairs and
    gives the party an allowance to hire craftsmen, who rebuild the church in the party's own land, at its fort, but do
    not complete it: plan [fort-church](../fort-church.feature.draft.opus.md). The bell stays in repairs until the third
    promotion's quest, where the archbishop hands it over (plan [fort-temple](../fort-temple.feature.draft.opus.md)).
  * Two parts (the user, 2026-12-23): the bell can be returned before the fort is the party's, and pays a part of the
    experience; the promotion comes only with the second part, the craftsmen brought and the church rebuilt. This plan
    builds the first part; the second waits for plan fort-church.
  * The story, told by the giver only: a simple merchant carted the bell; wolves attacked the wagon, the
    horses bolted, the bell fell on the rocks and broke. The merchant ran, is too ashamed to come back and hides
    somewhere; the party never meets him.
  * The bell is one big item, about half of a character's grid (14 x 9 cells): 7 x 8 cells (the agent's number). No
    weight, the grid is the limit. The offer warns that one of the party must clear their pack for it. Not for sale.
  * The agent's proposals, open to change: it was cast in Ritterburg, so it lies by Kernavė's north road, off the way to
    Ritterburg, among rocks, with a broken cart (decor) beside it; the monk wants it since the bronze can be cast again.
    Picked up once, never back (saved); there before the quest is given too. No wolves needed: plan
    [wolves](wolves.feature.md) may put a pack there later.
* The Hunter's (the user, 2026-12-20): a generic "kill a strong animal" quest, given in Belozersk: an old giant
  bear (confirmed by the user, 2026-12-20), a new model, a single monster row, far stronger than the wolves, in a
  Slavic forest near the town; a `kill` goal on that monster.
* The Sorcerer's (the user, 2026-12-20, an idea): four "Proofs" of the elements from four dungeons, plan
  [sorcerer-proofs](../sorcerer-proofs.feature.draft.opus.md) (on hold). The proofs can be brought all at once
  or one by one (the user, 2026-12-23): each pays a quarter of the experience, the promotion comes with the fourth. The
  first is the Proof of fire, the quest item at the end of plan
  [fire-proving-grounds](fire-proving-grounds.feature.md); the other three wait for their dungeons, so no
  Sorcerer is promoted before those are built.
* **Quests in stages** (the user, 2026-12-23), so that a long quest pays something early, and so that a stage can be
  built and play-tested before the others exist. Two kinds:
  * parts in order (the Missionary's): each part has its own goal, texts and share of the experience; the next opens when
    the one before is done. The `needs` column of `quests.tsv` may carry it already: a row per part.
  * pieces in any order (the Sorcerer's proofs): a `bring` goal whose items are taken one by one, each paying its share;
    several at once pay together. A piece can be a group of items (the Herbalist's: a whole group in one go). The pieces given are saved: a new tag, none for old saves.
  * The promotion, the award and any gold come with the last stage. The log says what is still missing ("Proofs brought:
    fire. Missing: air, water, earth.").
* This plan builds the mechanism, the stages, the Fighter's, the Hunter's and the Herbalist's whole quests, the
  Missionary's first part and the Sorcerer's quest with the pieces that exist.
* **Tier 2 only** (the user, 2026-12-23): the third tier comes later, not in this plan. These givers promote to the second
  tier; who gives the third: plan [path-choice](../path-choice.feature.draft.opus.md). The Hunter's giver in Belozersk is a
  hunter and neutral, neither for the Order nor for the Balts: his talk takes no side. Write this, the
  Missionary's and the Sorcerer's changes into design.md (Party) and game-lore.md (The path and betrayal).
* **Honorary promotion** (the user, 2026-12-20, MM7's way): every promotion quest is open to every party; a party
  with no member of the class gets the award "Honorary <the promoted class's name>" (`awards.tsv`, a row per
  promotion).
* The third tier by the path: plan [path-choice](../path-choice.feature.draft.opus.md).
* Save: the class row is saved; the award too. No new tag expected.
* Unit tests: the promotion of the right members only, the counted-back health and mana, the award.

* The Fighter's (the user, 2026-12-20): "Proof of bravery", clear the bog cave (plan
  [bog-cave](bog-cave.feature.md)), a `kill` goal on its map.
* The Herbalist's (the user, 2026-12-20), the simplest: "Spirit of Alchemy", tied to the Alchemy skill. A `bring`
  goal: 5 reagents, one of each colour (a reagent that makes sky-blue, rose, yellow, white, dark), 5
  potions of normal rank (default: one of each different normal mix in `alchemy.tsv`), one of every expert-rank mix,
  and 2 master-rank potions (two different). At promotion time the Herbalist is not a master yet: the party buys the
  master potions (a town's alchemist shop) or finds them (agent's default: the last chamber of the bog cave, plan
  bog-cave, and a town's shop). The goal reads the ranks from `alchemy.tsv`, so new rows change it without code.
  Giver: a herb woman or Žiniuonė of Medvėgalis (agent's default).
  In stages (the user, 2026-12-23), in any order: the reagents in one go, the normal potions in another, the master
  potions in another, each paying its share of the experience; the promotion with the last. The expert potions, which
  the user did not name, are a go of their own (the agent's reading): four shares, a quarter each.

## Built

* A quest row gained `promote CLASS_ROW` and `part`, a goal gained `pieces` ([design.md](../../design.md#quests), Stages and
  Promotions). Saved: `quest-piece ID NAME`, none in an old save. A map line `item` lays a quest item on the ground
  ([design.md](../../design.md#maps)).
* Whole now: the Fighter's and the Hunter's. In part: the Herbalist's three lots of four, the Sorcerer's one proof of
  four, the Missionary's bell.

Decided by the agent (all numbers and names in tables, easy to change):

* The people: Sieghard, the master of arms, in the commander's hall in Ritterburg; Tikhon, in an izba over the ford from
  Belozersk; Milda, the žiniuonė, and Tarvydas, an old sorcerer, in Medvėgalis; Father Dietmar himself for the bell.
* A whole quest 8000 experience each, a quarter 2000, the bell 2000; gold 1000 (Fighter, Hunter) and 500 (Herbalist, with
  the last lot).
* **The master potions**: the draft took them as bought or found, but `alchemy.tsv` has no master mix, so no such potion
  existed when this plan was built. Since plan [alchemy-master](alchemy-master.feature.md) (the same day) the
  charm seller in Kernavė sells two: the Herbalist's quest can be finished.
* The expert lot is one of every expert mix (13 potions).
* The honorary award goes to all four, only when the party has no member of the class, whatever their tier.
* The bear: 260 health, 4d8 a blow, faster than a walking party, 20 m sight. For a party of about level 10 with bows.
* The scenario command `quest ID met`, for the play-tests of a kill quest's reward.

## Play-test

* `bin/game --play tests/play/promotion-quests.txt`: the Hunter's, start to end: Tikhon, the bear in the west, back.
* `bin/game --play tests/play/promotion-quests.fighter.txt`: Sieghard's reward, the bog cave cleared: Champion on the Stats page.
* `bin/game --play tests/play/promotion-quests.bell.txt`: the bell by the road; clear a pack; to Father Dietmar.
* `bin/game --play tests/play/promotion-quests.sorcerer.txt`: the Proof of fire to Tarvydas: a quarter, "(1 of 4)" on the Awards page (I, then A).
* `bin/game --play tests/play/promotion-quests.herbalist.txt`: three lots to Milda, the fourth (master potions) from Kernavė's charm seller; all four at once: plan alchemy-master.
