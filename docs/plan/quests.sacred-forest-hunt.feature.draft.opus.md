# The hunt in the sacred forest: the Hunter's third promotion for the Order

Status: draft 2026-12-22, size M, needs [path-choice](solved/path-choice.feature.md), [reputation](solved/reputation.feature.md), [order-town](solved/order-town.feature.md), [tier3-perks](solved/tier3-perks.feature.md), [forest-wildlife](solved/forest-wildlife.feature.md), [path-envoys](events.path-envoys.feature.draft.opus.md) first.

## Idea

The user, 2026-12-22, refined 2026-12-28: the Baltic lands have sacred forests where hunting is forbidden
([game-lore.md](../game-lore.md#sacred-forests)). The Order's side quest for the Hunter's third promotion (Warden of the
Order) is a hunt in one of them. The Balts' hostility grows with it. The quest is optional.

## Plan

* The quest: from the Order (Ritterburg, plan [order-town](solved/order-town.feature.md)), for a party on the
  Christian path (plan [path-choice](solved/path-choice.feature.md)): kill the giant white stag in a sacred forest in
  the Baltic lands. Its reward promotes the Hunter to Warden of the Order.
* The animal (the user, 2026-12-26): a giant white stag, only a texture change. The `stag` model of plan
  [forest-wildlife](solved/forest-wildlife.feature.md) with a white coat: a `coats` entry in `animal_set.py`, a `COATS`
  function, and a monsters.tsv row (`stag_white`) with its `texture` and a bigger `size`, `speed` in the same ratio, as
  `horse_dark` is made. Its health, attack and experience: a quest's single strong beast, as `bear_old`.
* The cost: the sacred forest's penalty with the Balts (plan [reputation](solved/reputation.feature.md)), on top
  of what the path choice took. The talk warns of it, without numbers, so it is a knowing choice.
* Refused or not taken: the Hunter stays a Tracker; nothing else is lost.

## The forest (the user, 2026-12-28)

* A forest near Medvėgalis, not Pagirys' grove. The place is the agent's: the deep wood north of the fort, in the region's own map, a
  circle of about 45 m round 295 70 (`sacred X Z RADIUS NAME...` in `content/maps/regions/medvegalis/region.map`; look at the map first). The
  herd at 295 105 then stands in it: its deer cost reputation too.
* **A warning on coming near**, before the border: a line on the status bar, "This seems like the sacred forest. Let's turn back."
  Once per approach, again only after the party has gone well away. The agent's: about 20 m outside the circle.
* **No hard restriction**: no wall, no refused step, no question to answer. The party may walk on in; the line on entering
  (`Exploration::updateHints`) and the penalty for a kill stay as they are.
* The warning is this forest's, not every `sacred` line's: the grove of Medvėgalis is a place of worship by the village, where "turn back" is
  wrong (the agent's). So an optional word on the `sacred` line turns it on.
* The stag stands deep in the circle, and only once the quest is taken (the agent's), so nobody kills it before.
* Offered only on the Christian path: the gate for that is described in plan [third-promotions](mechanics.third-promotions.feature.draft.opus.md);
  whichever plan comes first builds it.
* Tests: the warning near, once, not at the grove; entering is free; the stag's kill costs the Balts' penalty and promotes the Tracker. Docs:
  design.md (Reputation), game-lore.md (Sacred forests), glossary.md.

The Pagan path's counterpart (Girinis) is plan [promotion-girinis](quests.promotion-girinis.feature.draft.opus.md)'s, not this one's.

The pay and the level (the user, 2027-01-02): 78 000 experience for the Hunter, 51 000 for the others, a party of level 25; plan [third-promotions](mechanics.third-promotions.feature.draft.opus.md).

## Play-test

* A Christian party with a Tracker in Ritterburg: take the quest; the talk warns of the Balts' anger.
* A second script south of the wood by Medvėgalis: walk north. The warning comes on the status bar before the border, and nothing stops you.
* Kill the white stag, go back: the Tracker is a Warden of the Order, the Balts like the party less.
