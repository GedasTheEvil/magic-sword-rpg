# Village residents: people behind the doors and their talk

Status: solved 2026-12-15 (play-tested by the user). Was: implemented 2026-12-14, waiting for the user's play-test. Was: draft 2026-12-13, size L, needs first: [village-map](village-map.feature.md).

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
  clothes, not the party's: the men in white linen shirts ([design.md](../../design.md#setting), Clothing).
  Skins, hair, beards, eyebrows from MPFB's installed CC0 packs ([modeling.md](../../modeling.md), MPFB2); the linen
  shirts scripted (the packs' shirts are modern).
* Names and greetings (proposal, Lithuanian in sound): the elder, the herb woman, the smith, the tavern keeper, two
  or three villagers; each with two or three topics of local news (the rats, the bats, the forest, the hill fort).
* Outdoor walking villagers (MM's street NPCs): not in this plan.
* Unit tests: the table's checks (unknown portrait, building), the topic file's parse.

## Play-test

`bin/game --play tests/play/village-npcs.txt` (in front of the elder's door).

* F (or Space) at the door: the elder's house, Vaidotas's portrait, his greeting; click his topics and read them.
* Right-click (hold) his portrait: who he is. Escape leaves.
* The tavern (north-east of the yard) has two people: click each portrait. The granary: nobody inside, rats.
* Every house round the yard has its own person with a face that fits (men in white linen shirts).

## Play-test feedback

### Round 1 (2026-12-15)

- [x] the building screen's text panel and topic tiles cover the party bar's portraits (rule: the bar is never covered, only the main menu and the party's creation hide it)
