# Talk options as a rules model with gates, not index offsets in the view

Status: draft 2026-12-20, size M, needs nothing first.

## Problem

`LinkScreens::setOptions` (`src/game/link_screens.cpp`) builds a person's options by concatenating topics, quests,
Learn tiles, Trade, Buy food, Leave; `choose()` decodes a click back by cumulative offsets (`topics`, `quests`,
`learns`). None of it is unit-testable (it sits in a GL view). Talk files have no conditions (`talk.h`: greeting,
line, topic, teaches); only the `understood_` / `barred_` gates exist.

Each coming draft adds another band to that arithmetic: Rent a room ([tavern-bed](tavern-bed.feature.draft.opus.md)),
Donate and refusals ([reputation](reputation.feature.draft.opus.md), [path-hostility](path-hostility.feature.draft.opus.md)),
a deliver tile at a recipient who is not the giver and a steward who admits only with the letter
([dukes-errand](dukes-errand.feature.draft.opus.md), [kernave-city](kernave-city.feature.draft.opus.md)), a bathhouse
([slavic-town](slavic-town.feature.draft.opus.md)). `link_screens.cpp` (660 lines) also holds building, travel prompt
and the shop page (`drawShop` 125 lines).

## Plan

* `src/rules/talk_options.{h,cpp}`: `std::vector<TalkOption> talkOptions(person, talk, party, tables)`,
  `TalkOption {Kind kind; std::string id; std::string title;}` (Topic, Quest, Learn, Trade, Food, Leave), and
  `act(option, ...)` returning what the view shows (said text, message, page). The view draws the list and passes
  the picked option on.
* A gate on topics and greetings in talk files (`needs quest:<id>[:done]`, `needs item:<id>`; a reputation band later),
  same shape as the language gate. Unit tests per gate.
* Shop prices: `buyPrice` / `salePrice` take positional `haggle, Tongue` (`shops.h`); a `PriceTerms` struct so
  reputation adds a field, not a parameter to ~5 signatures.
* Shop page out of `link_screens.cpp` into its own file.
* No behaviour change (scenarios with talk and shops still pass).

Benefits: dukes-errand, kernave-city and the three towns, tavern-bed, reputation, path-hostility, letters-runes
(teachers).
