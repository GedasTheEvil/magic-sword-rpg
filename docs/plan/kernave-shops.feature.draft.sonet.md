# Kernavė's shops and townsfolk: tavern and inn, market, smith

Status: draft 2026-12-20, size M, prio medium, needs [kernave-city](solved/kernave-city.feature.md) first.

## Idea

Split from [kernave-city](solved/kernave-city.feature.md) (2026-12-20). The everyday trades of the Baltic
district, as in Laumkiemis (plan village-shops), a town's worth.

## Plan

* Buildings (`buildings.tsv`, door screens on houses kernave-city placed in the Baltic district): a tavern and inn
  (meals; beds: plan tavern-bed), a market (a general trader), a smith and armourer.
* Keepers (`npcs.tsv`, Lithuanian-sounding names of our own, talk files as in `content/talk/laumkiemis/`) and their
  `shops.tsv` rows. Stock (the implementer's choice, not yet decided with the user): a town's, more and a step
  better than Laumkiemis' from the items that exist, nothing new.
* Baltic townsfolk walkers in the district's streets (`walker` lines; plan village-walkers), a topic or two each.
* `bin/mapcheck` clean.

## Play-test

* Kernavė's Baltic district: eat at the tavern, trade at the market and the smith (a bigger shelf than Laumkiemis'),
  talk to townsfolk in the streets.
