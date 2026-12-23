# Kernavė's shops and townsfolk: tavern and inn, market, smith

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size M, prio medium, needs [kernave-city](kernave-city.feature.md) first.

## Idea

Split from [kernave-city](kernave-city.feature.md) (2026-12-20). The everyday trades of the Baltic
district, as in Laumkiemis (plan village-shops), a town's worth.

## Plan

* Buildings (`buildings.tsv`, door screens on houses kernave-city placed in the Baltic district): a tavern and inn
  (meals; beds: plan tavern-bed), a market (a general trader), a smith and armourer.
* Keepers (`npcs.tsv`, Lithuanian-sounding names of our own, talk files as in `content/talk/laumkiemis/`) and their
  `shops.tsv` rows. Stock (the implementer's choice, not yet decided with the user): a town's, more and a step
  better than Laumkiemis' from the items that exist, nothing new.
* Baltic townsfolk walkers in the district's streets (`walker` lines; plan village-walkers), a topic or two each.
* `bin/mapcheck` clean.

## Done

* The inn (`town_inn`, Aldona) is the tavern model in the place of yard_1's house north of the square; the market
  house (`town_market`, Saulius) yard_3's house with barrels outside; the smithy (`town_smithy`, Kęstas) the smithy
  model in the place of yard_4's house. Two flower beds that stood in the new walls are gone.
* Stock and teaching: [design.md](../../design.md#trade). Meals 3 gold.
* Townsfolk: Ramunė, the boatman Tauras and old Jūratė, three new walker models and six portraits.
* Not here: beds (plan [tavern-bed](../tavern-bed.feature.md)).

## Play-test

`bin/game --play tests/play/kernave-shops.txt` (west of the square, 1500 gold)

* Ahead, the market house (barrels) and the smithy (open front): Saulius sells potions, bottles, cloaks and belts
  and buys most things; Kęstas sells more and better arms than Laumkiemis (composite bow, plate), repairs.
* North of the square the long inn: Aldona sells food at 3 gold a meal.
* Ramunė, Tauras and Jūratė walk the lanes between them and the oak; F talks to them.
