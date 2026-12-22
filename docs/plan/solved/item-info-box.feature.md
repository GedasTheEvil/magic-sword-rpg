# Classic item info box: picture left, gold title, Type, numbers, description, Value

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-21, size M, needs nothing first.

## Idea

The user, 2026-12-21: item info boxes (right-click on an item) get the classic MM look. Today `itemText`
(`rules/character_screen.cpp`) builds one plain list of lines that `ui::drawInfo` draws in a small narrow box (name in
ink, the rest dim). References, how the parts are placed (layout only, never their names, art or text):
[references/item-desciption-tooltip/](../references/item-desciption-tooltip) (MM8: artifact armour, belt, empty potion
bottle, quest cloak, reagent, ring).

What the references show:

* A wide box (about 2:1 up to 2.4:1), the skin's stone panel with a framed rim and corner studs.
* The title centred over the right column, gold italic (the item's name; an artifact's name for one).
* Left column: the item's picture, centred vertically in the box, its own size (scaled down only if too big).
* Right column, from the top: `Type: <kind>` ("Belt", "Ring", "Reagent", "Artifact Leather Armor"), then the number
  lines one each (`Armor: +36`, `Power: 50`, `Special: Accuracy +20`; a long special wraps in the right column),
  then the description in the smaller font, wrapped (an enchantment's line may lead it in brackets; a quest item's
  starts "Quest Item:").
* `Value: N` at the bottom left of the right column after a blank gap, always present (0 for a quest item); a red
  word right of it for a state ("Hardened" there; ours: "Broken", "Not identified", "Cursed" if those come).

## Plan

* A structured item info: `ItemInfoBox` (like `SpellInfoBox`, `rules/magic.h`) from a new `itemInfoBox(...)` in
  `rules/character_screen.*`: `name`, `type`, `lines` (number lines: damage, attack, armour, power, enchantment as
  "Special: ...", worn on, needs skill), `description`, `value`, `state` (red word, may be empty), plus the read text
  and refusal and the rune signs where `itemText` has them today. `itemText` stays only if another caller needs the
  flat string (the HUD's held item, the message line); else it goes.
* The type line: from the item's file and slot/skill: "Sword", "Dagger", "Bow", "Leather armour" (light/medium/heavy
  by skill and slot), "Shield", "Helm", "Cloak", "Belt", "Boots", "Gloves", "Ring", "Amulet", "Potion", "Reagent",
  "Book", "Letter", "Rune", "Key", "Quest item". A table column `type` overrides it per row where the derived name is
  wrong. An unidentified item keeps today's "Unknown <type>" name.
* Number lines keep today's rules and wording (British "Armour"); labels with a colon as the references
  (`Damage: 2d6`, `Attack: +2`, `Armour: +5`, `Power: 50`, `Special: Might +3`).
* Descriptions: a `description` column for every item file (or a text id under `content/texts/items/` for long ones;
  implementer's choice, one way for all), one to three sentences in the world's own voice (design.md: Baltic, our own
  names; nothing from MM). Write one for every shipped item. Books and letters keep their `text` (read below the
  description, as today, a blank line before each paragraph). Reagents end with how to use them ("drop it on an empty
  bottle" as alchemy-base works). Quest items start "Quest item:".
* The view: a new box drawn by the character screen (and wherever items show info: shops, the HUD's held item, chests),
  not the generic `drawInfo` list. Reuse `ui_draw.h` parts (panel, field, rim, `TITLE_GOLD` and the heading font as
  the spellbook's info box does: `SpellbookView::spellInfo` is the nearest model). Layout constants in `ui_layout.h`
  (`itemInfoLayout`), pinned by a unit test (fits the canvas, the picture column and text column do not overlap).
  Position: over the screen's middle like the references (MM8 centres it), not at the pointer; still shown only while
  the right button is held (`holdInfo`, plan right-click-info).
* Height grows with the text; width fixed. A big picture (a 2 x 4 armour) scales to fit the left column, aspect kept.
* Rune items: their signs row stays under the title (plan letters-runes), centred in the right column.
* Unit tests: `itemInfoBox` for a weapon, armour, ring with an enchantment, an unidentified item (no Special line, red
  "Not identified", today's identify hint), a reagent, a quest item (Value 0), a book a reader cannot read (the refusal);
  every item row has a description (a table test).
* Scenario `tests/scenarios/solved/item-info-box.txt` with a shot per kind; docs: ui.md (the item info box beside the monster
  and spell ones), design.md Items (the description column), glossary row "item info box", Where is X.

## As built

* One way for all descriptions: a `description` column in every item file, with an optional `type` column over the
  derived Type (`itemType`). `itemText` is gone: only the character's screen and a shop's page showed items (no HUD held
  item or chests yet); both draw `drawItemInfo` (`src/game/item_info_view.*`).
* The layout lies in `src/core/dialog_layout.h` (`ui::itemInfoLayout`), beside the monster info box's, not in
  `ui_layout.h`.
* Two widths: 84, and 112 for a text that makes the box tall (the duke's letter), with a narrower picture column. The
  box has its own fonts, smaller than the screens' (`ItemInfoFonts`; play-test round 1).
* On a field in a panel (ui.md: text never straight on a panel); the gold is the skin palette's `title`, darker on
  birch's linen. The name is upright: the game has no italic font.
* An unidentified item: `Value: ?` (its value stays hidden) and no description, both would tell what it is.
* "Worn on" names the part of the body: finger, back, waist. "Teaches: Fire Bolt" is a number line, only for a reader.
* Broken and unidentified: "Broken, not identified".
* A foldable item (plan foldable-items) shows its whole picture.

## Play-test

`bin/game --play tests/play/item-info-box.txt`

* Right-click hold on Darius's items: a wide box over the screen's middle, picture left, gold name on top, Type, the
  numbers, the description, Value at the bottom; release the button: the box goes.
* The first ring: "Not identified" in red, Value ?; the broken sword red with "Broken".
* The cloak: folded in the grid, whole in its box. The duke's letter: its whole text in a wider box.
* The prayer book: he cannot read it, the box says why. Eglė (4): the right-click identifies her ring, its box says
  "Special: Might +3".

## Play-test feedback

### Round 1 (2026-12-22)

- [x] the font is too big, the letter's box takes the whole inventory screen, use a smaller font
- [x] show the box only while the right button is held, never on hover (inconvenient)

Fixed 2026-12-22. The first: own fonts, the box about half its old area, the letter's about 57% of the screen above the
bar (it was nearly all of it). The second was a bug: in free look the right button's release was dropped, so after one
right-click on the character's screen opened from free look the box stayed on for whatever was hovered
(`Exploration::mouse`; scenario `item-info-box-free-look`).
