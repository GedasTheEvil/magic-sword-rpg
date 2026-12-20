# The duke's errand: letters and gifts to three lords, the land grant as the reward

Status: draft 2026-12-19, size L, needs first: [invitation-letter](solved/invitation-letter.feature.md), [kernave-city](kernave-city.feature.draft.opus.md), [pagan-town](pagan-town.feature.draft.opus.md), [order-town](order-town.feature.draft.opus.md), [slavic-town](slavic-town.feature.draft.opus.md), [languages](solved/languages.feature.md). Needs, [kernave-duke](kernave-duke.feature.draft.opus.md) first: [talk-options](solved/talk-options.tooling.md).

## Idea

The user, 2026-12-19: the duke's quest that wins the party the hill fort's land (main line step 2,
[game-lore.md](../game-lore.md#the-invitation)) is not a big deed: an errand across every faction. The duke sends the
party with his letters to three lords (peers, not vassals: the user, 2026-12-19): a pagan chief, the Order's commander
and a Slavic prince. Some letters need a gift fetched first, to go with the letter. A party of mixed homelands that
speaks the Olden tongue is the right messenger: no side's man. The tongues matter (the user, 2026-12-19): the Order's
commander speaks Germanic, the prince Slavic; the party needs a member who speaks it, or learns it first (plan
languages). The hill fort itself, its monsters and the nykštukai come later (the user, 2026-12-19: postponed).

## Plan

* Step 1, the letter: done in plan kernave-duke (the duke takes the letter, quest `answer_call` done, 1000
  experience; the user, 2026-12-20). The errand's quests need it (`needs answer_call`): the duke offers them only
  after the letter.
* Step 2, the errand: three quests from the duke, given together, done in any order (the user, 2026-12-19):
  * **Medvėgalis** (pagan-town): a letter to chief Skirmantas. Gift: none; the chief asks a favour back before he
    answers (bring fire from Laumkiemis' oak altar in a clay pot? a small fetch quest).
  * **Ritterburg** (order-town): a letter to the commander, with a gift: amber from the coast (bought or found).
    He speaks Germanic only.
  * **Belozersk** (slavic-town): a letter to the prince, with a gift: a good hunting falcon or a sable fur from
    a Kernavė trader (bought). He speaks Slavic only.
  * Each lord gives an answer letter (a quest item) to bring back. Back at the duke with all three: the errand done.
  * Money for the road (the user, 2026-12-20): the duke pays 300 gold in advance when he gives the errand (100 per
    lord: a new quests.tsv column `advance`, gold to the purse when the quest is taken). Enough for one tongue or a
    gift and food, not for all: the party pays the rest. No gold at the end: the land grant is the reward.
* New quest goal kinds (quests.tsv, src/rules/quests.h): `deliver ITEM NPC` (the item handed to another person than
  the giver, taken from the grid at the talk; the recipient shows a tile for it) and a quest's `needs QUEST...` (given
  only once those are done). The talk to a lord needs the party to speak his tongue (plan languages); without it, the
  languages plan's "You don't understand Germanic."
* The reward (main line step 2): the duke grants the party the land of the hill fort: a deed (quest item, readable:
  the land's name **Vilkakalnis**, the user, 2026-12-19) and an award; the fort's place and what follows (the burnt village, the
  fort's dungeon, the nykštukai, rebuilding) are later plans. The quest log's last line points there.
* Texts: the letters (sealed, not readable: "Sealed with the duke's seal"), the lords' answers, the deed, the talk.
  The lords' reactions (the user, 2026-12-19): the chief is proud and wary of the duke's Christian guests; the commander cold and
  polite; the prince friendly and trading-minded. No word of the devil worshippers yet (game-lore.md).
* Unit tests: the deliver goal, the needs chain, the advance paid once at taking, the tongue check at a lord.

## Play-test

* A play script at Kernavė's hall with `answer_call` done and a party that speaks Germanic and Slavic: the duke gives
  the errand; the purse gains 300 gold; the log shows three quests.
* A play script per lord with his letter and gift: deliver, get the answer; then back at the duke: the deed.
