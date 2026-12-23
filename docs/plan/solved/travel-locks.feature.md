# Travel not offered until it is granted: the way to the fort

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-22, size S, needs nothing first.

## Idea

The user, 2026-12-22: the party cannot travel to its fort (Vilkakalnis) until the duke's quest is completed and the
party is granted the land. Until then the travel is **not offered**. The [world map](world-map.feature.md)
does show the fort, whole: it was drawn before the fort was destroyed. The ruin is a surprise for the party that comes
to claim its reward.

## Plan

* A region's edge may name the quest that opens it: `edge SIDE REGION DAYS [needs QUEST]` (`readEdge`,
  `src/world/region.cpp`; a quests.tsv id). Until that quest is done (rewarded) the edge behaves as one with no
  neighbour: no prompt, no name, no message.
* The same condition for a coach route (plan [coach](coach.feature.md)): a locked route has no tile. Whichever
  of the two plans comes second adds it.
* Opened, it stays open. The state comes from the quests done, which are saved already: nothing new in the save.
* One rule, GL-free, asked by the edge prompt and the coach (`world/links.*`, `tripOver` or its caller).
* `bin/mapcheck`: an unknown quest id is an error.
* The first use: Vilkakalnis' region once it is drafted (its fort arc is not yet), opened by the errand's last quest
  (plan [dukes-errand](../dukes-errand.feature.draft.opus.md)). Until then the rule is shown on the test regions
  (`content/maps/test/`).
* Unit tests: a locked edge gives no trip, opens when the quest is done, stays open after save and load; the checker's
  error. Docs: design.md Links, glossary, where-is-x.

## As built (2026-12-22)

* `needs QUEST` on an edge and on a coach route, one rule (`wayOpen`, `world/links.*`). The M map names a locked
  neighbour neither.
* Unknown quest ids: `bin/mapcheck` for edges, `bin/tablecheck` for coaches (the game checks both at the start).
* For scripts: `quest ID done`.

## Play-test

* `bin/game --play tests/play/travel-locks.txt` (the test region, the quest not done): walk forward to the edge: nothing
  is asked, the map names no neighbour there.
* `bin/game --play tests/play/travel-locks.done.txt` (the quest done): the same edge asks to travel.
