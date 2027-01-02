# Notes: the quest log, the mixes that worked, the trainers met

Status: solved 2027-01-02 (play-tested by the user). Was: implemented 2027-01-02, waiting for the user's play-test. Was: draft 2026-12-30, size M, needs nothing first.

## Idea

The user, 2026-12-30: the party keeps notes, in three sections: the quest log, the potion mixes that worked, the skill
trainers met ("Ieva teaches expert Earth magic in south-east Kernavė"). Only a party with a member who knows letters can
read them. The quests leave the Awards page for the notes, so without letters the party does not see which quests it has
accepted or completed.

Decided with the user (2026-12-30):

* **Without letters** everything is still recorded, only hidden, as the map does with what was seen (`readsMaps`,
  `world/explored.h`). Once somebody learns letters, the notes show the past too.
* **Trainers**: ranks only (`trains SKILL RANK`: expert, master, grandmaster). No `learn`, no knowledge, no guild memberships, no
  training halls.
* **A trainer is noted** when the party talks to them and they understand each other: every rank they teach, also those no
  member can learn.
* **Mixes**: the ones that worked, by anyone in the party. Explosions are not noted: the grandmaster's memory of failures stays with
  [alchemy-grandmaster](../items.alchemy-grandmaster.feature.draft.opus.md).

The rest below is the agent's choice, open to change.

## Plan

### Who reads them

* `readsNotes(party)`: a conscious member knows `letters` (`knows(party, "letters")`), as `readsMaps`. All unconscious but the
  one without letters: closed until somebody wakes up.
* Without it N opens nothing; the message line: "Nobody here can read or write."
* A quest given, met or done still says so once on the message line, and the giver's tile still shows: only the record is hidden.

### The screen

* Key N in `KEY_BINDINGS` (free in the exploration; `link_screens.cpp` uses N only inside its own question), a new
  `Action::Notes`, and a button beside the spellbook's in the party bar. N or Escape closes. The world stands still.
* One for the whole party, not a page of a character. Three tabs: Quests, Potions, Trainers; it opens on the last one used.
  Look: [ui.md](../../ui.md). Long lines wrap, a long list scrolls with the wheel, as on the Awards page (`AwardSplit`, `awardsPage`):
  move that code to be shared, no second copy.
* Layout and lines GL-free in `src/rules/notes_screen.*`, drawn by `src/game/notes_view.*`.

### Quests

* "Current quests": what the Awards page has on top today: `questLogLine`, the followers' line (`followersText`), the bounties taken
  (`bountyLog`). A right-click: the offer, as now.
* "Completed quests": the quest awards the party holds, in the order earned, a right-click its info; last the sum of the bounties
  collected. Story turns (`turns.tsv`) also stand in `Party::quests` as done: they never show.
* **The Awards page** loses "Current quests" and its Quests group. Knowledge, Guilds, Promotions (the path too) stay. The quest rows of
  `awards.tsv` and `Character::awards` stay as they are, so old saves need nothing.

### Potions

* A line per mix: "Essence of health + White potion = Potion of healing", under a heading per rank of the row in `alchemy.tsv` (the
  basic colours first), in the table's order. The names from the item tables.
* Noted where `brew` ends in `BrewOutcome::Brewed`, once per row, whichever way round it was mixed. Reagents in a bottle too: each
  reagent is a row of its own.
* Saved by the two input ids, not by a row number.

### Trainers

* A line per person and skill, grouped by skill in `skills.tsv`'s order: "Visvaldas: expert, grandmaster Earth magic, in
  northern Medvėgalis". A rank only one path is taught says so: "master (Pagan path)" (`lessonPath`).
* Noted when a talk opens with `TalkAccess::Open` and the talk file has `ranks`. Foreign and "Members only." note nothing.
* **Where**: the region's title and the part of the town, worked out from the map, no text by hand: the way from the town's middle (the
  median x and z of the region's doors, so a far house does not move it) to the person's door, or to a walker's place. Within
  a quarter of the town's reach: "in the middle of Kernavė"; else one of eight: "in south-east Kernavė"; far out (over twice the
  reach): "south-east of Kernavė". The reach: the median distance of the doors. Look at what it says for every
  trainer before fixing the numbers. A place with too few doors for that: the title alone.
* The region and the part are saved with the note, for the other maps are not loaded when it is read. A trainer talked to again
  elsewhere: the newer place replaces the older.

### Saves

* `Party::notes`: the mixes, the trainers (npc id, region, part). New tags `note-mix` and `note-trainer`; missing in an older save: empty, no
  warning. An id no longer in the tables is dropped with a warning, as `quest` does. A fixture only if the format version moves
  ([development.md](../../development.md#save-games)).
* An old save shows its quests at once (they are saved already); mixes and trainers fill up from then on.

### Tests and docs

* `tests/unit/notes_test.cpp`: hidden without letters, all there once learned, hidden while the only reader is unconscious; the
  three sections' lines; a turn is not listed; a mix noted once, an explosion never; a foreign and a barred trainer not noted; the parts
  of the town; the save round trip and an old save.
* Tests that read the quests off the Awards page move to the notes: `awards`, `bounties`, `quests`, `hirelings`, `dukes_errand`,
  `bandit_lair`, `saturn_signs`, `path_choice` (those of them that do).
* Every place that says "Awards page" for quests: `grep -rn 'Awards page' src docs content`, among them design/quests.md, design/screens.md,
  design/skills.md (what letters are good for), `awards.tsv` ("Letters": add that they keep the notes), quests.tsv's header, glossary.md,
  where-is-x.md. A new glossary row: notes.
* A scenario with a shot of each tab. Play scripts: `tests/play/party-notes.txt` (a party with letters, a quest given and one done, reagents
  and bottles, beside a rank trainer) and `party-notes.no-letters.txt` (the same with nobody who knows letters, beside Anselm in
  Laumkiemis, with gold to learn them).

## Play-test

* N: the notes; Quests shows the given quest and the done one. The Awards page (A in the inventory) has no quests any more.
* Mix a reagent into a bottle: a line under Potions. Let one explode: no line.
* Talk to the trainer: a line under Trainers with the rank and the part of the town.
* The no-letters start: N only says that nobody can read or write. Learn letters from Anselm: N shows everything, also what
  happened before.
