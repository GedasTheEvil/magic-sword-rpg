#ifndef PARTY_SCRIPT_H
#define PARTY_SCRIPT_H

// What a scenario or play script's setup lines (src/core/scenario_script.h) make of the party, GL-free: the game's
// runner (src/game/scenario.h) and bin/fightsim (plan fight-sim) read the same lines the same way.
// tests/unit/party_script_test.cpp.

#include "character.h"
#include "../core/scenario_script.h"
#include "../world/talk.h"
#include "../world/tables_fwd.h"
#include <map>
#include <span>
#include <string>
#include <vector>

// The setup lines of one script, each function those of its commands. A line that cannot be is an error
// ("PATH line N: ..."). In a new game's order: changeClasses, giveSkills, giveItems, grantAwards. All it is made of
// outlives it.
class PartyScript {
  public:
	PartyScript(const script::Script& script, const std::string& path, std::vector<std::string>& errors)
		: script(script), path(path), errors(errors) {}

	// `class N CLASS [LEVEL]`: the level with its experience, then the class row, whole.
	void changeClasses(const PartyTables& tables, Party& party) const;
	// `skill N SKILL RANK [LEVEL]`.
	void giveSkills(const PartyTables& tables, Party& party) const;
	// `give`, `wear`, `without`, `spell`, `quick`, `reputation`, `path`.
	void giveItems(const Tables& tables, Party& party) const;
	// `award`, `know`, `forget`, `quest`, `gold`, `food`, `health`, `mana`, `hire`, `follow`.
	void grantAwards(
		const Tables& data,
		const PartyTables& tables,
		const std::map<std::string, Talk>& talk,
		Party& party
	) const;

  private:
	const script::Script& script;
	const std::string& path;
	std::vector<std::string>& errors;

	[[nodiscard]] std::span<const script::Command> setup() const {
		return std::span(script.commands).first(script.setupEnd);
	}
	void refuse(const script::Command& c, const std::string& why) const;
};

#endif
