# The steward, the folded tent and the first camp

Status: draft 2026-12-26, size M, needs [vilkakalnis-region](vilkakalnis-region.feature.draft.opus.md) first.

## Idea

The user, 2026-12-26 (the grill on Vilkakalnis; the whole arc: [game-lore.md](../game-lore.md#vilkakalnis)): with the deed the duke gives the party a steward, who comes along as a follower, and a folded tent. Once the place is cleared the tent is put up, and
the steward gives the next quests from it: hire guards, hire engineers.

## Plan

* The steward: a new person (Daugirdas stays the duke's own). `follow ID` and `stays ID X Z` ([design.md](../design.md#hired-help), Quest followers) are
  built and unused: this is their first use. He takes no share and no hireling's slot.
* `folded_tent`: a quest item, given with the deed. Used on the tent's plot once the **village** is cleared (the agent's reading of "once cleaned"), no days: the
  steward stays there. Rest at the tent without a look for enemies.
* An old save whose errand is done already: the duke gives steward and tent at the next talk.
* His quests: clear the fort; hire the engineers (Kernavė, gold alone; the fort cleared first); hire guards; then the dwelling and the
  tavern (plan [fort-buildings](fort-buildings.feature.draft.opus.md)).
* The deed's talk with the duke says so; the texts of `vytenis.txt` are changed with it.
* Tests: follow, stay, the old save, no tent before the village is clear. Docs: design.md (Quests, Hired help), game-lore.md.

## Play-test

* The duke's hall with the three answers: deed, tent, steward. Then a second script at the cleared village: put the tent up, take his quests.
