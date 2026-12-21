# Credits page in the main menu

Status: draft 2026-12-18, size S, needs [main-menu](solved/main-menu.feature.md) first.

## Idea

Split from main-menu (the user, 2026-12-18): the menu ships with Credits greyed out; this plan turns it on.

Port what fits from dungeon-crawl (read-only, say which plan): `credits-second-section` (its `docs/plan/solved/`).

## Plan

* Credits in the main menu enabled (at the title and in the game).
* A scrolling page in the shared look (`ui_draw.h`, [ui.md](../ui.md)); Escape, Enter or a click goes back to the
  menu.
* Read from a text file (`content/credits.txt`) so the plans that add assets add their lines: the team, "inspired by
  Might and Magic" (design.md's Pillars, the only mention), the tools and their licences (MPFB2 and the MakeHuman CC0
  asset packs, Blender, SDL, fonts, sounds). Fill it now from what ships (grep the licences in `media/`, docs). The
  CC-BY assets in the portraits need their authors (docs/modeling.md, MPFB: "credits owed"; plan mpfb-hair: hair by
  Elvaerwyn).
* It ends with the notice (the user, 2026-12-17; game-lore.md): all names and the story are fictional, any likeness
  to real people or events a coincidence.
* Unit test: the credits file parses (sections, lines), a missing file shows a line, no crash.

## Play-test

* `bin/game`: Credits; the page scrolls to the fictional-names notice; Escape goes back to the menu.
