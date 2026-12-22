# World map beyond a single area

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-18, size L, needs nothing first.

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

* The picture: our own world by [game-lore.md](../../game-lore.md#the-world), in those parts: the sea and the Order's lands
  west and south-west, the Order again in the north, the free Baltic lands in the middle, Slavic lands east and
  south-east. Places: the regions that exist (Pagirys with Laumkiemis, Kernavė) and those the drafts name (Medvėgalis,
  Ritterburg, Belozersk). Border and vignettes from our Baltic signs and creatures.
* Made by a script (repeatable, a new place is a table row), the names drawn with a font that has the Lithuanian
  letters. Landscape, to fit the screen; readable at 1280 x 720. Media group: `docs/development.md` Media groups.

* **Vilkakalnis** is on it (the user, 2026-12-22), a whole fort with its village, drawn and named like any other place:
  the map was made before the fort was destroyed. Nothing on the map, in its docs row or in the play-test text hints at
  the ruin in the game. The party cannot travel there until it is granted (plan
  [travel-locks](../travel-locks.feature.draft.opus.md)).

The coordinator's choices; the user agreed to the first four (2026-12-22):

* Reached by a "World map" tile on the map screen (M); Escape or the tile goes back. No new key.
* It needs no cartography: with no map reader in the party, M opens the world map instead of refusing.
* The same picture from the start: no explored state, no party mark, nothing saved.
* The devil worshippers' land is only hinted at the south-east edge, without a name: the party reaches it late.
* Vilkakalnis lies east of Pagirys (not yet confirmed by the user): that edge is free, and the raiders come from the
  south and the east.

Not used: the first try at plan [cartography](cartography.feature.md) (visited regions placed by their edges).

* Unit tests: M with and without a map reader, tile and Escape. Shots at 1280 x 720 and 1920 x 1080.
* Docs: design.md (the world map), glossary, where-is-x, ui.md.

## Choices at the implementation

* The user's rule that a screen never covers the party bar holds: the picture (2:1) fills the height above it, one tile
  right of it ("Back" to the area's map, "Close" without a map reader). M closes from either page.
* The world has no name yet: the title reads "A Map of the Baltic Lands". The sea and the rivers bear none.
* The Order's lands are named twice (west and south-west, north); Pagirys as a region, Laumkiemis as its village;
  Kernavė, Medvėgalis, Ritterburg and Belozersk by their town. Roads as the drafts' ways, dotted.
* The south-east edge: dunes and bare trees under a dark haze (game-lore.md, The south-east land), no name.
* Vignettes: a ship under a sun sail, the crowned žaltys of the sea, an aurochs, an elk. The border: a woven sash.
* The refusal "No one can read a map" is gone: M always opens something.

## Play-test

* `bin/game --play tests/play/world-map.txt`: M, then "World map": the whole world as a drawn map, names readable;
  clicks on it do nothing; Escape goes back.
* `bin/game --play tests/play/world-map.unread.txt`: a party without cartography: M opens the world map directly,
  Escape closes it.
