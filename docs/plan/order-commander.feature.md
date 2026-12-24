# Ritterburg's commander and people: Konrad von Wolfsee, a crusader; a monk

Status: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs [order-town](solved/order-town.feature.md) first.

## Idea

Split from [order-town](solved/order-town.feature.md) (2026-12-20): the commander who receives the duke's letter, and the town's
people.

## Plan

* The commander's hall in the castle (its door from plan order-castle), a building screen.
* People (`npcs.tsv`, talk files): the commander (komtur) **Konrad von Wolfsee** (the user, 2026-12-19; cold and
  polite; Germanic only: the party needs the tongue, plan languages), a crusader, not a monk (the user, 2026-12-22: "perhaps"):
  a knight of the Order, shown so in his portrait and talk (mail, a white surcoat with the Order's mark), a monk who speaks Latin and the Olden tongue,
  guards, townsfolk walkers (Germanic); the Baltic villagers outside the walls (Baltic). Receiving the letter: plan
  dukes-errand.
* Germanic faces and looks: plan [germanic-faces](solved/germanic-faces.feature.md) helps, not a must.

* The Order's people have ranks and names of their own (the user, 2026-12-22): the commander, a crusader, rules; the
  prior (plan [fort-church](fort-church.feature.draft.opus.md)) heads the monks; this plan's monk and the walkers of
  plan [monk-walker](solved/monk-walker.feature.md) are different people. Write it into game-lore.md.

* Its place: the convent house's door at 290 144.2 in `content/maps/regions/ritterburg/region.map` (no `door` line yet).

## Built

* The agent's choices: the hall's monk is Brother Ludger, the commander's scribe (Germanic, Olden tongue, Latin); five
  men-at-arms (Wigand and Gernot at the castle gate, Lothar in the yard, Ruprecht at the south gate, Berthold at the east
  gate), nine townsfolk, four Balts outside the walls; all their talk. Konrad's letter waits for plan dukes-errand; the
  master of arms beside him is plan promotion-quests'.
* New models: `order_guard_1`, `order_guard_2` (mail, a white surcoat, a kettle hat, a heater shield, a spear),
  `german_man_2`, `german_man_3`, `german_woman_2`, `german_woman_3`. A spearman's `size` in `npcs.tsv` is to his
  spear's tip, since a model is scaled by its largest side.

## Play-test

* `bin/game --play tests/play/order-commander.txt`: before the hall's door in the castle yard.
* `bin/game --play tests/play/order-commander.town.txt`: the square and its townsfolk; the Balts are out of the east gate.
* Ritterburg: the commander's hall; without Germanic Konrad is not understood; the monk talks in the Olden tongue.
