# Rank teachers live in houses and castles

Status: draft 2026-12-28, size M, needs nothing first.

## Idea

The user, 2026-12-28:

* Whoever teaches a skill's rank (expert, master, grandmaster: a `trains SKILL RANK` line) lives in a house, an elder's
  house too, or in a castle. Never in a church, a shop or a magic guild.
* The drill hall in Kernavė (Hartwig) counts as a shop.
* **A building either teaches new skills or raises them, never both**: no `learn SKILL` and `trains SKILL RANK` under one
  roof, whoever of its people has the line and whatever the skill.
* If a town lacks houses, new ones are added to its map.
* The new teachers' portraits are re-used from the NPC portraits there are, but never the duke's, the lord's, the
  commander's or the boyar's (`vytenis`, `skirmantas`, `konrad`, `mstislav`).

Learning a new skill (`learn SKILL`) stays in the shops, guilds and churches. So do the memberships, the
knowledge and the training halls' levels (`trains MAX`).

## Decisions (the agent's, open to change)

* The keepers, priests and guild masters stay where they are and lose only their `trains SKILL RANK` lines. New people take these.
* A tavern counts as a shop (it has a shops.tsv row), so does the herb woman's house. A temple counts as a church, the grove's
  sanctuary in Medvėgalis too. The bajoras' hall, the boyar's terem and the commander's hall are castles.
* **No new house is needed**: Laumkiemis has room in the elder's house and two homes; the other towns have houses with a door and
  nobody inside.
* **No membership for a rank any more**: it was asked because the guild taught it. A member's rights stay: buying, learning the
  school. The path's rules (`christian`, `pagan`) move with their lines.
* The second rule leaves one clash after the moves: Tarvydas teaches staff as a new skill beside his rank lessons. `learn staff`
  goes to Gailius, the smith of Medvėgalis, who sells staves.
* Knowledge, memberships and a training hall's levels are no skills: they may share a roof with either (Vaidotas sells the
  Guild of Fire's membership). Gedgaudas trains levels and teaches armsmaster and bodybuilding as new skills, no rank: he moved to a tent of his own (plan
  [training-tent](solved/training-tent.feature.md)). Hartwig keeps his levels and `learn armsmaster`, `learn bodybuilding`.
* Every town keeps the ranks it teaches today, so no journey gets longer.

