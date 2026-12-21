# Kernavė's Germanic and Slavic districts

Status: draft 2026-12-20, size M, prio medium, needs [kernave-city](solved/kernave-city.feature.md), [peoples-houses](peoples-houses.feature.draft.opus.md) first.

## Idea

Split from [kernave-city](solved/kernave-city.feature.md) (2026-12-20). The user, 2026-12-20: Kernavė is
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
* A training hall (plan [training-hall](solved/training-hall.feature.md)): a master whose talk has `trains MAX`,
  higher than Laumkiemis's 10 (agent's default: 20), in a building of a district.

## Play-test

* Kernavė: cross the square from the oak to the church; a German in the Germanic district who speaks only Germanic,
  a Slav in the Slavic one; trade with the merchant and the fur trader; learn a tongue.
