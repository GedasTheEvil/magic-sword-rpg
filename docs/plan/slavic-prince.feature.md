# Belozersk's prince and people: Mstislav, the boyar

Status: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs [slavic-town](slavic-town.feature.md) first.

## Idea

Split from [slavic-town](slavic-town.feature.md) (2026-12-20): the prince who receives the duke's letter, and the town's people.

## Plan

* The terem's door (plan slavic-kremlin) to its building screen.
* People (`npcs.tsv`, talk files): the prince (knyaz) **Mstislav** (the user, 2026-12-19; friendly and
  trading-minded; Slavic only: plan languages), a boyar who speaks the Olden tongue, townsfolk walkers (Slavic).
  Receiving the letter: plan dukes-errand.
* Slavic faces: plan [slavic-faces](solved/slavic-faces.feature.md) helps, not a must.

## As built

* The terem's door (303 185.75) leads to the screen `prince_terem`: Mstislav and the boyar **Tverdislav** (names but
  Mstislav's: the agent's). The boyar speaks the Olden tongue and sends a party without Slavic to Milena in Kernavė.
* Six walkers, Slavic only: the groom Ratibor in the kremlin's yard, Dobrava on the square, old Nekras on the south street,
  the carter Putyata on the west road, Milava on the east lane, the fisherman Gostomysl at the landing. Three new
  shared models (`slav_man_2`, `slav_woman_2`, `slav_old_man_1`); the others wear Kernavė's two.
* A new headgear for portraits, `fur_cap` (paper_doll.py `fur_cap_parts`): the prince's and the boyar's.
* No shops, no letter: plans [slavic-shops](slavic-shops.feature.draft.sonet.md), [dukes-errand](dukes-errand.feature.draft.opus.md).
* Unit tests `slavic_prince_test.cpp`; scenarios `slavic-prince`, `slavic-prince-talk`.

## Play-test

`bin/game --play tests/play/slavic-prince.txt` (before the terem), `bin/game --play tests/play/slavic-prince.foreign.txt`
(at its door, nobody knows Slavic), `bin/game --play tests/play/slavic-prince.town.txt` (on the square)

* The terem: Mstislav and Tverdislav talk; Ratibor in the yard.
* Without Slavic: "You don't understand Slavic." from Mstislav; the boyar talks in the Olden tongue.
* The square, the streets and the landing: Dobrava, Nekras, Putyata, Milava and Gostomysl walk and talk.
