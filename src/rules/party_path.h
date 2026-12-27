#ifndef PARTY_PATH_H
#define PARTY_PATH_H

#include "character.h"
#include "../world/rule_names.h"
#include "../world/tables_fwd.h"
#include <string>
#include <vector>

// The party's path (plan path-choice; design.md Party, The path): Party::path, none until the story's oath, then
// Christian (Path::Light) or Pagan (Path::Dark), never changed. What it gates: the masters of magic (lessonPath,
// rank_trainers.h), the third promotion (promotionOf, quests.h) and with its class row Light or Dark (skills.tsv).
// GL-free; tests/unit/path_choice_test.cpp.

// "the Christian path", "the Pagan path"; empty for none.
[[nodiscard]] std::string pathName(Path path);
// The Awards page's line and its right-click text.
[[nodiscard]] std::string pathTitle(Path path);
[[nodiscard]] std::string pathInfo(Path path);

// The party takes the path, once: the reputations move with it (pathChosen, reputation.h). The message line's texts;
// empty, nothing changed, when it has one already or `path` is none.
std::vector<std::string> choosePath(const Tables& tables, Party& party, Path path);

#endif
