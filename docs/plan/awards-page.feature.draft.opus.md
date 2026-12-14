# Awards page on the character screen: quests done, promotions, knowledge

Status: draft 2026-12-14, size M, needs nothing first.

## Idea

From the user (2026-12-14): an Awards page as in all MM6-8 games: per character, a list of what it has done and
earned. Three kinds of rows:

* quests completed (plan [village-quests](village-quests.feature.draft.opus.md) gives the first ones);
* promotions (class tiers, [design.md](../design.md#party));
* knowledge: things a character knows that are not skills, bought for gold, no skill points (plan
  [knowledge](knowledge.feature.draft.opus.md): languages, reading, rune lore, cartography).

## Plan

* Data: `Character::awards`, a list of award ids in the order earned (an award table `content/tables/awards.tsv`: id,
  kind quest|promotion|knowledge, the text shown, the right-click text). A character's award is its own (MM's way):
  a quest done gives it to all four, a promotion to the one promoted. Knowledge is the party's (plan knowledge,
  party-wide): its rows show on every character's page, read from the party, not stored per character.
* Rules (GL-free, `rules/`): `grant(character, award)` (once; a second grant is nothing), `has(character, award)`.
  The quest and promotion code calls it once they exist; until then a play-script / scenario command
  `award CHAR ID` grants one, for tests.
* The page: an Awards button on the character screen (fifth tile, or MM7's place under the doll; layout in
  `character_screen.h`), key A while the screen is open. A field header (name, class, as Stats and Skills:
  `pageHeader`), then a scrolled list of rows grouped by kind (Knowledge first, Promotions, Quests; a heading each
  as the Skills page's, `inkDim`). A right-click on a row: its longer text. Empty: "No awards yet".
* Saved with the character once saves exist (AGENTS.md's save rule: a new tag).
* Unit tests: grant once, grouping and order, the page's rows and hit tests at the three aspect ratios.
* docs: design.md UI (the Awards page), ui.md, glossary ("award" row), where-is-x.

## Play-test

* `bin/game --play tests/play/awards-page.txt` (a script that grants a knowledge, a promotion and a quest award to
  one character), press I, then Awards: three groups, the rows; right-click one for its text. Another character:
  only its own awards.
