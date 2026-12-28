# design.md split into docs/design/, and the outdated lines found on the way

Status: solved 2026-12-28. Was: draft 2026-12-28, size M, needs nothing first.

## Idea

The user, 2026-12-28: check the docs and the readme for outdated text and for files that grew too large; where one file can become two or more, move
them to a subfolder.

## Why

Sizes on 2026-12-28 (thousand bytes): design.md 207, glossary.md 104, where-is-x.md 85, modeling.md 46, testing.md 38, development.md 35, game-lore.md 31.

* **design.md is the one to split**: 2134 lines, 21 chapters, five of them over 15. "Party" is 32 and has one subheading in 336 lines, so an
  agent that wants the path or the conditions finds no anchor and reads by line numbers. In the last 150 transcripts agents
  opened it 390 times, about 3.5 million characters, the most of all docs.
* **Not glossary.md and where-is-x.md**: tables, read by `grep` and `tools/where.py`, never whole. They merge by union; splitting them only adds a question
  of which file.
* **Not modeling.md, testing.md, development.md, game-lore.md**: each is one subject with headings. Look again when one passes about 60.
* **Not remodeling.md, release-notes.md, skills-audit.md**: history, written by a tool, or a dated audit.

## The files

`docs/design.md` stays as the way in: the intro, Pillars, Art, Open questions, and one row per file. Sizes are estimates.

| New file in `docs/design/` | From design.md | Size |
|---|---|---|
| `setting.md` | Setting, Looks of the peoples, Buildings of the peoples | 15 |
| `places.md` | First map; from Maps: Plots and stages, Vilkakalnis | 6 |
| `party.md` | from Party: four characters, classes, the path, attributes, training halls, conditions, inventory | 15 |
| `skills.md` | from Party: skills, who teaches which rank, what the ranks do, knowledge, magic guilds | 19 |
| `people.md` | People; Hired help from Party | 12 |
| `combat.md` | Combat | 15 |
| `magic.md` | Magic | 16 |
| `alchemy.md` | Alchemy | 12 |
| `movement.md` | Movement | 4 |
| `screens.md` | UI (not `ui.md`: docs/ui.md is another file) | 10 |
| `maps.md` | World; Maps: files, header, regions, indoor maps, looks, movers, chests, traps, spell marks, the body, checks, tools | 20 |
| `travel.md` | from Maps: links and their details, church and temple, bathhouse, walking and the coach, schedules, locked ways | 7 |
| `items.md` | Items | 9 |
| `trade.md` | Trade | 6 |
| `monsters.md` | Monsters | 16 |
| `quests.md` | Quests, Reputation | 11 |
| `time.md` | Time, Reset | 10 |

The bold leads of Party and Maps (`**Conditions**`, `**Locked ways**`) become `##` headings, so each has an anchor.

## Plan

1. **Alone on `main`**: no open lane while it runs (`tools/lane.sh list`), or every one of them conflicts. One commit that only moves text, a second one that
   changes it, so that `git blame -C` and a reader can follow.
2. **Move** by a one-off script (not kept) that cuts by heading and bold lead, then rewrites the links: 53 inside design.md (`#party`), the ones to
   `plan/...` and `game-lore.md` (one folder deeper now). Every line of the old file is in exactly one new file: check it by comparing the sorted lines.
3. **Old chapter names stay findable.** design.md keeps each old `##` and the `###` that are linked to (Hired help, Looks and Buildings of the peoples)
   as a heading with one line: the new file. So the 182 files in `src/`, `tools/`, `tests/` and `content/` that say "design.md, Party" and the 157 old plans
   that link here still lead somewhere. Do not touch them; shorten one to `design/party.md` when its file is changed anyway.
4. **Rewrite the direct links** (about 40 with an anchor) in AGENTS.md, readme.md, docs/*.md and the open drafts to the new files.
5. **Tools**:
   * `tools/docs_check.py`: `default_docs` lists `docs/*.md` only; add `docs/design/*.md`, or the anchors and names in them are no longer checked. A test.
   * New check there: a doc over 60 000 bytes fails, but for a list of exceptions (glossary, where-is-x, release-notes). A test.
   * `tools/hooks/doc_hints.py`: `content/maps/` points to `docs/design/maps.md`. A test.
   * `tools/plan.py move`: rewrites the links to a plan in `docs/design/` too (it walks the tree; prove it with a test).
   * `.gitattributes`: nothing; design files are merged by a person.
6. **AGENTS.md**: "The game" says that design.md is the index and to read only the file one needs; "Quests" and "Maps" link the new files.
   docs/where-is-x.md and docs/development.md: the rows that name design.md.

## Outdated text, to fix in the second commit

Checked against the tree on 2026-12-28:

| Where | Says | Is |
|---|---|---|
| design.md, First map | the bat cave, trade, foraging, people and quests "are drafts" | all solved |
| design.md, Combat | "Monster magic: its own later plan" | plan monster-spells is solved |
| design.md, Maps, Check details | "no map places items yet" | `item` lines and chests on several maps; see whether mapcheck should now check a key behind its own door |
| design.md, Party, Magic guilds (Medvėgalis) | the sanctuary has no services yet, teaching "later" | Almantas and Austėja teach there; healing and donations are still missing |
| design.md, Open questions | 1 (magic) and 4 (alchemy) are mostly answered | move the answers into Magic and Alchemy, leave only what is open |
| plans.md, Model tag | "Opus 5.5", "Sonnet 5.5" | name the models without a number, or the current ones (the user's choice) |
| `tools/docs_check.py` | docstring and code for `docs/manual/`, `docs/levels.md`, `tools/editor/`, `tests/unit/docs_test.cpp` | none exists here (from dungeon-crawl). glossary.md is skipped because docs_test.cpp checks it, so **nobody checks its Code column**: check it in docs_check.py, drop the rest |
| `tools/hooks/doc_hints.py` | the rule for `docs/ui.md` matches `src/ui/` | no such folder, so the hint never comes: match the screens in `src/render/ui*` and `src/game/*screen*`, `*_page*` |

The readme is right and short; only "the first village and its region, towns" becomes "six main regions and
multiple dungeons" (the user, 2026-12-28: no exact count of what is still being built, it is outdated very fast). The same for the text moved here: drop such counts where they
say nothing more. This list is from a search for
words such as "later" and "yet", not from reading every line: read each file once while it is moved, and add what turns up.

## Check

* `make check`; the line comparison of step 2; no link to a chapter that is only a signpost now from AGENTS.md, docs/ or an open draft.
* `make tidy` has nothing to do: no C++ changes.

## Built (2026-12-28)

* Two more files' worth moved than planned: who lives and trades in Ritterburg, Medvėgalis and Belozersk went to `places.md`, out of the looks and the
  magic guilds. "The body" stands in `maps.md`. Weather, sounds and music have headings in `time.md`.
* `docs_check.py` reads all of glossary.md now, not only its Code column: nothing was wrong in it.
* Also outdated, found on reading: the music of Vilkakalnis and the mine, "nothing frightens yet", "reading is not checked yet", hiring "not yet",
  Kernavė's scrolls, the number of building pictures and of doll figures, the mapcheck rule of a key behind its own door (it does not exist: no shipped
  map locks a door).
* plans.md names the models without a number.
