# The steward, the folded tent and the first camp

Status: draft 2026-12-26, size M, needs [vilkakalnis-region](solved/vilkakalnis-region.feature.md) first.

## Idea

The user, 2026-12-26 (the grill on Vilkakalnis; the whole arc: [game-lore.md](../game-lore.md#vilkakalnis)): with the deed the duke gives the party a
steward, a hireling. **The tent is the steward's first quest**: without one they refuse to go to the fort. "I need one to sleep. I'm not a wildling."
Once the place is cleared the tent is put up, and the steward gives the next quests from it: hire guards, hire engineers.

## Plan

* The steward: a new person (Daugirdas stays the duke's own), a townsman of Kernavė used to a roof and a bed: dry, proud, good at the work. Waits in the duke's hall. `follow ID` and `stays ID X Z` ([design.md](../design.md#hired-help), Quest followers) are
  built and unused: this is their first use. He takes no share and no hireling's slot.
* **Quest one, "A roof for the steward"** (the title and the shop are the agent's): `bring folded_tent 1`, offered once the errand is done, with the line above. The tent is
  sold in Kernavė by the trader Saulius, about 200 gold, some every week, so it never runs out. With it in the party's packs the steward joins (`follow`); the party keeps it.
* **The road is forbidden without the steward and without the tent** (the user, 2026-12-26). The edge from Pagirys `needs` quest one (Locked ways, [design.md](../design.md#maps)): until it is done
  there is no prompt and no name on the map. After it, until the tent stands, the steward must follow and the tent be in the packs, else the steward's line says
  what is missing. The tent cannot be sold or thrown away. Once it stands the road is open for good.
* `folded_tent`: an item of its own picture, several cells large. Used on the tent's plot once the **village** is cleared (the agent's reading of "once cleaned"), no days: the
  steward stays there. Rest at the tent without a look for enemies.
* An old save whose errand is done already: the steward stands in the hall and asks for the tent.
* **Both quests of the clearing are this plan's** (plan vilkakalnis-region built the map without a steward): "The village" (every
  enemy keyed `village_*` dead) and "The fort" (every `fort_*`, the headman `fort_headman` among them), each with its experience, gold and line in the log. The same kinds live in both
  and by the mine (`mine_*`), so a goal by monster id cannot tell them apart: count the keys of the map. A party that cleared them before asking is paid at once.
* What the map has ready: the tent's place 226 308, front south, level and kept clear (a comment in `region.map`; no plot line yet); the edge of Pagirys
  `needs dukes_errand`, to be changed here to quest one; the talk topics `old_road` (Rimvydas) and `vilkakalnis` (Butrimas); the clues `foreign_buckle`, `foreign_scroll`.
* His other quests, after the fort: hire the engineers (Kernavė, gold alone; the fort cleared first); hire guards; then the dwelling and the
  tavern (plan [fort-buildings](fort-buildings.feature.draft.opus.md)).
* The deed's talk with the duke says so; the texts of `vytenis.txt` are changed with it.
* A rest in Vilkakalnis eats 2 food until the place is cleared, then 1 (the user, 2026-12-28; plan [food-as-days](food-as-days.feature.draft.sonet.md)): once that plan is
  built, give the map's `hostile` line `until` the quest "The fort".
* Tests: no road without the steward, none without the tent, open once it stands; follow, stay, the old save, no tent before the village is clear. Docs: design.md (Quests, Hired help), game-lore.md.

## Play-test

* The duke's hall with the three answers: the deed and the steward, who will not go without a tent. Buy one at Saulius', come back: the steward joins. Then a second script at the cleared village: put the tent up, take his quests.
