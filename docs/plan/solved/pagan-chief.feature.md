# Medvėgalis' chief and sanctuary: Skirmantas, the krivis

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs [pagan-town](pagan-town.feature.md) first.

## Idea

Split from [pagan-town](pagan-town.feature.md) (2026-12-20): the chief who receives the duke's letter, and the sanctuary.

## Plan

* The chief's hall on the fort (a model: Kernavė's hall from plan kernave-duke reused or a smaller Baltic hall, the
  implementer's choice), its building screen.
* The sanctuary in the grove: the krivis, the high priest (later the pagan path's teachers), and the vaidilutės, the
  fire keepers.
* People (`npcs.tsv`, talk files): the chief **Skirmantas** (the user, 2026-12-19; proud, wary of the duke's
  Christian guests), the krivis, vaidilutės. They speak Baltic only, the krivis the Olden tongue too (npcs.tsv
  `speaks`, plan languages). Receiving the letter: plan dukes-errand.

## As built

* The chief's hall: a new model (`chief_hall`, village.py `build_chief_hall`), a thatched log hall 12 x 7 m, painted round
  shields on its front, carved poles before its porch; in the middle of the fort's top, its porch towards the gate.
* The sanctuary: the `oak_temple` model again, in the glade behind the eternal fire, its door to it. No services (healing,
  donations, teaching): later plans.
* People (names the agent's, but Skirmantas): the krivis **Almantas** and the elder vaidilutė **Austėja** in the
  sanctuary, the young vaidilutė **Rasa** a walker standing watch at the fire (a new model, `vaidilute_1`). All speak
  Baltic, the krivis the Olden tongue too. Talk in `content/talk/medvegalis/`; the duke's letter: plan dukes-errand.
* A new headgear, `wreath` (paper_doll.py `wreath_parts`), portraits and walkers; plan
  [vaidila-walker](../vaidila-walker.feature.draft.opus.md) can use it.
* Unit tests `pagan_chief_test.cpp`; scenarios `pagan-chief`, `-talk`, `-foreign`, `-grove`, `-rasa`, `-sanctuary`.

## Play-test

`bin/game --play tests/play/pagan-chief.txt` (on the fort), `bin/game --play tests/play/pagan-chief.foreign.txt` (at the
hall's door, nobody knows Baltic), `bin/game --play tests/play/pagan-chief.grove.txt` (at the grove)

* The fort: the thatched hall with shields and carved poles; inside, Skirmantas talks (the duke, his guests, the fort).
* Without Baltic: "You don't understand Baltic." and no topics.
* The grove: Rasa in white with a rue wreath watches the fire; the oak temple behind it: the krivis Almantas and Austėja.
