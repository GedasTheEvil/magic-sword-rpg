# Pagirys: the oak temple in the sacred grove, healing, donations, skills

Status: solved 2026-12-24. Was: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-22, size M, needs [skill-teachers](skill-teachers.feature.md) first.

## Idea

The user, 2026-12-22: Pagirys gets an oak temple in its sacred grove, near the forest. The Vaidila / Vaidilutė inside
offers the same kind of services as a church: healing for a cost, donations, learning skills. No membership required.

## Plan

* The place is there already (plan [village-map](village-map.feature.md)): the grove on the river meadow east of
  Laumkiemis, the old oak at 296 295, the altar (aukuras) at 295 303, a ring of birches, the forest across the river.
  The temple stands at its edge, clear of the ring, the oak and the track to the ford; its spot flattened with
  `tools/map/terrain.py`.
* A new building model, an oak temple of the old gods (implementer's choice of form); the door opens a building screen
  (MM's way, no interior): a `buildings.tsv` row.
* One keeper, a Vaidila or a Vaidilutė (implementer's choice; name, portrait): an `npcs.tsv` row, a talk file. Not the
  player class of that name: a priest of the grove, who keeps its fire.
* Services, for anyone, no membership:
  * Heal and Donate as in plan [church-temple](church-temple.feature.md) (heal: the whole party's health and
    conditions for gold; donate: a fixed price, 20 to 100 gold; the prices are `buildings.tsv` columns). One shared
    code for every church and temple: whichever of the two plans comes first builds it, the other reuses it.
  * Learn skills (none to normal), plan skill-teachers' `learn` tiles: merchant (the user, 2026-12-22: taught in
    temples and churches); the rest as its table's church row (draft: meditation, learning, identify item).
* The elder's grove topic (`content/talk/laumkiemis/vaidotas.txt`) names the temple and its keeper.
* design.md, First map: the temple. Glossary: vaidila / vaidilutė.
* Unit tests: healing and donation (as in church-temple, if built here). `bin/mapcheck` clean.

## Built (the agent's choices)

* The spot: the level ground at the grove's north edge, 281 273, its door to the old oak; a path to the ring and one to the
  track to the ford.
* The form, `grove_temple`: small and round where Kernavė's `oak_temple` is square: a room of upright oak trunks in a ring of
  eight columns, one shingle roof with a smoke lantern, a gold oak on red over the door.
* The keeper: Girdvainis, a vaidila of about 50 with an oak wreath; he speaks Baltic and the Olden tongue.
* Cheaper than the town: 40 gold to heal, 20 to donate (Kernavė: 50 and 50). The code is plan church-temple's, unchanged.
* He teaches merchant, meditation, learning, identify item, as Kernavė's temple.

## Play-test

* `bin/game --play tests/play/grove-temple.txt`: before the temple, a hurt party with 400 gold; Space at the door.

* A play script by the grove, the party hurt, with gold: enter the temple, no membership asked. Heal: health full, the
  gold taken. Donate: the gold taken, a thanks. Learn merchant: the skill at level 1, the gold taken.
