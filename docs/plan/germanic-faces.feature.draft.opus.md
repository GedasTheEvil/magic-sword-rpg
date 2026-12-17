# Germanic faces: portraits for Germanic characters

Status: draft 2026-12-17, size M, needs first: [baltic-faces](baltic-faces.feature.draft.opus.md) (the peoples' look as data, the `people` column, the picker order).

## Idea

From the user (2026-12-17): faces per people, as for the Balts. The Missionary is Germanic, a Fighter may be; the
Order's people (later towns, NPCs) are too (design.md Setting, Classes). Settlers and knights from the west; in
reality much like the Balts, so the difference is subtle: a few face targets, hair, and the clothes of the Order.
Our own faces: no copying of any real person or game.

## Plan

* `PEOPLES["germanic"]` in `doll_body.py` (baltic-faces' format): the Baltic race mix or close to it; face targets
  leaning to a longer, narrower face, a higher, narrower nose with a marked bridge, a stronger chin and jaw, deeper-set
  eyes; thin lips.
* 4 portraits, 2 men and 2 women (one young, one grown each; one man tonsured or a cleric's cut for the Missionary),
  hair from blonde to red-brown, light eyes. Clothes: the Order's (a dark or white habit, a cross or the Order's mark
  of our own design, a wimple or veil for a woman), distinct from Baltic and Slavic dress. Paper-doll figure each,
  7 expressions, `portraits.tsv` rows `people=germanic`.
* Picker: a Germanic character sees them first. The default party's Missionary gets a Germanic face (party_default.tsv).
* Outputs: their portraits and paper-doll figures; villagers or walkers of this people when there are any (the Order's people, settlers): avatar and 3D model from the same `PEOPLES` entry.
* design.md **Looks of the peoples** (baltic-faces' section): the Germanic row (face, colouring, dress).

## Play-test

* `bin/game`: the default Missionary has a Germanic face with the Order's dress.
* Cycle its portrait: the Germanic faces first, then the rest.
