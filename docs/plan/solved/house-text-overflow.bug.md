# A long talk text runs out of its box over the tiles in houses

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-22, size S, needs nothing first.

The user, 2026-12-22: text overlaps in houses, Anselm's for example; "the text should scroll, and perhaps the font can
be smaller". Their screenshot (local, not tracked): `docs/plan/screenshots/anselm-text-overlap.png`.

## Repro

1. A party that knows none of Baltic, Germanic, Letters and Latin (`forget`) enters Brother Anselm's house on the
   river road (start from `tests/scenarios/solved/languages-missionary.txt`: `map pagirys`, `at 284 112`, `face 90`).
2. Read his greeting.

## Expected

The text stays inside its field; what does not fit is reached by scrolling.

## Actual

The greeting and its four "I can teach you ..." lines run over the field's bottom edge: "Letters" sits on the rim,
"Latin" is drawn over the topic tiles. Any person with a long text or many `teaches` lines can do the same.

## Cause

`textLines` (`src/game/link_screens.cpp`) draws every wrapped line downwards (4.6 a line, 2 more after a paragraph) and
never looks at the field's bottom. `drawPeople` uses it for the greeting, a topic's answer and an empty building's text,
in the building screen and in the walker's talk box (`Kind::Talk`).

## Fix

* **Smaller font**: the talk text in `small_` instead of `body_`, about 3.6 a line (as `MONSTER_INFO_LINE`), the
  paragraph gap smaller to match. The name heading stays. This alone does not fit Anselm's text with today's gap, and
  longer texts will come: the scroll is needed too. Look at a shot: if `small_` reads badly, keep `body_` and only scroll.
* **Scroll**: only whole lines that fit between the heading and the field's bottom padding are drawn. The wheel over the
  text field moves by a line, clamped at both ends; over the tiles it still turns their pages (plan talk-tiles-fit). The
  heading does not scroll. A `^` / `v` mark at the field's right edge when there is more, as on the Awards page
  (`src/game/character_view.cpp`); the lines wrap clear of it.
* The scroll goes back to the top when the text changes (another person, a topic, a new talk).
* Which lines show (line count, room, scroll: the first line, how many, more above or below) is a GL-free function in
  `src/core/dialog_layout.*`, so a unit test can check it.
* A scenario field for the first line shown (such as `talk_scroll`), beside `talk_page` in
  [testing.md](../../testing.md#scenario-tests).
* Not in this plan: the shop page and the travel prompt (`drawPrompt` has its own text).

## Fixed when

* A unit test that names the plan: no line shown lies below the field, for a short text, one that just fits and a long
  one, in both layouts (`buildingLayout`, `talkBoxLayout`); the scroll clamps, and its last position shows the last line.
* A scenario in Anselm's house: the wheel over the text changes the scroll, over the tiles it does not, a topic resets
  it. Its shots show no text on the rim or the tiles, at the top and at the end of the scroll.

## Play-test

* Enter Anselm's house: the text stays in its field, a mark shows when there is more.
* Turn the wheel over the text: it scrolls to the Latin line and stops there.
* Click a topic: its text starts at the top. The wheel over the tiles still turns their pages.
* The font: easy to read?
