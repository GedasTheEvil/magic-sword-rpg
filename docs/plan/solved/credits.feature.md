# Credits page in the main menu

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-18, size S, needs [main-menu](main-menu.feature.md) first.

## Idea

Split from main-menu (the user, 2026-12-18): the menu ships with Credits greyed out; this plan turns it on.

Port what fits from dungeon-crawl (read-only, say which plan): `credits-second-section` (its `docs/plan/solved/`).

## Plan

* Credits in the main menu enabled (at the title and in the game).
* A scrolling page in the shared look (`ui_draw.h`, [ui.md](../../ui.md)); Escape, Enter or a click goes back to the
  menu.
* Read from a text file (`content/credits.txt`) so the plans that add assets add their lines: the team, "inspired by
  Might and Magic" (design.md's Pillars, the only mention), the tools and their licences (MPFB2 and the MakeHuman CC0
  asset packs, Blender, SDL, fonts, sounds). Fill it now from what ships (grep the licences in `media/`, docs). The
  CC-BY assets in the portraits need their authors (docs/modeling.md, MPFB: "credits owed"; plan mpfb-hair: hair by
  Elvaerwyn).
* It ends with the notice (the user, 2026-12-17; game-lore.md): all names and the story are fictional, any likeness
  to real people or events a coincidence.
* Unit test: the credits file parses (sections, lines), a missing file shows a line, no crash.

## Choices made at implementation

* No auto-scroll: Up, Down or the wheel scroll, `^` / `v` mark more; a Back tile, and a click anywhere goes back.
* Ported from dungeon-crawl `credits-second-section`: the file's format (`# Heading`, `a | b | c`, `//`).
* Fonts listed: every font sheet and file that ships with a licence or author file beside it (`media/fonts/`,
  `media/textures/fonts/`); Parchment MF has no licence, so none is named. `impact.png` has no evidence of its source
  or licence: not listed.
* SDL and Blender named without a licence: the repo states none.

## Play-test

* `bin/game --play tests/play/credits.txt` (the main menu; or `bin/game`): Credits; the page scrolls to the fictional-names notice; Escape goes back to the menu.
