# Village residents: people behind the doors and their talk

Status: draft 2026-12-13, size L, needs first: [village-map](solved/village-map.feature.md).

## Idea

MM's houses: a door opens a building screen with the people inside, each a portrait and a few topics to click. The
village's elder, herb woman, smith, tavern keeper and a few villagers (game-lore's first village) get names, faces and
talk. Shops' trade: plan village-shops; quests: plan village-quests (both build on these screens).

## Plan

* An NPC table (`content/tables/npcs.tsv`): id, name, portrait, the building they are in, topics. Topic texts in a
  text file per NPC or per building (plain lines, no JSON), so quests and shops can add topics.
* The building screen (`LinkScreens`, the dialog page) shows the building's name, its people's portraits; a click on
  one shows their greeting and topics; a topic click shows its text. Right-click info on a portrait (who they are).
* Portraits: from the MPFB pipeline (plan portraits; not the dungeon-crawl characters, they do not fit), villagers'
  clothes, not the party's: the men in white linen shirts ([design.md](../design.md#setting), Clothing).
  Skins, hair, beards, eyebrows from MPFB's installed CC0 packs ([modeling.md](../modeling.md), MPFB2); the linen
  shirts scripted (the packs' shirts are modern).
* Names and greetings (proposal, Lithuanian in sound): the elder, the herb woman, the smith, the tavern keeper, two
  or three villagers; each with two or three topics of local news (the rats, the bats, the forest, the hill fort).
* Outdoor walking villagers (MM's street NPCs): not in this plan.
* Unit tests: the table's checks (unknown portrait, building), the topic file's parse.

## Play-test

* `bin/game` in the village: F at the elder's door shows the elder; click topics, read the texts.
* Each named building has its people.
