# The duke's letter of invitation: in the packs at the start, readable

Status: solved 2026-12-19 (play-tested by the user). Was: implemented 2026-12-19, waiting for the user's play-test. Was: draft 2026-12-19, size M, needs nothing first.

## Idea

The user, 2026-12-17 and 2026-12-19: the game opens with the duke's letter of invitation in the party's packs
([game-lore.md](../../game-lore.md#the-invitation)). It is why people of different homelands travel together, and it
points the party north to Kernavė (plan [kernave-city](../kernave-city.feature.draft.opus.md)). Its text is ours (the
user: "use your imagination"); the text below is confirmed (the user, 2026-12-19); the implementer may polish its wording.

## Plan

* A quest item `invitation_letter` ("Letter of invitation"; quest items are not sold, not dropped) in the first
  character's grid at every new game: the creation screen's party and the default party (`party_default.tsv`) alike.
  A quest item in `quest.tsv`, but readable: a quest item may name a text too (or the letter is a book row that cannot
  be sold or dropped: the implementer picks the smaller change).
* Readable text: books.tsv's `text` names a text id, but nothing shows it yet. Add the texts' home
  (`content/texts/<id>.txt`, plain lines, a first line as the title) and the reading box: a right-click on a readable
  item shows its text in the info box (the shared look, `src/render/ui_draw.h`; a long text scrolls or pages). The herb
  woman's note gets its text the same way. Plan [letters-runes](../letters-runes.feature.draft.opus.md) later adds who can
  read what; the letter is in the Olden tongue, so every reader can (no `script` check for it, ever).
* Picture: a folded parchment with a red wax seal, the duke's sign (a mounted rider, our own drawing; the user, 2026-12-19),
  1 x 2 cells; painted by a tools/textures script as the other item pictures.
* The text (the user, 2026-12-19):

  > **To every free man and woman of every land, greetings from Vytenis, Duke of the Baltic lands, lord of Kernavė.**
  >
  > I write in the Olden tongue, which no land owns, so that every land may read me.
  >
  > Kernavė stands open. Come, traders, and sell what you will at my market: no toll at the gate for a year and a day.
  > Come, smiths, builders, masons and weavers: you shall have land to hold and to leave to your children. Come, men
  > of arms: your sword is paid in good silver and your oath is to me alone. Come, seekers and wanderers: there is
  > work here for brave hands.
  >
  > In my lands no one is asked which god he prays to. The oak and the cross stand side by side in Kernavė, and he who
  > burns one or breaks the other answers to me.
  >
  > And to those who prove themselves worthy before me I promise more than silver: a hill fort of the old days, with
  > the land around it, to hold as their own.
  >
  > Bring this letter to my hall in Kernavė, north along the river road. Show it at the gate.
  >
  > *Vytenis, by his own seal.*

* The quest log: the letter starts a quest "Answer the duke's call" (log line: "Bring the letter to Duke Vytenis in
  Kernavė, north of Laumkiemis"), given at the start; it is done in plan
  [dukes-errand](../dukes-errand.feature.draft.opus.md) (Kernavė's gate and the duke). Until then it shows in Current
  quests and never completes.
* Unit tests: a new party holds the letter; the text loads; a quest item cannot be sold or dropped.

## Done (2026-12-19)

* `invitation_letter` in `items/quest.tsv`: quest items got an optional `text` column (the smaller change); the texts
  in `content/texts/<group>/<id>.txt` (group `quest`; media_check's `content/texts` by the item's kind), loaded with the
  tables (`Tables::texts`, `parseText`; a missing one is an error on the item's row). The herb woman's note has its
  text too.
* No separate reading box: the right-click info box shows the text after the name, a blank line before each paragraph,
  lines over `INFO_WRAP` (112 canvas units) wrapped. The letter fits the canvas with room to spare.
* `answer_call` in quests.tsv has no giver: `giveStartingItems` gives it at every new game (the default party, the
  creation's) and puts its bring goal's item in the first character's grid; `questsOf` skips it, `checkQuests` allows
  it. Its award `quest_answer_call`. It stays current (its goal met: carried) until plan dukes-errand gives it its
  receiver.
* Not sold, not dropped: it has no value and no shop buys quest items (no sale price); the game has no dropping of
  items yet. No new test for it.
* Picture: `tools/textures/letters.py`, 64 x 128 (1 x 2 cells), the seal's rider pressed in red wax.
* Tests: unit (quests_test: the start, the text, the info box; tables_test: parseText, a missing text); scenario
  `tests/scenarios/solved/invitation-letter.txt` (the grid, the right-click).

## Play-test

* `bin/game --play tests/play/invitation-letter.txt`: Darius's grid holds a folded letter with a red seal; hold the
  right button on it: the duke's letter, its paragraphs readable.
* Awards page (the Awards tile): Current quests shows "Bring the duke's letter to his hall in Kernavė, north of
  Laumkiemis".
* A new game from the main menu (or the creation screen's party): the letter is there too.