These teachers stay as they are: Tarvydas (his house; without `learn staff`), Milda (her house, no shop), Tikhon (his izba), Tverdislav (the terem),
Ludger and Sieghard (the commander's hall).

## Who moves

| Town | Lessons | From | To |
|---|---|---|---|
| Laumkiemis | fire E | Ugnė, guild | Vaidotas, the elder's house (he keeps the guild's roll) |
| | dagger E | Tautvydas, smithy | new: an old comrade of Gedgaudas, the elder's house |
| | air E | Audrius, guild | new: an old man who reads the lake's winds, `house_2` (Gaudrimas's) |
| | alchemy E | Žieda, herb shop | new: an old woman, `house_3` (Vaiva's) |
| Kernavė | sword E, light armour E, medium armour M | Kęstas, smithy | new: a Leitis, `guards_house` in the castle (one of those who stay on either path: plan [duke-leaves](events.duke-leaves.feature.draft.opus.md)) |
| | fire E, air E | Gintarė, Vėjas, guilds | new, a `baltic_house` |
| | water E, meditation E | Rusnė, Morta, guilds | new, a `baltic_house` |
| | identify item E, repair E | Saulius, Skaistė, shops | new, a `baltic_house` |
| | body E, M christian, GM | Hedwig, guild; Dietmar, church | new, a `germanic_house` |
| | bow E, identify monster E, perception E | Radko, shop | new: a hunter, a `slavic_house` |
| | armsmaster E, bodybuilding E, mace M | Hartwig, drill hall | new: an old soldier, a `germanic_house` |
| Medvėgalis | spear E, mace E | Gailius, smithy | new: a warrior, `warriors_house` on the fort |
| | repair M | Gailius, smithy | new: an old smith, a `hill_house` |
| | staff M, meditation M, spirit M pagan, water GM | Almantas, sanctuary | new: the bajoras' old seer, `chief_hall` |
| | spirit E, learning M, mind M pagan | Austėja, sanctuary | new: an old woman who kept the fire, a `hill_house` |
| | earth E, M pagan, GM | Visvaldas, guild | new, a `hill_house` |
| Ritterburg | learning E, earth M christian | Ambrosius, shop | new: a scholar, an `order_town_house` |
| | spirit E, M christian, GM, mind M christian | Gerold, church | new: an old canon, an `order_town_house` |
| | crossbow E, M, heavy armour E, M | Reinhold, shop | new: an old man-at-arms, an `order_town_house` |
| | identify item M | Dieter, shop | new: `salt_merchant_house` |
| | disarm traps M | Kunigunde, tavern | new: a locksmith, `nailsmith_house` |
| Belozersk | axe E, medium armour E, shield E | Kuzma, smithy | new: a warrior, `druzhina_house` in the kremlin |
| | dagger M, disarm traps E | Lyubava, tavern | new: a boatman, `boatbuilder_house` |
| | merchant E, water M christian | Savva, church | new, a `slavic_house` |

23 new people, 1 of today's (Vaidotas). Which door of a shared row is the implementer's choice: near the town's middle, or
near the trade it belongs to.

## Plan

* `npcs.tsv`: 23 rows with a `building`. Names of our own, fit for their people (`names.tsv`), none used already. `speaks`: at
  least the tongues of the one they take over from, so no party loses a teacher.
* **Portraits** (the `portrait` column, no new pictures): the same people, sex and about the same age, from a person of another
  town, so no face is met twice in one town; no face for two new teachers. Walkers' faces before keepers'.
  * Baltic teachers: Laumkiemis, Kernavė and Medvėgalis lend to each other.
  * Germanic teachers in Ritterburg: Kernavė's and Laumkiemis's Germans (`jost`, `mechtild`, `wendel`, `hartwig`, `hedwig`,
    `dietmar`, `anselm`); the two in Kernavė: Ritterburg's.
  * Slavic teachers in Belozersk: Kernavė's Slavs (`zhdan`, `zlata`, `radko`, `lubomir`, `milena`); the one in Kernavė: Belozersk's.
  * Look at each picture first: no monk's habit or priest's robe on someone who is neither.
* `buildings.tsv`: a row of its own for each house taken from a shared one (`baltic_house`, `germanic_house`, `slavic_house`,
  `hill_house`, `order_town_house`), named for its teacher ("Name's house"), with the picture of the shared row. Its `door` line in region.map
  gets the new id; the shared rows stay for the rest. A house with an empty-house text of its own drops the text.
* Talk files (`content/talk/<town>/<id>.txt`): a greeting, 2 or 3 topics, the `trains` lines moved over. One topic on what they teach; for a
  path's lesson, whom they teach (as Almantas' "What he teaches" does today).
* The old teachers: drop the lines, and rewrite the topics that promise the lesson so that they name the new teacher and the house. The party
  finds the way by asking where it used to learn.
* Talk tiles: Vaidotas gets one more tile; it must still fit his pages (`talkPages`).
* Rules: `canLearnRank` and `learnRank` lose the `shop` parameter and `NotMember`, dead now.
* **The rule as a test** (`skill_trainers_test.cpp`), so a later teacher cannot break it: a person with a `trains SKILL RANK` line
  has a building, keeps no shop (`shopOf`), and the building is no church or temple (no `heal`, no `donate`, no `church_` or
  `temple_` picture). Another: no building has both a `trains SKILL RANK` line and a new skill to teach (`skillsTaught`, a
  shop's stock counted) among its people. A third: no new teacher has one of the four lords' portraits, and no face shows twice in a region's buildings.
* Update the tests that name the old teachers (`rank_trainers`, `skill_trainers`, `magic_master_teachers`, `kernave_guilds`,
  `kernave_shops`, `order_shops`, `pagan_shops`, `slavic_shops`, `skill_teachers`) and scenarios that learn a rank. "A guild's keeper teaches no
  rank above the guild's" goes; the guild's `rank` still limits its wares.
* Docs: design.md (The path's table, Skills, "Who teaches which rank", the magic guilds' keepers), game-lore.md if it names a
  teacher, where-is-x.md. The other drafts that name a moved teacher.
* Saves: nothing. A rank learned stays; no save names a teacher.

## Play-test

* `tests/play/rank-teachers-at-home.txt`: Laumkiemis before the elder's house, a Sorcerer with fire 4, 1000 gold, in no guild. Vaidotas
  offers "Expert Fire magic for 500"; Ugnė at the guild no longer does, and says where to go.
* `tests/play/rank-teachers-at-home.kernave.txt`: the market square. Kęstas still sells and teaches sword and axe, but no rank;
  the Leitis in the castle's guards' house teaches expert sword.
* A look at the new faces: do they fit, and is any one met twice in a town?
