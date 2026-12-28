# Prices of memberships, knowledge and new skills

Status: solved 2026-12-28 (play-tested by the user). Was: implemented 2026-12-28, waiting for the user's play-test. Was: draft 2026-12-28, size M, needs nothing first.

## Idea

The user, 2026-12-28: what a teacher or a guild's seller asks depends on the party's reputation and the learner's Merchant
skill, between a lowest and a highest price per kind. In Laumkiemis:

| Kind | Lowest | Base | Highest | Today |
|---|---|---|---|---|
| Guild membership | 40 | 60 | 150 | 50, fixed |
| Knowledge | 75 | 120 | 250 | 150 to 500, fixed |
| Language | 175 | 300 | 700 | 100 to 300, fixed |
| Skill (none to normal) | 250 | 500 | 1500 | 50 to 400, haggle and reputation |
| Light or Dark magic | 1000 | 2000 | 6000 | 1000, haggle and reputation |

* Each region adds its tax to all three numbers. Laumkiemis has none: the starting village is the cheapest place to learn.
  Kernavė +10 %, the other towns +20 %.
* Light and Dark magic are special, mid-game skills: 1000 is their lowest price, the rest scaled up from it (the user,
  2026-12-28; the skill row x 4, the agent's reading).
* A grandmaster of Merchant pays the lowest price in every region, even with a Hated reputation.

This replaces the prices of 2026-12-17 (tongues 100 to 300, a membership 50) and "a guild's fee is fixed".

## Decisions (the user, 2026-12-28)

* **A start without a Balt** keeps its 200 gold though Baltic costs 300: the party earns the rest first. Check in play that it
  can before it speaks Baltic (loot sold in the shops, which trade without the tongue).
* **A rank is not learning a skill**: the rank trainers' prices (500, 2000, 5000) are not affected, no tax either.

## Decisions (the agent's, open to change)

* **Base** is what a party at reputation 0 pays with no Merchant skill.
* **The formula.** `h` = `haggle(learner) / 30` (0 to 1), `r` = the reputation held within -25 to 25.
  `s = h + (r > 0 ? r / 50 : r / 25)`, held within -1 to 1.
  `s >= 0`: base - (base - lowest) x s. `s < 0`: base + (highest - base) x -s. Then the tax, then rounded to whole gold.
  * Hated and no Merchant: the highest. Liked and no Merchant: half the way down to the lowest.
  * Haggle 30 below grandmaster (master 10): the lowest from reputation 0 up, the base at Hated.
  * Grandmaster: `s` = 1 whatever the reputation. Test the rank, not `haggle() == 30`: a master 10 has that too.
* **The lowest price has the tax on it too**: a grandmaster pays 250 for a skill in Laumkiemis, 275 in Kernavė, 300 elsewhere.
* **One price per kind**: every skill but Light and Dark costs the same, every tongue too. The per-row prices go.
* **Kinds.** Language: Baltic, Slavic, Germanic, Latin (Olden is never taught). Knowledge: letters, rune lore, cartography,
  calendar, foraging. Membership: the `guild_*` rows.
* Training, healing, food and beds stay fixed too, without a tax.
* **Shops keep their own formula** (`askingPrice`): no tax on wares.
* The tax is by region: Pagirys 0 (Laumkiemis, and Anselm's house on the river road), Kernavė 10, Medvėgalis, Ritterburg,
  Belozersk and Vilkakalnis 20.

Samples, a skill (the unit test's table):

| Learner and reputation | Laumkiemis | Kernavė | Others |
|---|---|---|---|
| Grandmaster, any | 250 | 275 | 300 |
| No Merchant, Liked 25 | 375 | 412 | 450 |
| Merchant normal 6, 0 | 450 | 495 | 540 |
| No Merchant, 0 | 500 | 550 | 600 |
| No Merchant, Hated -25 | 1500 | 1650 | 1800 |

(412.5 rounds down; round down everywhere.)

## Plan

* `content/tables/lesson_prices.tsv`: a row per kind (`membership`, `knowledge`, `language`, `skill`, `path_skill`: Light and Dark), columns `lowest`, `base`,
  `highest`. The loader refuses a missing kind and anything but 0 < lowest <= base <= highest.
* `knowledge.tsv`: the `price` column becomes `kind` (`language` or `knowledge`; a guild row `membership`; Olden empty: never
  taught, and `checkTeachers` says so). `skills.tsv`: drop `learn_price` and `checkSkillTeachers`' check of it.
* `region.map`: a header line `tax N` (percent, 0 to 100), beside `faction` (`map_lines.h` `MapHeader`); an indoor map inherits it
  from its exit's region as it does the faction. `mapcheck`: an error for a region with a `faction` and no `tax`.
* `src/rules/lesson_prices.h`: `lessonPrice(tables, kind, learner, reputation, tax)`, GL-free. `learnerPrice` goes.
  The reputation and the tax travel together in one struct from `Talker` (it has the faction already), not as two more ints.
* `knowledge.cpp`: `canLearn`, `learn`, `learnText`, `learnTitle` and `learnOffer` take the terms. `learnOffer` names the selected
  character's price, so the greeting and the tile never differ; it follows when another one is selected.
* Skills: `canLearnSkill`, `learnSkill`, `learnSkillTitle` the same.
* The Merchant skill's text in skills.tsv: it haggles lessons too.
* Tests: the sample table, all five kinds at their three numbers, the grandmaster at -50, master 10 against grandmaster at
  Hated, the tax inherited indoors, the loader's refusals. Update the tests that name old prices (`knowledge_test`,
  `skill_teachers_test`, `reputation_test`, `talk_tile_icons_test`) and any scenario that pays for a lesson.
* Docs: design.md (Skills, Knowledge, Magic guilds, Reputation's "What it does", foraging's 150 gold), glossary (lesson price,
  region tax), skills-audit.md, where-is-x.md.
* No save change: prices are not saved.

## Play-test

* `tests/play/lesson-prices.txt`: Laumkiemis, 5000 gold, reputation 0, a member with Merchant and one without. The skill tile says
  500 for the one without, less for the other; the Guild of Fire's membership 60.
* `tests/play/lesson-prices.hated.txt`: Kernavė, Hated by the duke, one member a grandmaster of Merchant. Select them: a skill
  costs 275. Select another: 1650.
