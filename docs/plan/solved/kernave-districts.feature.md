# Kernavė's Germanic and Slavic districts

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size M, prio medium, needs [kernave-city](kernave-city.feature.md), [peoples-houses](peoples-houses.feature.md) first.

## Idea

Split from [kernave-city](kernave-city.feature.md) (2026-12-20). The user, 2026-12-20: Kernavė is
multicultural in districts: each people settled its own part of the town round the shared market square.

## Plan

* The Germanic district (opposite the oak across the square: the church, from peoples-houses; timber-framed houses,
  the Germanic merchant) and the Slavic district (Slavic log houses, the post mill, the fur trader), by
  `tools/map/decor.py place` on the room kernave-city left.
* People (`npcs.tsv`): a Germanic merchant and a Slavic fur trader (shops; they speak the Olden tongue's basics,
  game-lore.md Tongues; the fur trader sells the sable fur plan dukes-errand may need as a gift); a teacher of
  tongues (Germanic, Slavic; plan languages; where: the implementer's choice); townsfolk walkers in each district
  who speak only their district's tongue (npcs.tsv `speaks`); keepers and traders the Olden tongue too.
* The church's door leads to its screen; its services come with plan church-temple.
* `bin/mapcheck` clean.
* A training hall (plan [training-hall](training-hall.feature.md)): a master whose talk has `trains MAX`,
  higher than Laumkiemis's 10 (agent's default: 20), in a building of a district.

## Done

* The church (`wooden_church`) on the square's east side, its tower door facing the oak. The Germanic district: six
  yards along the east road and a lane north of it; the Slavic one: six yards on a lane from the square to the post
  mill and by the river road. Lanes painted by terrain.py; the region was not generated again. Seven spots left free
  for the guild houses are listed in region.map (plan kernave-guilds).
* Germans: Wendel (merchant), Hartwig (master at arms, `trains 20`; armsmaster, bodybuilding), the cooper Jost, the
  baker Mechtild. Slavs: Radko (fur trader, the sable fur), Milena (teaches Germanic and Slavic), the miller Zhdan,
  Zlata. Portraits of their peoples, four new walker models (`german_man_1`, `german_woman_1`, `slav_man_1`,
  `slav_woman_1`).
* The two traders speak only their own tongue: the Olden tongue's basics are the 30 % worse trade (game-lore.md,
  Tongues). Hartwig and Milena speak the Olden tongue too.
* The church's screen has no person yet: the priest comes with plan church-temple.

## Play-test

`bin/game --play tests/play/kernave-districts.txt` (by the oak, 1500 gold; Darius has experience to train)

* Walk across the square from the oak to the church; its door opens its screen.
* Behind it the Germanic district: the cooper Jost on the lane and the baker Mechtild talk (Bruno speaks Germanic).
  On the east road trade with Wendel; next door Hartwig trains up to level 20 (his Train tile:
  More).
* Down the Slavic lane to the post mill: Zhdan and Zlata say only "You don't understand Slavic."; Radko (first house on
  the left) sells the sable fur 30 % dearer.
* Milena, across from Radko: learn Slavic (150 gold); now Radko, Zhdan and Zlata talk, and the fur costs 80.
