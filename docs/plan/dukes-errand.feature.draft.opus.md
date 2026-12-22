# The duke's errand: letters to three lords, the land grant as the reward

Status: draft 2026-12-19, size M, needs [quest-deliver](quest-deliver.feature.draft.opus.md), [pagan-chief](pagan-chief.feature.draft.opus.md), [order-commander](order-commander.feature.draft.opus.md), [slavic-prince](slavic-prince.feature.draft.opus.md), [kernave-duke](solved/kernave-duke.feature.md) first.

## Idea

The user, 2026-12-19: the duke's quest that wins the party the hill fort's land (main line step 2,
[game-lore.md](../game-lore.md#the-invitation)) is not a big deed: an errand across every faction. The duke sends the
party with his letters to three lords (peers, not vassals: the user, 2026-12-19): a pagan chief, the Order's commander
and a Slavic prince. A party of mixed homelands that speaks the Olden tongue is the right messenger: no side's man.
The tongues matter (the user, 2026-12-19): the Order's commander speaks Germanic, the prince Slavic; the party needs a
member who speaks it, or learns it first (plan languages). The hill fort itself, its monsters and the nykštukai come
later (the user, 2026-12-19: postponed).

Split on 2026-12-20 (the user: no draft above M) from the first dukes-errand draft into: dukes-errand, [quest-deliver](quest-deliver.feature.draft.opus.md), [errand-gifts](errand-gifts.feature.draft.opus.md).

## Plan

* Step 1, the letter: done in plan kernave-duke (the duke takes the letter, quest `answer_call` done, 1000
  experience; the user, 2026-12-20). The errand's quests need it (`needs answer_call`, plan quest-deliver): the duke
  offers them only after the letter.
* Step 2, the errand: three quests from the duke, given together, done in any order (the user, 2026-12-19), each a
  `deliver` goal (plan quest-deliver): his letter to chief Skirmantas in Medvėgalis (plan pagan-chief), to the
  commander Konrad von Wolfsee in Ritterburg (plan order-commander), to the prince Mstislav in Belozersk (plan
  slavic-prince). Each lord gives an answer letter (a quest item) to bring back. Back at the duke with all three: the
  errand done. The gifts some letters need: plan errand-gifts.
* Money for the road (the user, 2026-12-20): the duke pays 300 gold in advance when he gives the errand (100 per
  lord, the `advance` column of plan quest-deliver). Enough for one tongue or a gift and food, not for all: the party
  pays the rest. No gold at the end: the land grant is the reward.
* The talk to a lord needs the party to speak his tongue (plan languages); without it, "You don't understand
  Germanic."
* The reward (main line step 2): the duke grants the party the land of the hill fort: a deed (quest item, readable:
  the land's name **Vilkakalnis**, the user, 2026-12-19) and an award; the fort's place and what follows (the burnt
  village, the fort's dungeon, the nykštukai, rebuilding) are later plans. The quest log's last line points there.
  The grant opens the way there: until then no travel to it is offered (plan [travel-locks](travel-locks.feature.draft.opus.md)).
* Texts: the letters (sealed, not readable: "Sealed with the duke's seal"), the lords' answers, the deed, the talk.
  The lords' reactions (the user, 2026-12-19): the chief is proud and wary of the duke's Christian guests; the
  commander cold and polite; the prince friendly and trading-minded. No word of the devil worshippers yet
  (game-lore.md).
* A scenario: the errand from the duke to the deed (gifts given by the script).

## Play-test

* A play script at Kernavė's hall with `answer_call` done and a party that speaks Germanic and Slavic: the duke gives
  the errand; the purse gains 300 gold; the log shows three quests.
* A play script per lord with his letter: deliver, get the answer; then back at the duke: the deed.
