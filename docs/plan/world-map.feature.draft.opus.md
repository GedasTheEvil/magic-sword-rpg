# World map beyond a single area

Status: draft 2026-12-18, size L, needs nothing first.

## Idea

From the user (2026-12-18, at plans cartography and map-screen): the map screen shows only the explored region; the
world map is left out for now. It comes in a later stage and will be different: not limited to a single area.

The user, 2026-12-22: the world map is **not interactive**. It shows the regions in high abstraction, as the paper map
that came in MM7's box (never in that game). Reference, for the manner only (never its names, lands, art or text):
`docs/plan/references/mm7-map-picture.jpeg`.

## Plan

Decided by the user: a fixed picture of the whole world; no clicks on it, no travel, no zoom, no scrolling.

What the reference shows: land with an inked coast and shaded sea; small drawn hills, woods and rivers; a small building
picture per notable place with its name; region names larger; a few vignettes (ships, creatures) in the empty parts; a
compass rose; an ornamental border; a title cartouche.

* The picture: our own world by [game-lore.md](../game-lore.md#the-world), in those parts: the sea and the Order's lands
  west and south-west, the Order again in the north, the free Baltic lands in the middle, Slavic lands east and
  south-east. Places: the regions that exist (Pagirys with Laumkiemis, Kernavė) and those the drafts name (Medvėgalis,
  Ritterburg, Belozersk). Border and vignettes from our Baltic signs and creatures.
* Made by a script (repeatable, a new place is a table row), the names drawn with a font that has the Lithuanian
  letters. Landscape, to fit the screen; readable at 1280 x 720. Media group: `docs/development.md` Media groups.

* **Vilkakalnis** is on it (the user, 2026-12-22), a whole fort with its village, drawn and named like any other place:
  the map was made before the fort was destroyed. Nothing on the map, in its docs row or in the play-test text hints at
  the ruin in the game. The party cannot travel there until it is granted (plan
  [travel-locks](travel-locks.feature.draft.opus.md)).

The coordinator's choices; the user agreed to the first four (2026-12-22):

* Reached by a "World map" tile on the map screen (M); Escape or the tile goes back. No new key.
* It needs no cartography: with no map reader in the party, M opens the world map instead of refusing.
* The same picture from the start: no explored state, no party mark, nothing saved.
* The devil worshippers' land is only hinted at the south-east edge, without a name: the party reaches it late.
* Vilkakalnis lies east of Pagirys (not yet confirmed by the user): that edge is free, and the raiders come from the
  south and the east.

Not used: the first try at plan [cartography](solved/cartography.feature.md) (visited regions placed by their edges).

* Unit tests: M with and without a map reader, tile and Escape. Shots at 1280 x 720 and 1920 x 1080.
* Docs: design.md (the world map), glossary, where-is-x, ui.md.

## Play-test

* `bin/game --play tests/play/world-map.txt`: M, then "World map": the whole world as a drawn map, names readable;
  clicks on it do nothing; Escape goes back.
* A party without cartography: M opens the world map directly.
