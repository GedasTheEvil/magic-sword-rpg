# The pirtis: the Baltic bathhouse in Kernavė and Medvėgalis

Status: solved 2026-12-24. Was: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-22, size M, needs nothing first.

## Idea

The user, 2026-12-22: the Baltic towns get their own bathhouse, the pirtis (Lithuanian; Latvian: pirts), beside
the Slavic banya (plan [banya](../banya.feature.md)): one in Kernavė and one in Medvėgalis, the Baltic town the drafts build on
(the user named "Kernavė and the one in drafts"; Medvėgalis is the agent's reading, its map exists since plan
[pagan-town](pagan-town.feature.md)). The service is the banya's idea (the user, 2026-12-19): rest and healing for gold, our own service. This
plan comes first and builds the rules for both.

## Look (the references)

The user's pictures: `docs/plan/references/pirtis/` (not in git, only in the main folder: the look is written out here).

* Outside (`Senovine-dumine-ir-kubilas-pirtis.jpg`): a low, long hut of dark, weathered round logs, notched and crossing
  at the corners; one very small, low, wide window; a plain plank door at one end under the deep eave; a gable roof. A
  smoke bath (dūminė): no chimney, the smoke seeps out under the eaves and through the roof. A heap of round field
  stones along the wall, a stack of split firewood by the door. The photo's corrugated roof is modern: thatch or shingle.
* Detail (`pirtis-kaime.jpg`): a carved window frame with a small gable, cut-out board and rope-like edges; a linen
  towel over a pole on the wall; nettles and white umbels at its foot.
* Vantos (`vantos.jpeg`, `vantos2.jpeg`): the bath whisks, bundles of dried birch and oak leaves with bound twig
  handles, and bunches of herbs, flax and oats, hung upside down in a row from a pole along the log wall, under the eave.
  They are what tells a pirtis from any other hut: make them easy to see.
* Inside (`pirtis-inside.webp`), for the screen's text: slatted benches strewn with fern and leaves, a stove heaped with
  hot stones, a cauldron, whisks and herbs thick on the wall, a wooden tub with two handles, pointed felt or linen caps,
  candle light.

## Plan

* The model (Blender 5, `tools/blender/models/village.py`): the hut above; the vantos on their pole, the stones and the
  firewood as parts of it or as decor. Smoke at the eaves if an existing effect does it cheaply.
* Two places, one model: Kernavė's Baltic district and Medvėgalis, each at the edge, near water if there is any, apart
  from the houses (fire). Each has a `door` to a building screen of its own (its own text, `buildings.tsv`).
* The service, a tile as the church's (plan [church-temple](church-temple.feature.md)): a steam bath for a price in `buildings.tsv`. The
  party rests (time passes as a short rest) and gets its health back; of the conditions only weakness (the agent's
  choice: less than the herb woman's cure, far less than a church's heal). No help for the dead or the stoned.
* The rules take any building with the price, so that the banya adds only its data, model and keeper.
* A keeper in each, the pirtininkas (the bath master; one a man, one a woman), Medvėgalis' speaks only Baltic, the steam
  bath needs no shared tongue (as the church's heal): `npcs.tsv`, portrait, a talk file each with a few topics (the
  vantos, the steam, the spirits of the bath).
* Unit tests: the service (gold, time, health, weakness, too little gold). design.md: the service, both bathhouses.
  Glossary: pirtis, vanta, banya.

## Built

* The model `pirtis` (`village.py`, `build_pirtis`): a steam room of dark smoked logs, a front room of upright boards with
  the low plank door, one thatch, no chimney; the low window with its carved frame and gable, the stones, the firewood, a
  towel, a tub. The vantos (birch, oak; twig handles up, two bands) with flax and oats on a pole under the front eave and on
  the left gable.
* Smoke along the ridge: decor.tsv's `fire` has a new kind `smoke`, no flame and no light, dim at night.
* Two places: Kernavė's on the river's bank by the north road (north of the Baltic district, a pier beside it), Medvėgalis'
  by the bog track west of the village.
* The steam bath (`rules/bathhouse.h`, `buildings.tsv` `steam`): 15 gold in Kernavė, 10 in Medvėgalis; two hours; health back,
  weakness gone; mana stays. The diseased only wake (as from a rest); greyed when nobody needs it. The prices and the two
  hours are the agent's.
* The keepers Žygintas (Baltic and the Olden tongue) and Daugailė (Baltic only), four topics each.
* The banya adds its `buildings.tsv` row with a `steam` price, its model and its keeper: no code.

## Play-test

* `bin/game --play tests/play/pirtis.txt`: Kernavė's pirtis, two weak and one poisoned in the party. The hut against the
  references: logs, no chimney, vantos, stones, firewood.
* Space at the door, take the steam bath: 15 gold taken, two hours passed, weakness gone, the poison still there. The tile
  is grey after it.
* `bin/game --play tests/play/pirtis.medvegalis.txt`: the same for 10 gold, Daugailė and her own text.
