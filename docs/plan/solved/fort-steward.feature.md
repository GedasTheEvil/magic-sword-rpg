# The steward, the folded tent and the first camp

Status: solved 2026-12-28 (play-tested by the user). Was: implemented 2026-12-28, waiting for the user's play-test. Was: draft 2026-12-26, size M, needs [vilkakalnis-region](vilkakalnis-region.feature.md) first.

## Idea

The user, 2026-12-26 (the grill on Vilkakalnis; the whole arc: [game-lore.md](../../game-lore.md#vilkakalnis)): with the deed the duke gives the party a
steward, a hireling. **The tent is the steward's first quest**: without one they refuse to go to the fort. "I need one to sleep. I'm not a wildling."
Once it stands, the steward gives the next quests from it: hire guards, hire engineers.

The user, 2026-12-28, the order on the map (it replaces the tent on the village green, after the village):

1. The tent goes on the top of the fort, where the castle will stand once it is all complete.
2. Once the party is on the map, the steward gives the first quest there: clear a safe way for the tent.
3. The tent is put up. Then the second quest: remove all the nykštukai from the village area.

## Plan

* The steward: a new person (Daugirdas stays the duke's own), a townsman of Kernavė used to a roof and a bed: dry, proud, good at the work. Waits in the duke's hall. `follow ID` and `stays ID X Z` ([design.md](../../design.md#hired-help), Quest followers) are
  built and unused: this is their first use. He takes no share and no hireling's slot.
* **Quest one, "A roof for the steward"** (the title and the shop are the agent's): `bring folded_tent 1`, offered once the errand is done, with the line above. The tent is
  sold in Kernavė by the trader Saulius, about 200 gold, some every week, so it never runs out. With it in the party's packs the steward joins (`follow`); the party keeps it.
* **The road is forbidden without the steward and without the tent** (the user, 2026-12-26). The edge from Pagirys `needs` quest one (Locked ways, [design.md](../../design.md#maps)): until it is done
  there is no prompt and no name on the map. After it, until the tent stands, the steward must follow and the tent be in the packs, else the steward's line says
  what is missing. The tent cannot be sold or thrown away. Once it stands the road is open for good.
* `folded_tent`: an item of its own picture, several cells large. Used on the hilltop, on the plot `dwelling` (356 163), once the first quest on the map is done, no days: the
  steward stays there. Rest at the tent without a look for enemies. The plot stays free for the dwelling.
* An old save whose errand is done already: the steward stands in the hall and asks for the tent.
* **Both quests of the clearing are this plan's** (plan vilkakalnis-region built the map without a steward), each with its experience, gold and line in the log:
  * "The way up" (the title is the agent's), given by the steward on arrival: every enemy keyed `fort_*` dead, from the ramp's sentries to the headman (`fort_headman`) in the
    old hall 30 m from the tent (the agent's reading of "a safe way").
  * "The village", given once the tent stands: every **nykštukas** keyed `village_*` dead (three today: `village_road`, `village_ramp`). The rats and bats do not count.
  * The same kinds live in both and by the mine (`mine_*`), so a goal by monster id cannot tell them apart: count the keys of the map. A party that cleared
    a place before it was asked is paid at once.
* What the map has ready: the plot `dwelling` on the hilltop, level and kept clear. The old place on the green (226 308; a comment in `region.map`, a line in design.md) is given up: drop both; the edge of Pagirys
  `needs dukes_errand`, to be changed here to quest one; the talk topics `old_road` (Rimvydas) and `vilkakalnis` (Butrimas); the clues `foreign_buckle`, `foreign_scroll`.
* His other quests, after these two: hire the engineers (Kernavė, gold alone); hire guards; then the dwelling, which takes the tent's
  place, and the tavern (plan [fort-buildings](../fort-buildings.feature.draft.opus.md)).
* The deed's talk with the duke says so; the texts of `vytenis.txt` are changed with it.
* A rest in Vilkakalnis eats 2 food until the place is cleared, then 1 (the user, 2026-12-28; plan [food-as-days](../food-as-days.feature.md)): once that plan is
  built, give the map's `hostile` line `until` the quest "The village", the last of the two (that plan is built now).
* Tests: no road without the steward, none without the tent, open once it stands; follow, stay, the old save; no tent before the way is clear; the village's quest not offered before the tent
  stands, done with the rats and bats alive, paid at once when the nykštukai died before. Docs: design.md (Quests, Hired help), game-lore.md ("The order of things": the fort's way, the tent, then the village).

## Built (2026-12-28, the agent's choices)

* The steward is Mantrimas (`mantrimas`), in the duke's hall from the errand on; his quest comes with the errand done. Portrait and walker of his own.
* Quest one's goal is `show folded_tent 1`, not `bring`: nothing is taken, the party carries the tent. He follows by the quest's `joins mantrimas`
  and stays by the tent's quest, so no talk line `follow` or `stays` is used.
* Putting the tent up is a quest of its own between the two clearings, "The tent" (`raise folded_tent vilkakalnis dwelling`, 500 experience): its
  line in the log says what to do, and its end is what opens the road, the camp and the village's quest. No new save data.
* The clearings: `clear MAP KEY* [MONSTER...]`. A follower speaks up by himself on arrival and when the goal is met; a click on his portrait in the bar talks to him too.
* The edge: `needs steward_roof with mantrimas carrying folded_tent until fort_tent`. The plot: `camp steward_tent screen steward_tent from fort_tent` (the guards' tent model).
* Saulius hides the tent while the party has one and once it stands; two a week.
* The tent is put up by the old fire pit before the old foundations (the user, 2026-12-28; the status bar: "Old fire pit: Space to build the tent"), not from
  the packs. Then he is inside it (`moves` in npcs.tsv), behind the tent's door, never a walker: he is a person the game needs. A save that has him
  outside puts him in.
* `Talker::map` was a view of a dead string (plan hirelings; nothing had used it): now a string.

## Play-test

* `fort-steward`: give Vytenis the three answers: the deed, and the steward Mantrimas, who will not go without a tent. Buy one at Saulius' in the market
  house, come back: he comes along, his portrait in the bar left of the party's; click it to talk to him.
* `fort-steward.fort`: at the fort's gate with the steward and the tent, the way half clear. Kill the rest, up to the headman in the old hall: he pays
  and asks for the tent. Put it up by the old fire pit (Space), look at it, sleep by it (R), go in to him and take the village's quest.

## Play-test feedback

### Round 1 (2026-12-28)

- [x] The steward was not shown as a hireling: he is a quest hireling and belongs in the hireling list
- [x] He is a mandatory person of the game, so he cannot be a walker: he must be in the tent
- [x] The tent is built near an old fire pit; the status bar there says to build the tent
