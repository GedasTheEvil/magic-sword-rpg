# Lithuanian letters are skipped in game texts

Status: draft 2026-12-15, size M, needs nothing first.

The content is UTF-8 (`content/tables/npcs.tsv`, `content/talk/*.txt`, `content/tables/buildings.tsv`,
`content/maps/pagirys/region.map`: "Rimgailė", "karčema", "Laumežeris"), but the fonts read text byte by byte:
`glyphOf(unsigned char)` in `src/render/glyphs.h` knows printable ASCII and the pad symbols only, and returns -1
(no ink, no advance) for every other byte. Each Lithuanian letter is two UTF-8 bytes, both dropped: "Rimgailė" draws
as "Rimgail".

## Repro

1. `bin/game`, walk into the village, talk to Rimgailė (tavern), or hover a villager.
2. Her name and text show "Rimgail", "karema", "Laumeeris".

## Expected

Every Lithuanian letter, small and capital (ą č ę ė į š ų ū ž, Ą Č Ę Ė Į Š Ų Ū Ž), drawn: as itself where the font
has it, else as its closest Latin letter (a c e e i s u u z), never skipped.

## Actual

The letter is skipped, with no gap: the word loses it.

## Fix

* Decode UTF-8 in the three loops of `src/render/font.cpp` (lines that call `glyphOf`: draw, width, wrap/measure):
  one code point per step, a malformed byte read as one unknown character. Keep one decoder in `glyphs.h` (pure,
  `constexpr`, unit-tested), not one per loop. The pad symbols stay the control bytes 1-8.
* Glyphs: add the 18 Lithuanian letters after the pad symbols (`FONT_GLYPHS` grows; `glyphCodePoint` gives their
  code points). The TrueType faces (DejaVu, `truetype.cpp`) bake them from the face: DejaVu has them.
* The sheet font (`parchment.png`, 10 x 10 cells, all used) has no room: for it, a Lithuanian glyph draws as the
  sheet cell of its Latin letter (`sheetCell`), same advance. Growing the sheet (`tools/textures/font_sheet.py`) is
  the implementer's choice, not needed.
* Any other non-ASCII code point (a stray "—", "é"): its Latin approximation where a table has it, else `?`, never
  skipped. A `—` (em dash) as `-`.
* Text input (character names, if typed through SDL text events) keeps working; letters it accepts may stay ASCII.

## Fixed when

* A test that names the plan fails before the fix and passes after it: unit tests (`tests/unit/`) for the decoder
  and `glyphOf` on "Rimgailė" / "ĄČĘĖĮŠŲŪŽ" (no -1), and for a text's width: "ė" wider than nothing.
* A scenario shot of Rimgailė's talk screen shows the letters, with DejaVu and with the parchment body font.

## Play-test

* `bin/game --play tests/play/lithuanian-letters.txt`: talk to Rimgailė; her name reads "Rimgailė", her text
  "karčema", with the dot and the caron.
* Switch the body font to parchment (options): the same words read "Rimgaile", "karcema", no letter missing.
