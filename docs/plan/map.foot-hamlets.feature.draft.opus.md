# Small maps off the coach roads: a hamlet, a farm, a wood, reached only on foot

Status: draft 2027-01-02, size L, needs nothing first. Open questions at the end (none blocks it).

## Idea

The user, 2027-01-02: additional small maps with villages or farms that have no coach service at all, reached only on foot, by going where some of the regions lead to nowhere now.
Nothing big: a few houses, a farm, a small forest, perhaps some dungeon entrances; each smaller than Laumkiemis.
The user, the same day: likes the outline below. Added: an apple orchard whose apples the party can pick, and a side quest: bring the farmer 10 apples (items) for some experience, a few coins
and food (the party's store, the HUD's number). And a hungry knight: give him all your food (the HUD's), for experience and a random item, either a sword or a shield.

## Where (checked 2027-01-02)

| Edge without a neighbour | Now | Use |
|---|---|---|
| Pagirys west | a painted road to the edge at z 295 ("leads to a later region") | **map 1** |
| Medvėgalis west | a painted road to the edge at z 305 ("for a later region") | **map 2** |
| Belozersk north, south; Ritterburg north, west, east; Pagirys south; Medvėgalis north, south | no road | later maps, if the user wants more: each needs a road painted to the edge |
| Belozersk east | no road | keep free: the way of plan [south-east-land](map.south-east-land.feature.draft.opus.md) |
| Vilkakalnis north, east, south | no road | keep shut: the party's land, plan [fort-raid](events.fort-raid.feature.draft.opus.md) |

## Plan (the agent's, open to change)

Each map is a stage of its own: built, checked and committed before the next.

* **Both maps**: 160 x 160 cells (320 m; the towns' regions have 256). 3 to 5 houses, of which 2 or 3 have a door and somebody inside; 3 to 5 walkers; one farmstead with a field, a barn and
  animals; a wood of about a quarter of the map. Laumkiemis, to stay below: 14 building doors, 15 walkers.
* **No services but bread**: no stable, tavern, smith, guild, temple or teacher. One farmer sells food: the way there eats 5 and so does the way back, and a party without food arrives weak.
* **Map 1, west of Pagirys**: `uzgiris`, hamlet Drevinė, free Balts, `faction baltic`. Beekeepers in an old wood: log hives on the trunks, a farm in a clearing with
  the apple orchard ([below](#the-orchard-and-its-quest)). Wolves in the wood, for a
  party of level 3 to 6.
* **Map 2, west of Medvėgalis**: `pamarys`, hamlet Tinklai, a few fishers' houses by the water, nets and log boats, one farm behind the dunes, a pine wood. Conquered Balts who speak
  Baltic (the Order holds the west by the sea, [game-lore.md](../game-lore.md#the-world)), nobody of the Order in sight. Level 8 to 11. The sea is a wide lake to the map's west edge.
* **The way**: `edge west ... 5` and its `edge east` back, 5 days on foot, the least between any two places ([travel.md](../design/travel.md#walking-and-the-coach)). Open from the first day.
  No `coach` in buildings.tsv; Way Home does not offer them (it lists coach stops only). `wake pagirys`.
* **Dungeon entrances**: one place a map (map 1 a rock in the wood, map 2 a bank by the water), level ground before it, and a shut plank door without a `door` line, as Vilkakalnis'
  mine had before its plan. The dungeons are plans of their own.
* **A reason to walk there**: an unlocked chest or a lying item off the path, forage, and one or two topics a person; on map 1 the orchard's quest, on map 2 the hungry knight's. Plan
  [promotion-ziniuonis](quests.promotion-ziniuonis.feature.draft.opus.md) needs three old people in three villages: a hamlet can be one of them.

## The orchard and its quest

* **The orchard**: 12 apple trees in rows behind a rail fence with a way in, each a `fruit_tree tree_apple apple ... id orchard_N` line (plan
  [map-items](solved/items.map-items.feature.md), no new code). Its rule holds: 15 August to 30 November, an apple a day off each tree, six a year. So 12 trees give the 10 in one day, with two to
  spare, and up to 72 a year: 72 days of food, for a party that walks 5 days each way.
* **The quest** `orchard_apples` (quests.tsv, giver the farmer, who also sells the bread): `bring apple 10`. His back is bad and the apples rot on the branches. Apples from any tree count, they
  are all one item.
* **The reward**: 300 experience each, 40 gold, 10 food. An eaten apple is 1 food, so less than 10 food would make the party lose by helping. `baltic:+1`, not the usual +3 (the user: not an important quest).
* **Out of season**: he offers it all year, and his offer and his waiting text say when the apples are ripe (from the middle of August to the end of November), or a party in spring looks for
  apples on bare trees.
* **Code**: quests pay gold, experience and an item, no food. A new column `food` in quests.tsv (days into the party's store, no upper limit, as an eaten apple), named in the reward's text
  beside the gold. Nothing new to save.

## The hungry knight

* **Who**: on map 2, by the road between the edge and the hamlet, a knight errant, not of the Order, his horse sold. The conquered Balts of Tinklai sell a knight no bread, and he is too proud
  to beg twice. A standing walker; speaks Germanic and the Olden tongue.
* **The quest** `hungry_knight`, the user's: the party gives **all** its food, the store goes to 0. The offer says "all of it" plainly, the tile names the number ("Give all your food: 12 days").
  At least 5 days of it, or he waits ("You have less than I do."): else a party with 1 left pays nothing. Apples and fish in the packs are items and stay.
* **What it costs**: no food for a rest or the way back until the party has bought bread in the hamlet, so he stands before it and the farmer there has always some.
* **The reward**: 1000 experience each, and by even chance a sword or a shield, rolled as it is handed over: treasure level 3, always enchanted. `germanic:+1`. No gold.
* **Only one shield can be found now** (`round_shield`, 40 gold; `leitis_shield` never), so until plan [shield-types](items.shield-types.feature.draft.opus.md) every shield is a round one
  and only its enchantment differs. Not blocked by it: the roll reads the tables, new shields join by themselves.
* **Code**: a goal `food MIN` in quests.tsv (met with MIN days in the store, takes all); the `item` cell takes `random SKILL|SKILL LEVEL` (`random sword|shield 3`): one of the skills first, then
  an item of it at that level or the nearest lower one that has any, through `loot.*`, with an enchantment for sure. Never a row with treasure 0. No room in any pack: as every item reward.

## Code: arrival in a smaller region

`Trip::along` is metres along the edge (`src/world/links.cpp`, the edge trip and `arrivalIn`), and all shipped regions are 512 m. In a smaller one a party from the far half of a 512 m edge is
clamped into the corner, and the way back from a 320 m map never reaches the last 190 m. Carry it as a share of the edge's length, scaled by the new region's; between equal regions nothing
changes. The checker's arrival samples (`src/world/map_check.cpp`) use the same rule. With it the roads meet: z 295 of 512 is z 184 of 320, z 305 is z 191.

## Steps

1. The arrival rule, with unit tests: equal sizes, large to small and back.
2. The quests' `food` column, the `food` goal and the random item, with unit tests: food paid once, past a tavern's fill too, an empty column pays none; the goal refused below its least, the
   store at 0 after it; over many rolls only swords and shields, both, all enchanted, none that is never found.
3. Map 1: `region_gen.py uzgiris --size 160` once, then `terrain.py`; the wood by `decor.py scatter`, the farm by `place`; the orchard and its quest; people (npcs.tsv, talk, portraits from those there are).
4. Map 2 the same way, with the knight.
5. `bin/mapcheck` clean on both and on the two neighbours. Docs: design/places.md, design/travel.md (places with no coach), design/quests.md (both quests, food as a reward and as a goal), glossary.md, where-is-x.md.

No new model is planned but the log hive.

## Open questions

* Two maps, or more? The agent's pick: these two first, then a Slavic farm (Belozersk north or south) and a Germanic one (Ritterburg).
* The names: Užgiris, Drevinė, Pamarys, Tinklai are placeholders.
* The world map is a fixed picture that names every region: add them, or leave them off as places one finds? The agent's pick: off.
* Which dungeons come behind the shut doors?

## Play-test

* `tests/play/foot-hamlets.txt`, at Pagirys' west road: walk off the edge, 5 days. Do you arrive on the road? Does the hamlet feel smaller than Laumkiemis, and worth the walk?
* `tests/play/foot-hamlets.pamarys.txt`, the same from Medvėgalis' west road.
* `tests/play/foot-hamlets.orchard.txt`, in September at the orchard: take the quest, pick 10 apples, bring them. Does the HUD's food go up by 10?
* `tests/play/foot-hamlets.knight.txt`, before the knight with 12 food: give it. The HUD says 0; a sword or a shield in the pack. Is it worth the food?
* In both: buy bread, find the shut door, walk back.
