# A quest graph: what unlocks what, and the dead ends

Status: solved 2026-12-27. Was: draft 2026-12-26, size S, needs nothing first.

## Problem

The user, 2026-12-26. 14 quests today, tied by `needs`, `during`, `with`, items and promotions across five regions; the fort's
arc will add many. What opens what is only seen by reading `content/tables/quests.tsv` row by row.

## Plan

* `tools/quest_graph.py`: reads `quests.tsv`, `npcs.tsv` and the item tables, prints a text tree by default, `--dot` for Graphviz.
  Each quest: id, giver and their map, goal, reward (experience, gold, item, `promote`).
* Edges: `needs`, `during`, `with`, and an item one quest rewards or `gives` that another's goal brings.
* It lists dead ends, as notes:
  * a quest item that no quest, map or shop gives, though a goal asks for it;
  * a rewarded quest item nothing uses (today the deed of Vilkakalnis);
  * a piece marked `later` (three of the four proofs);
  * a class row no quest promotes to.
* What the table reader already refuses (unknown ids, a circle of `needs`) is not checked again.
* Notes only, not in `make check`: an unfinished story has dead ends on purpose.
* Tests beside the tool on a small table with one of each. Docs: development.md, where-is-x.md, design.md (Quests) one line.

## Fixed when

It prints all shipped quests and lists the three open proofs and the deed.
