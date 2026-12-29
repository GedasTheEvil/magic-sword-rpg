#ifndef FORT_PAGE_H
#define FORT_PAGE_H

#include "talk_options.h"
#include <string>
#include <vector>

// The steward's page (plan fort-buildings, design/fort.md) as menus of his talk (talk_options.h, whose talkOptions and
// act call these): the fort's plots with what is on each (TalkMenu::Fort), one plot's orders or its pulling down
// (TalkMenu::Plot, `Talker::plot`), the question before that (TalkMenu::PullDown). His other tiles, on the first list:
// the taxes, and in the dwelling the storage chest and the beds. GL-free; tests/unit/fort_test.cpp.

[[nodiscard]] constexpr bool isFortMenu(TalkMenu menu) {
	return menu == TalkMenu::Fort || menu == TalkMenu::Plot || menu == TalkMenu::PullDown;
}
// What Back leads to.
[[nodiscard]] constexpr TalkMenu menuBefore(TalkMenu menu) {
	return menu == TalkMenu::PullDown ? TalkMenu::Plot : menu == TalkMenu::Plot ? TalkMenu::Fort : TalkMenu::Main;
}

// The steward's tiles among his services; none for anyone else, and off the fort's land.
void addSteward(
	std::vector<TalkOption>& options,
	const Talker& talker,
	const Party& party,
	const PartyTables& partyTables
);
// A menu's tiles, without Back and Leave.
[[nodiscard]] std::vector<TalkOption> fortOptions(
	const Talker& talker,
	const Party& party,
	const Tables& tables,
	const PartyTables& partyTables,
	TalkMenu menu
);
// The text beside them: the prosperity, the taxes; what each building costs and gives; the question.
[[nodiscard]] std::string
fortText(const Talker& talker, const Party& party, const Tables& tables, const PartyTables& partyTables, TalkMenu menu);
// Takes one of them.
TalkAct fortAct(
	const TalkOption& option,
	const Talker& talker,
	Party& party,
	const Tables& tables,
	const PartyTables& partyTables
);

#endif
