# The spellbook button twice as wide

Status: solved 2027-01-02 (play-tested by the user). Was: implemented 2026-12-31, waiting for the user's play-test. Was: draft 2026-12-31, size S, needs nothing first.

## Idea

The user, 2026-12-31: make the magic button (the party bar's spellbook button) 2 times wider.

## Plan

* `BUTTON_W` 8 -> 16 in `src/core/ui_layout.cpp` (height stays `SLOT_H`). `GROUP_W` follows: 125.5 -> 133.5.
* Trap: at 16:9 the wider centred group leaves 23.6 left of the portraits, the hired help needs 24.5
  (`HIRED_COLUMNS` 2), so `hiredAbove` flips and `ui_layout_test.cpp` fails at 1280x720. Fix in `partyBar`: when the
  window has the room, move the group right just enough for the two hired columns; else centred as now. Keep the test.
* At 4:3 the bar shrinks by about 0.1 %: fine.
* The picture (`PartyHud::spellbookButton`) is square, its side the smaller of 85 % of the width and 60 % of the height:
  it grows from 6.8 to 9.9 and stays centred. Look at a shot; if it seems lost in the tile, raise the height share, the
  "C" stays readable under it. The icon is 128 x 128, enough.
* The click and the hover use `layout.spellbook`: nothing to change.
* Unit test: the button's width is twice what it was (16 at scale 1), nothing overlaps, at each aspect ratio and UI scale.
* Update the comment on the bar in `ui_layout.h` ("kept together and centred").

## Play-test

* The spellbook button is twice as wide, the book and stone larger in it; a click on either half opens the spellbook.
* With a hired helper at 16:9: the portrait still stands in the bar, left of the party.
