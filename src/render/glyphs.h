#ifndef GLYPHS_H
#define GLYPHS_H

#include "../core/utf8.h"
#include <array>
#include <cstddef>
#include <string_view>

// The characters the fonts draw: printable ASCII from ' ' as glyphs 0-94, then the gamepad's symbols (plan
// sdl3-gamepad) as 95-102, written as the control characters 1-8 (PadGlyph in bindings.h): the PlayStation face
// buttons' cross, circle, square and triangle, then the d-pad's arrows up, down, left and right. A sheet (10 x 10
// cells) holds the symbols in its cells 95-99 (tools/textures/font_sheet.py), the up arrow in 99 and the other arrows
// as it turned (sheetCell); a TrueType font has them at their Unicode code points. Then (plan lithuanian-letters) the
// 18 Lithuanian letters as glyphs 103-120: the small ones, then the capitals. The sheets stop at the pad symbols (a
// glyph past their cells draws nothing, SHEET_GLYPHS_DRAWN); only a TrueType font draws the letters.
constexpr int ASCII_GLYPHS = 95;
constexpr std::array<unsigned long, 8> PAD_CODE_POINTS = {
	0x2715, // cross
	0x25CB, // circle
	0x25A1, // square
	0x25B3, // triangle
	0x25B2, // the d-pad's arrows, filled
	0x25BC,
	0x25C0,
	0x25B6,
};
constexpr int PAD_END = ASCII_GLYPHS + static_cast<int>(PAD_CODE_POINTS.size());
constexpr int FONT_GLYPHS = PAD_END + static_cast<int>(LETTER_CODE_POINTS.size());
constexpr int SHEET_GLYPHS_DRAWN = PAD_END; // a sheet font's glyphs: the ASCII and the pad symbols

constexpr int SHEET_CELLS = 100;
constexpr int ARROW_CELL = 99;

// Where a glyph sits in a sheet: its cell, and the quarter turns (counter-clockwise) it is drawn turned by.
struct SheetCell {
	int cell;
	int quarterTurns;
};
[[nodiscard]] constexpr SheetCell sheetCell(int glyph) {
	if (glyph < ARROW_CELL)
		return {glyph, 0};
	constexpr std::array<int, 4> TURNS = {0, 2, 1, 3}; // up as drawn, down, left, right
	return {ARROW_CELL, TURNS[static_cast<unsigned long>(glyph - ARROW_CELL)]};
}

// The PlayStation face buttons' own colours (plan sdl3-gamepad), drawn so in a text's colour pass (ui::text): the
// cross blue, the circle red, the square pink, the triangle green. Null for any other glyph.
constexpr std::array<std::array<float, 3>, 4> PAD_GLYPH_TINTS = {{
	{0.45f, 0.62f, 1.f}, // cross
	{1.f, 0.32f, 0.30f}, // circle
	{1.f, 0.52f, 0.80f}, // square
	{0.30f, 0.88f, 0.62f}, // triangle
}};
[[nodiscard]] constexpr const std::array<float, 3>* padGlyphTint(int glyph) {
	const int at = glyph - ASCII_GLYPHS;
	return at >= 0 && at < static_cast<int>(PAD_GLYPH_TINTS.size()) ? &PAD_GLYPH_TINTS[static_cast<unsigned long>(at)]
																	: nullptr;
}

// Latin-1's letters from U+00C0 on as plain ASCII (the approximation of a letter the fonts have no glyph for).
constexpr std::string_view LATIN1_PLAIN = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";

// A code point's glyph (plan lithuanian-letters): printable ASCII, a pad symbol (the control characters 1-8), a
// Lithuanian letter, else its Latin approximation (an accented letter without its mark, a dash as '-', a curly quote
// as a straight one) or '?'. -1 only for a control character, which draws nothing (a line break, a tab).
[[nodiscard]] constexpr int glyphOf(unsigned long c) {
	if (c >= ' ' && c < 127)
		return static_cast<int>(c) - ' ';
	if (c >= 1 && c <= PAD_CODE_POINTS.size()) // never a line break: 9 and 10 are past them
		return ASCII_GLYPHS + static_cast<int>(c) - 1;
	if (c < ' ' || c == 127)
		return -1;
	for (size_t i = 0; i < LETTER_CODE_POINTS.size(); i++)
		if (LETTER_CODE_POINTS[i] == c)
			return PAD_END + static_cast<int>(i);
	if (c >= 0xC0 && c <= 0xFF)
		return LATIN1_PLAIN[c - 0xC0] - ' ';
	if (c == 0x2013 || c == 0x2014 || c == 0x2212)
		return '-' - ' ';
	if (c == 0x2018 || c == 0x2019)
		return '\'' - ' ';
	if (c == 0x201C || c == 0x201D)
		return '"' - ' ';
	return '?' - ' ';
}

// A glyph's Unicode code point.
[[nodiscard]] constexpr unsigned long glyphCodePoint(int glyph) {
	if (glyph < ASCII_GLYPHS)
		return static_cast<unsigned long>(glyph) + ' ';
	return glyph < PAD_END ? PAD_CODE_POINTS[static_cast<unsigned long>(glyph - ASCII_GLYPHS)]
						   : LETTER_CODE_POINTS[static_cast<unsigned long>(glyph - PAD_END)];
}

#endif
