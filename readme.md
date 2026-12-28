# Magic Sword RPG

A first-person party RPG in an almost medieval Baltic land of forests, villages and old gods: four adventurers, the
wilds above, dungeons below, combat in real time or turn by turn.

Inspired by Might and Magic 6, 7 and 8: a tribute to a favourite series, not a continuation and not a copy. Our own
world and story.

Work in progress: a main menu and party creation, the first village and its region, towns, talk, quests, shops,
spells, training and save games ([design.md](docs/design.md) for where it is going, [release-notes.md](docs/release-notes.md)
for what each version brought).

## Play

Build it on Linux ([development.md](docs/development.md)), then run `./Play`. Keys (the full list and why:
[design/movement.md](docs/design/movement.md)):

- W S or the up and down arrows walk, A D strafe, the left and right arrows turn, Shift runs, X jumps.
- Page Up and Page Down look up and down, End looks ahead, Tab switches free look (the mouse turns the view) and the
  pointer mode.
- Space or F uses a door, talks or takes an item; Q attacks (or a click on a monster; a click on a corpse loots it).
- Z casts the quick spell, C opens the spellbook, I the character screen, M the map, R rests.
- Enter switches the turn mode, B passes a character's turn, 1 to 4 select a character.
- The right mouse button held shows what is under the pointer.
- F5 quick saves, F9 quick loads, Escape opens the menu.

## Development

Build, tools, assets: [docs/development.md](docs/development.md). Design: [docs/design.md](docs/design.md). Tests:
[docs/testing.md](docs/testing.md). Models: [docs/modeling.md](docs/modeling.md). Terms:
[docs/glossary.md](docs/glossary.md). Planned and done work: [docs/plans.md](docs/plans.md).

The engine, tools and models started as a fork of the author's dungeon-crawl game.
