# Quests: a text of their own once they are long done

Status: draft 2026-12-30, size S, needs nothing first.

## Idea

The user, 2026-12-30: a quest has four states, each with a text of its own.

| State | When | quests.tsv | Today |
|---|---|---|---|
| started | the tile gives the quest | `offer` | there |
| in-progress | asked again, the goal not met | `waiting` | there, for every quest |
| complete-fresh | the click that pays the reward | `done` | there |
| complete-old | every later click on the finished tile | `after` (new) | missing: `done` is said again |

Example (granary rats), complete-old: "Thanks again about those rats."

Decided with the user (2026-12-30):

* Fresh turns old on the next click, even in the same talk. Nothing new is saved: `QuestStep::Done` is complete-old.
* The `waiting` texts stay as they are: they carry the directions to the goal.
* Where the `done` text holds a direction or a hint the party can still use, `after` repeats it in brief; elsewhere it only
  thanks.

## Plan

* `content/tables/quests.tsv`: a column `after`, right after `done`, filled for all 34 quests from the table below. Its header
  comment: "done: said at the reward; after: said on every later click". A quest without it is an error, as with
  `done`. Several unit tests have quest tables of their own (`grep -l waiting tests/unit/*.cpp`): give them the
  column, or report the empty cell from `checkQuests` instead of `parseQuests`, whichever changes less.
* `src/rules/quest_row.h`: `QuestRow::after`. `src/rules/quests.cpp`: `parseQuests` reads it; `talkQuest` returns it in
  `case QuestStep::Done`. The reward itself (the end of `talkQuest`, and `talkPieces` for the last piece) keeps `done`.
* Comments that say the done text is said again: `quests.h` (top, column list), `quest_row.h`.
* Tests in `tests/unit/quests_test.cpp`: the reward says `done`, the next click `after`, and the click after that too, with
  no second reward; the same for a quest in pieces; a row without `after` is an error. The `answer_call` test
  ("thanked for again, nothing more") now expects `after`; look for others that expect `done` twice.
* `docs/design/quests.md`, first paragraph: "done: the done text again, nothing more" becomes the `after` text. Glossary row
  `quest`: the four texts.
* `tools/quest_graph.py` and `tools/balance_test.py` read or write quest tables: check that they take the new column.
* Play script `tests/play/quest-old-text.txt`: beside Vaidotas, `granary_rats` given and its goal met.

Not in this plan: the month's bounties (they have "Come back next month." already), story turns (no tile).

## Texts

The agent's drafts, open to change. They must stay true for the rest of the game, so none speaks of "today" or of what comes next, and none needs the duke to be there (he leaves: plan
[duke-leaves](events.duke-leaves.feature.draft.opus.md)) or the church to be a church (on the Pagan path it is a temple). Nobody says what stood in the duke's letters.

| Quest | `after` |
|---|---|
| herb_woman | Your chanterelles are long dried and your bilberries long eaten. Thank you again for them. |
| granary_rats | Thanks again about those rats. The cats have grown fat and lazy since, and nobody minds. |
| bat_cave | Thank you again for the bats. How does my bow shoot? Keep the string dry, and it will outlive us both. |
| answer_call | You brought my letter home, and I have not forgotten it. |
| proof_bravery | You have shown me what you are, down in that bog. I do not need to see it twice. |
| old_bear | The birds sing among those rocks again. I still go round them. Habit. |
| broken_bell | You carried her a long way, and I remember it whenever I hear any other bell. |
| fort_church | Four walls and a roof, and you raised them. I pray for the ones who built it, whoever is at home in there. For the ones who held the ladder, too. |
| four_proofs | Four proofs, and I have told everyone who asked, and some who did not. Wipe your feet. |
| spirit_alchemy | You have found her, the spirit in the kettle. I have nothing to add to that. Stir slowly. |
| dukes_errand | Three answers, and you brought me all of them. Vilkakalnis is yours, and my seal is under it: east of Laumkiemis, by the road that the woodcutters cut free. |
| letter_medvegalis | I have read his letter, and what stands in it stays with me. Your fire burns beside ours. That I do not forget. |
| letter_ritterburg | The brothers have their beads. The letter I have kept. It was a better one than I had expected. |
| letter_belozersk | The sable? My wife has it, what did I tell you! And the letter I keep where she does not look. No, I do not say what is in it. |
| favour_medvegalis | Our fire on Skirmantas' hill. My grandfather would not have believed it. A chip of oak in the evening, remember. |
| steward_roof | The tent is in order, I have looked at the seams. To Vilkakalnis: over the ford at Laumkiemis, south round the bog, then east. |
| fort_way | You cleared the way up, and it is written down, with the date. |
| fort_tent | You put that tent up crooked, and I never slept better. Do not tell anybody. |
| fort_village | None of them left in the village. I still count now and then. A fire down there makes your food last twice as long. |
| fort_mine | No hammers. I put my ear to the ground every evening, and I hear only the ground. |
| fort_mine_trade | A count, a ware, a payment, and one thing without a column. All four are in my chest, and the chest is locked. |
| fort_engineers | The engineers were a good find. They shake their heads at everything, and then they build it. For a new building, ask me. |
| fort_dwelling | A roof, a table and a bed, and the rain stays outside. I thank you for it again, and I do not thank easily. |
| fort_tavern | Mingailė's kitchen is in order. I check it daily. |
| fort_guardhouse | Skomantas' men still salute, and I still nod. We have grown used to it. |
| fort_herbalist | Nomeda was a good choice. No cough. I listen for it sometimes at night. |
| fort_store | Gleb's books and mine agree to the last coin. You do not know how rare that is. |
| fort_stable | The coach goes to Laumkiemis on the second, the fourth and the sixth day. Frowin is never late. |
| fort_smithy | I have not opened Lutz's lock yet. I have not given up either. |
| fort_training | I stand straight now, even when Sirvydas is not looking. Thank you, I suppose. |
| wedding_brooch | I wear it every day now, not only on the feasts. The two snakes and I, we thank you. |
| ransom | My daughter is home, and it is you who brought her. In every house from here to the coast they know it. |
| ransom_paid | We are quits, you and I. The chest went in, she came out. I do not count a thing twice. |
| ransom_chest | The four thousand are yours, and they stay yours. It is in the book, under lost. Do not make me open the book. |

Before writing them in, check against `done` and the talk files that nobody is said to be where they are not
(`fort_stable`: the coach's days in `buildings.tsv`).

## Play-test

* Click "granary rats" at Vaidotas: the reward text, the gold. Click it again: "Thanks again about those rats...", no gold.
* Leave and talk again: still the short thanks.
* A quest not yet done, clicked again: its reminder, as before.
