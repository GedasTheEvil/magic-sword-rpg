#ifndef FORT_ROW_H
#define FORT_ROW_H

#include <string>
#include <vector>

// A row of fort.tsv (plan fort-buildings, design/fort.md; fort.h reads it): a building the party orders for its fort.
// How it stands and how long it takes is its row in plot_buildings.tsv.
struct FortRow {
	std::string building; // a plot_buildings.tsv row
	int gold = 0; // paid as it is ordered
	int tax = 1; // percent of `gold` it brings each First Day while it stands
	bool path = false; // only once the party has chosen its path
	std::string quest; // opened by the order: its keeper is to be found; empty: nobody has to be
	// npcs.tsv rows who come by themselves once it stands: one, or the Christian path's and the Pagan's; empty: nobody.
	std::vector<std::string> keepers;
	std::string gives; // what it is good for, a sentence: the order's page
	std::string wants; // who is to be found for it ("a cook"), with `quest`; said there until somebody is won
	int line = 0;
};

#endif
