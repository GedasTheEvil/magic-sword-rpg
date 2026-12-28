# A region's monsters come back every two years

Status: solved 2026-12-28 (play-tested by the user). Was: implemented 2026-12-28, waiting for the user's play-test. Was: draft 2026-12-28, size S, needs nothing first.

## Idea

The user, 2026-12-28: a map's monsters reset every 2 years, counted from the first visit to the map. No reset for dungeons.

Today a kill stays for the game (`MapState::kills`); design.md left "regions refill with time" open.

## Rule (what is not above: the agent's, open to change)

* **When**: 2 years are 730 days on the clock. The periods run from the day of the first visit: day F, F + 730, F + 1460. Entering a region in a
  later period than the last visit's brings its monsters back, once, however many periods went by.
* **Never under the party's eyes**: standing in the region when the period ends changes nothing; the next arrival does.
* **What comes back**: every monster and animal of the region's `monster` lines, at its place and at full health. Old corpses go, with what was still on
  them. Drains on monsters end.
* **Plants** come back too, just like wildlife (the user, 2026-12-28): every `forage` spot of the region picked before can be picked again.
* **Lucky horseshoes** come back with the reset (the user, 2026-12-28); plan [map-items](../map-items.feature.draft.opus.md) builds that part.
* **What stays** (the user, 2026-12-28: only villagers, guards and chests do not come back): chests; the villagers and the guards among them (the dead ones and
  whether they were provoked). The agent's reading: lying quest items (`item` lines: the broken bell, the foreign buckle), doors, traps, the explored map and
  buildings are no part of a refill and stay as well.
* **Story monsters stay dead** (the user, 2026-12-28: yes, Vilkakalnis is a special map): a `monster` line may end in `once`. Marked: the nykštukai and vermin of Vilkakalnis (`village_*`, `fort_*`, `mine_*`), or a fort
  the party has rebuilt would be overrun, and the old bear of Belozersk.
* **Quests**: a kill goal once met stays met (`src/rules/quests.h`). One not met yet starts over with the monsters.
* **Dungeons** (every indoor map): never.
* No message; the party finds out.

## Plan

* `MapState` gets two days: the first visit and the last arrival. Both set on arriving; saved under a new tag.
* **Old saves** have neither: a region's first visit is then the first arrival after the load, so nothing comes back at once.
* A pure rule in `src/world/map_state.*`, `resetDue(first, last, today)`, and one that drops from `kills` and `wasting` the keys of the region's `monster`
  lines without `once`, and from `picked` the keys of its `forage` spots, not those of its `item` lines (`lyingSpots`). Villagers' kills have a key prefix of their own (`FightState::VILLAGER_KEY`): kept. Called on entering a region, before `FightState` reads the state;
  not on a load, which is no arrival.
* `once` read in `src/world/map_lines.*`; on an indoor map it is an error (it says nothing there).
* Plan [monthly-bounties](../monthly-bounties.feature.draft.opus.md): its monster is on no `monster` line, so the reset leaves it alone. Plan
  [fort-steward](fort-steward.feature.md) counts the kills of Vilkakalnis by key: `once` keeps them.
* **Tests** (unit): day 729 and 730 after the first visit; two periods missed, one reset; a visit in between does not move the periods; an indoor map; `once`;
  plants back, a lying quest item not; villagers, guards and chests kept; a met goal; a load on the day; an old save.
* Docs: design.md (Death: "stay dead for the game"; Maps: `once`; Time), glossary.md, where-is-x.md.

## Play-test

* `tests/play/region-monster-reset.txt`: under a linden north of Laumkiemis on the last day of Pagirys' two years. Pick the blossoms (Space), kill
  the animals round you (K, a few times); walk north over the edge to Kernavė and back: they are there again, the corpses gone, the linden blooms.
* `tests/play/region-monster-reset.cave.txt`: the bat cave on the same day. Empty it (K), go out, north over the edge to Kernavė, back into the cave:
  still empty.

## Built

* The rule: `arrive`, `resetDue`, `resetRegion` (`src/world/map_state.*`), called by `Exploration::takeTrip` and for a new game's start; the days
  are saved as `visits`. An indoor map keeps its days too, but is never reset.
* `once` is the last word of a region's `monster` line (after `id KEY`, before a `from` or `until QUEST`).
* The scenario command `visited MAP [DAYS]`: first visited that many days ago.
