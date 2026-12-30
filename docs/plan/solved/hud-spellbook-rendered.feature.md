# HUD spellbook button: a book and a rune stone, rendered in 3D

Status: solved 2026-12-30 (play-tested by the user). Was: implemented 2026-12-30, waiting for the user's play-test. Was: draft 2026-12-30, size S, needs [spell-book-looks](spell-book-looks.feature.md), [rune-stone-looks](rune-stone-looks.feature.md) first.

## Idea

The user, 2026-12-30: the party bar's spellbook icon (`media/textures/ui/wood-iron/spellbook.png`) is to be rendered from a
3D model. "Possible option": a rune stone and a spell book, from the models of [spell-book-looks](spell-book-looks.feature.md)
and [rune-stone-looks](rune-stone-looks.feature.md), as spells come from both.

Today: a flat 64 x 64 drawing per skin (`spellbook()` and `iron_spellbook()` in `tools/textures/ui.py`), loaded unfiltered
by `PartyHud::load`, drawn by `PartyHud::spellbookButton` above the letter "C". The food and gold counts beside it are
already rendered (plan [hud-icons-rendered](hud-icons-rendered.feature.md)): the same way here.

## Plan

The points below are the agent's proposals, the book and stone pair aside.

* **Picture**: the book behind, standing a little turned, cover and spine to the viewer; the rune stone leaning on it in front, at
  a lower corner, about half the book's height, so that it hides neither the spine nor the cover's symbol. One compact, nearly square group.
* **Which book and stone**: rich ones that read well small: the master book (gilt corners, a clasp) and the master stone. Two
  different schools, their colours far apart and neither red (the button turns red while the spellbook is open): e.g. a blue water
  book and a green earth stone. The stone keeps its symbol and signs unaltered; signs too small to see at this size are fine.
* **Model**: a function `spellbook()` in `tools/blender/models/ui_icons.py` (`ICONS`) that calls the builders of
  `spell_books.py` and `rune_stones.py`; no copy of their geometry. `python3 tools/ui_icons.py spellbook` writes
  `media/textures/ui/icons/spellbook.png`, 128 x 128, with the icons' own light.
* **One picture for all skins**, as food and gold. Remove both `spellbook.png` of the skins, their two functions and table
  rows in `tools/textures/ui.py`, and the file from the skin's list in ui.md.
* **Game**: `PartyHud` takes it from `countIcons_` (food and gold, mipmapped; rename it), instead of
  `spellbookIcon_`. If nothing else then calls `ui::skinPicture` outside `ui_draw.cpp`, make it private there.
* **Size**: the icon is at most 6.8 canvas units wide, so about 48 px at 720p and 72 px at 1080p at UI scale 100 %. The button is
  taller than wide: if the pair is too small as a square, a taller picture (stone below, book above) may fill it better.
* Compare at the real size before finishing: shots at 720p and 1080p, UI scale 70, 100 and 130 %, on both skins, the button plain,
  hovered and open (red). If the pair is not told apart at 720p, simplify: a larger stone, a plainer cover. The book alone is the
  last resort: ask the user first.
* Show the user the picture before it is final.
* Docs: ui.md (skins, icons), where-is-x (the party bar's row).
* Not in it: the spellbook screen, its bookmarks, the books and stones of the inventory.

## Done (2026-12-30)

* As planned, with two choices of the agent: the stone is spirit's master stone (its gold sun on near-black reads best
  beside the blue water book; earth's brown symbol on the black stone was lost at 720p), and it stands a little larger
  (0.55 of its own size, about 0.6 of the book's height), out past the cover's lower right corner, so that it hides only
  the cover's corner, never the drop or the waves. Which book and stone: `SPELLBOOK` in `tools/ui_icons.py`.
* `spell_books.py` and `rune_stones.py` split `build` (a clear scene) from `book` and `stone` (added to the scene).
  `ui::skinPicture` and `ownSkinPicture` are private to `ui_draw.cpp` now.
* Tried: windows of 504 to 1404 pixels high (a scenario keeps the UI scale at 100 %, so 720p and 1080p at 70, 100 and
  130 % as their heights), skins wood-iron and birch, the button plain, hovered and open. At the smallest the stone is a
  dark round with a gold star, the book plain.

## Play-test

* `tests/play/hud-spellbook-rendered.txt`: the party bar: the button shows a book and a rune stone, both recognized at your usual
  window size, in one style with the food and gold icons.
* Press C: the button turns red, the icon still stands out. Close it, hover the button: the same.
* `--ui-skin birch`: the same picture, it fits that skin too.
