#ifndef UTF8_H
#define UTF8_H

#include <array>

// UTF-8 text (plan lithuanian-letters; the reader moved here for plan portrait-sex-name: the name field and names.tsv
// in the rules library read it as the fonts do, src/render/glyphs.h).

// The 18 Lithuanian letters the fonts draw (ą č ę ė į š ų ū ž, then the capitals), as code points.
constexpr std::array<unsigned long, 18> LETTER_CODE_POINTS = {
	0x105,
	0x10D,
	0x119,
	0x117,
	0x12F,
	0x161,
	0x173,
	0x16B,
	0x17E, // ą č ę ė į š ų ū ž
	0x104,
	0x10C,
	0x118,
	0x116,
	0x12E,
	0x160,
	0x172,
	0x16A,
	0x17D, // Ą Č Ę Ė Į Š Ų Ū Ž
};

// One code point read from UTF-8 text, and the bytes it took.
struct Decoded {
	unsigned long codePoint;
	int length;
};
// The code point at the start of a NUL-terminated text (plan lithuanian-letters). A malformed sequence (a stray
// continuation byte, a lead byte cut short, an overlong form, a surrogate, past U+10FFFF) is one character of U+FFFD
// for its first byte: the text goes on at the next byte. At the NUL it gives {0, 1}.
[[nodiscard]] constexpr Decoded decodeUtf8(const char* text) {
	const auto at = [&](int i) { return static_cast<unsigned long>(static_cast<unsigned char>(text[i])); };
	constexpr Decoded BAD = {0xFFFD, 1};
	const unsigned long lead = at(0);
	if (lead < 0x80)
		return {lead, 1};
	int length = 0;
	unsigned long code = 0;
	unsigned long least = 0; // the smallest code point this length may carry (else overlong)
	if (lead >= 0xC2 && lead <= 0xDF) {
		length = 2;
		code = lead & 0x1F;
		least = 0x80;
	} else if (lead >= 0xE0 && lead <= 0xEF) {
		length = 3;
		code = lead & 0x0F;
		least = 0x800;
	} else if (lead >= 0xF0 && lead <= 0xF4) {
		length = 4;
		code = lead & 0x07;
		least = 0x10000;
	} else
		return BAD;
	for (int i = 1; i < length; i++) {
		if ((at(i) & 0xC0) != 0x80) // also a NUL: the sequence is cut short
			return BAD;
		code = (code << 6) | (at(i) & 0x3F);
	}
	if (code < least || code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF))
		return BAD;
	return {code, length};
}

#endif
