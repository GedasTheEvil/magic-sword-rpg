// Lithuanian letters (plan lithuanian-letters): the UTF-8 decoder, a letter's glyph, and its width in the game's font.
#include "../../external/doctest/doctest.h"
#include "../../src/render/font.h"
#include "../../src/render/glyphs.h"
#include "../../src/render/ui_draw.h"
#include <string>
#include <vector>

namespace {
// Every glyph of a UTF-8 text, as the font loops read it.
std::vector<int> glyphsOf(const char* text) {
	std::vector<int> glyphs;
	for (const char* c = text; *c != '\0';) {
		const Decoded next = decodeUtf8(c);
		c += next.length;
		glyphs.push_back(glyphOf(next.codePoint));
	}
	return glyphs;
}
} // namespace

TEST_CASE("lithuanian-letters: decodeUtf8 reads one code point a step") {
	static_assert(decodeUtf8("A").codePoint == 'A' && decodeUtf8("A").length == 1);
	static_assert(decodeUtf8("\xC4\x97").codePoint == 0x117 && decodeUtf8("\xC4\x97").length == 2); // ė
	static_assert(decodeUtf8("\xE2\x80\x94").codePoint == 0x2014 && decodeUtf8("\xE2\x80\x94").length == 3);
	static_assert(decodeUtf8("\xF0\x9F\x98\x80").codePoint == 0x1F600 && decodeUtf8("\xF0\x9F\x98\x80").length == 4);
	CHECK(decodeUtf8("").length == 1);
	CHECK(decodeUtf8("").codePoint == 0);
}

TEST_CASE("lithuanian-letters: a malformed byte is one unknown character, the text goes on") {
	CHECK(decodeUtf8("\x97z").codePoint == 0xFFFD); // a stray continuation byte
	CHECK(decodeUtf8("\x97z").length == 1);
	CHECK(decodeUtf8("\xC4").length == 1); // cut short by the end
	CHECK(decodeUtf8("\xC4z").length == 1); // cut short by a letter
	CHECK(decodeUtf8("\xC0\x80").length == 1); // overlong
	CHECK(decodeUtf8("\xED\xA0\x80").length == 1); // a surrogate
	CHECK(decodeUtf8("\xFF").codePoint == 0xFFFD);
	CHECK(
		glyphsOf(
			"a\xC4"
			"b"
		)
			.size() == 3
	);
}

TEST_CASE("lithuanian-letters: glyphOf never skips a Lithuanian letter") {
	for (const char* text : {"Rimgail\xC4\x97", "karčema", "ĄČĘĖĮŠŲŪŽ", "ąčęėįšųūž", "Laumežeris"}) {
		const std::vector<int> glyphs = glyphsOf(text);
		CHECK_FALSE(glyphs.empty());
		for (const int glyph : glyphs) {
			CHECK(glyph >= 0);
			CHECK(glyph < FONT_GLYPHS);
		}
	}
	CHECK(glyphsOf("Rimgailė").size() == 8); // a letter is one glyph, not two bytes
	CHECK(glyphsOf("ĄČĘĖĮŠŲŪŽ").size() == 9);
	for (int glyph = PAD_END; glyph < FONT_GLYPHS; glyph++)
		CHECK(glyphOf(glyphCodePoint(glyph)) == glyph);
}

TEST_CASE("lithuanian-letters: other non-ASCII is approximated or a '?', never skipped") {
	CHECK(glyphOf(0xE9) == 'e' - ' '); // é
	CHECK(glyphOf(0xDC) == 'U' - ' '); // Ü
	CHECK(glyphOf(0x2014) == '-' - ' '); // em dash
	CHECK(glyphOf(0x4E2D) == '?' - ' ');
	CHECK(glyphOf(0xFFFD) == '?' - ' ');
	CHECK(glyphOf('\n') == -1); // a control character still draws nothing
	CHECK(glyphOf(3) == ASCII_GLYPHS + 2); // the pad symbols stay the control bytes 1-8
}

TEST_CASE("lithuanian-letters: a Lithuanian letter has a width in the game's font") {
	Font font;
	font.LoadTrueType(ui::DEJAVU_FONT, 12.f, 0.f);
	CHECK(font.TextWidth("\xC4\x97") > 0.f); // ė
	CHECK(font.TextWidth("Rimgailė") > font.TextWidth("Rimgail"));
	CHECK(font.TextWidth("ąčęėįšųūž") > 0.f);
	CHECK(font.TextWidth("\xE2\x80\x94") == doctest::Approx(font.TextWidth("-")));
}
