#ifndef CREDITS_TEXT_H
#define CREDITS_TEXT_H

// The Credits page's text (plan credits; content/credits.txt, docs/ui.md), GL-free: tests/unit/credits_test.cpp.

#include <istream>
#include <string>
#include <vector>

struct CreditsRow {
	bool heading = false;
	std::vector<std::string> cells; // name | author | licence, trimmed; none: a gap
};

// `# Heading` a heading, `//` a comment, an empty line a gap, every other line a row whose cells are split at `|`.
[[nodiscard]] std::vector<CreditsRow> parseCredits(std::istream& in);
// A file that can't be read is one row saying so.
[[nodiscard]] std::vector<CreditsRow> loadCredits(const std::string& path);

#endif
