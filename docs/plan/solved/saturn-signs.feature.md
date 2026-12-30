# The link to Saturn opens: signs before the raid

Status: solved 2026-12-30 (play-tested by the user). Was: implemented 2026-12-30, waiting for the user's play-test. Was: draft 2026-12-26, size M, needs [fort-buildings](fort-buildings.feature.md) first.

## Idea

The user, 2026-12-26 (the grill on Vilkakalnis; the whole arc: [game-lore.md](../../game-lore.md#vilkakalnis)): the devil worshippers have gathered what they need, in stealth. Their link to Saturn opens about when the party finishes the basic fort; then they
grow bold. The signs (the agent's reading of the user's "b + c"): travellers missing and the first bands, then a black cube at the fort.

The link that opens here is a weak one, for communication and small supplies only; to bring anyone through it needs much more fuel (the user, 2026-12-29 and 2026-12-30).
The gate stands in the worshippers' base in the south-east (plan [saturn-gate](../saturn-gate.feature.draft.opus.md)); nothing of it is seen here.
The missing travellers are sacrifices, or dig in the mines (the user, 2026-12-29 and 2026-12-30: sacrifices strengthen the devils who are here and fuel the link that
brings the next advance party; [game-lore.md](../../game-lore.md#the-devil-worshippers)).

## Plan

* The basic fort done sets the turn: no message, no scene.
* **First sign**: people in the towns' taverns talk of travellers who never came; a burnt cart by a road; small bands of devil
  worshippers in the five regions, away from the first village.
* **Second sign**: a black cube on the party's own ground, found by the steward. The raid follows (plan [fort-raid](../fort-raid.feature.draft.opus.md)).
* The devil worshippers: a people, not monsters. A fighter, an archer and a priest with a spell, one skinned model with coats and gear; their looks our own
  ([game-lore.md](../../game-lore.md#the-devil-worshippers)). No devils yet: those are the late game's.
* Their symbols: the black cube, a dark crescent moon, the shape of Saturn ([game-lore.md](../../game-lore.md#the-devil-worshippers); the user, 2026-12-29), on their gear and
  beside the cube at the fort.
* **The missing have names** (the agent's): two or three in the taverns' talk, each from a town, the ones the party can meet again in plan
  [saturn-mine](../saturn-mine.feature.draft.opus.md). Most are from Belozersk (the user, 2026-12-30: its people go missing the most).
* **Singing at night, with no words** (the agent's): what people heard where somebody vanished. The worshippers copy their gods' hum, badly (plan
  [saturnians](../saturnians.feature.draft.opus.md)); the party understands it only when it hears a devil.
* About this time the duke leaves: plan [duke-leaves](../duke-leaves.feature.draft.opus.md).
* Their tongue: no talk, scrolls "in an unknown tongue".
* Tests: nothing of it before the turn; each sign after it. Docs: game-lore.md, design.md (Monsters).

## As built (2026-12-30; the agent's choices, open to change)

* **Story turns**, a new table `content/tables/turns.tsv`: `basic_fort` (the dwelling and the tavern with its cook) and `fort_cube` (and the guard's captain
  won, the mine's trade known). A turn reached counts as a quest done, for good: every `from`/`until`, `needs` and talk gate (`turn:ID`) names it as a quest.
  It is latched into the party's quests as the last of its quests is rewarded, by a play script's `quest` lines, and as a save loads (an older save past it):
  no new save tag. Plan duke-leaves and plan fort-raid can use the same turns. Docs: [design/quests.md](../../design/quests.md#story-turns).
* **The second sign's moment**: the fort's guard (the guardhouse's captain) and the mine's trade (`fort_mine_trade`), the raid's other conditions; the fourth
  building of plan fort-raid is the raid's own.
* **The first sign**: the taverns of the five towns and the fort's talk of it, a gated greeting and a topic each: the missing named (Zhiroslav and Gorislava
  of Belozersk, Jomantas of Kernavė, Ortlieb the wine carter), the singing with no words (Lyubava, Ringailė). Laumkiemis' only hears of it. The burnt
  cart (`cart_burnt`, salt in its bed) on Kernavė's east road; a band in each of the five regions (`saturn_band*` keys, `from basic_fort`; they come back
  after the two years' reset as other monsters do).
* **The devil worshippers**: a family of `outlaws.py` (`worshipper.glb`, three textures), the bandits' clips; the priest's spell plays the archer's clip.
  Level 9 to 11, never flee, mind 50 %, stronger at night; the priest's Dark moon (dark, 3d6+2). Their hum is their wake sound (`tools/audio/outlaws.py`):
  no shout, no words. Not built: the old gods' school's extra damage to them.
* **The cube**: `cube_stone` (mine.py) in the middle of the fort's yard, a cube the size of a head on a stone, the crescent and Saturn painted in blood red;
  the steward's greeting and topic.

## Play-test

* `bin/game --play tests/play/saturn-signs.txt`: Kernavė's east road, the basic fort done, a level 10 party. The burnt cart ahead; walk 150 m south into the
  forest for the band (two fighters, a priest). Do they read as people, foreign, of one faith? Is the priest's Dark moon fair at level 10?
* In Kernavė's inn, Aldona: her greeting and "The missing". In Belozersk, Lyubava; Ritterburg, Kunigunde; Medvėgalis, Ringailė; Laumkiemis, Rimgailė.
* `bin/game --play tests/play/saturn-signs.cube.txt`: the fort's yard, the cube on its stone ahead. Mantrimas in the dwelling: his greeting and "The cube
  in the yard". Are the painted signs visible enough?
