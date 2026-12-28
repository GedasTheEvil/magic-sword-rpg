# A chest opens to its inside: the party picks what to take

Status: solved 2026-12-28 (play-tested by the user). Was: implemented 2026-12-28, waiting for the user's play-test. Was: draft 2026-12-28, size M, needs nothing first.

## Idea

The user, 2026-12-28, after the play-test of the bandit camp: a chest should open to something like the inventory, as in Might and Magic 6
to 8. In place of the granite setts and a character's things one sees the inside of the chest, wood, with the items in it, and chooses what to
take and what to leave. The gold is an item too: click it and it is taken, or drag it to the party, whichever is easier to build.
Today (plan [dungeon-chests](dungeon-chests.feature.md)) everything goes into the packs at once and a message says what.

## Rule (the agent's proposal; the user agreed, 2026-12-28)

* **Opening** is as now: use key or click, 2 m, in sight, the key, the trap first, an invisible party is seen. Then the chest's screen in place of
  the message. The world stands still while it is open. An emptied chest gives the message "The chest is empty", no screen.
* **The screen**: over the whole view as the character's screen, the party's bar stays: the chest's inside with a grid of 14 x 9 cells, a character's
  size, so that everything in a chest fits. An Exit button; Esc closes it. Right-click on an item: its info box, as in the inventory.
* **Taking, both ways**:
  * a click on an item: into the selected member's pack, first free cell, else the next one's with room, as now; the message line says who took it;
  * dragged onto a portrait: into that member's pack; dragged within the chest: moved there. No room: it stays, the message line says so.
  * The keys and clicks that select a member work while it is open.
* **Gold** is a heap of coins in the grid, its amount in the info box and on it. A click, or a drop on any portrait, puts all of it into the purse; the
  hired help takes its share then, not at the opening.
* **Space takes everything** that finds room (the old way in one key), and closes the screen when nothing is left.
* **What is left stays**, gold too, and can be fetched later. Nothing can be put into a chest: they are for finds. The storage chest at home (plan
  [fort-buildings](../fort-buildings.feature.draft.opus.md)) is to use this same screen, with putting in allowed: keep that a switch, do not build it here.
* Corpses stay as they are: gold and one item at once.

## Plan

* `src/rules/chests.*`: `ChestState::open` splits in two: opening (key, the roll, as now once) and taking (one item, the gold, all). The gold rolled is kept
  as what is left in the chest until taken. An item's cell: placed in turn at the first free one when the screen opens, not saved.
  Something that does not fit the grid waits and shows once there is room; no shipped chest should come to that (a test).
* **Save**: the items left are saved already (`chest-item`); the gold gets a new tag, missing in an old save: none left, for there it was taken at the opening.
* **Screen**: a view of its own beside `src/game/character_view.*`, sharing its grid, pointer item and info box rather than copying them (the grid
  picture as a parameter). The layout and what a click does are pure rules (`src/rules/`), with tests.
* **Pictures**: a wooden inside (boards, iron bands, the lid open behind) in `media/textures/ui/<skin>/` by `tools/textures/ui.py`, for each skin; the gold heap in
  the inventory pictures, two or three sizes by the amount. The items must stand out on the wood: check the darkest ones.
* **Scenarios**: a command to take from the open chest (`take ITEM|gold|all`), fields for what is in it. Many scenarios open chests, solved ones too, and expect
  everything in the packs at once: Space after the opening keeps them short. Find them all; the release run plays them.
* The quest items in chests (`holds`) are taken as the others. One left behind is still there later.
* **Tests** (unit): the roll once, whatever is taken; one item, the gold with and without hired help, all; the pack full; the next member with room; left things after
  leaving the map, after save and load; an old save; each shipped chest's fullest roll fits the grid.
* Docs: design/maps.md (Chests: "no new screen" goes), design/screens.md, ui.md, testing.md, glossary, where-is-x.md.

## Play-test

`bin/game --play tests/play/chest-screen.txt`: in the bandit camp's emptied cave before the leader's chest, the first one's pack nearly full, a hired
helper along.

* Space disarms the needle, Space again opens: the wooden inside, coins with their amount, the brooch. Click the coins (the helper's share is told),
  drag the brooch onto a portrait, right-click a thing, leave the rest, Exit.
* A click on the gloves: the first one has no room, the next one takes them.
* Open it again: only what was left is there. Space takes it all and the screen closes.
* Does it look like the inside of a chest, and are all items easy to see on the wood?
