#ifndef FORT_PLOTS_H
#define FORT_PLOTS_H

// The fort's plots where the party stands (plan exploration-topics, out of exploration.cpp): the steward's tent put up
// (plan fort-steward), a building begun by its craftsmen (plan fort-church), the buildings that stand by now, the
// steward's desk and a plot his order changed (plan fort-buildings), who keeps a building the party had built (plan
// map-stages). The rules are in src/rules/ (camp.h, builders.h, fort.h); this applies them to the map the party is on.
// What to say goes back to the caller, which says it and stages the map anew.

#include "world_scene.h"
#include "../rules/game_state.h"
#include "../rules/talk_options.h"
#include "../world/tables_fwd.h"
#include <memory>
#include <string>
#include <vector>

struct QuestRow;

class FortPlots {
  public:
	// What a use did: the message line's text, and whether the map is staged anew (a tent, a scaffold stands).
	struct Done {
		std::string message;
		bool restage = false;
	};

	// They outlive it; `world` is the map the party is on, changed by each trip.
	FortPlots(
		const Tables& tables,
		const PartyTables& partyTables,
		GameState& game,
		const std::unique_ptr<World>& world
	);

	// The quest whose tent the party can put up where it stands (campToRaise); none: null.
	[[nodiscard]] const QuestRow* campHere() const;
	// Its use: the tent put up; its giver speaks next (takeRaised).
	Done putUpCamp();
	// The tent put up just now, once: its giver has to speak yet (plan fort-steward); null: none.
	[[nodiscard]] const QuestRow* takeRaised();
	// The quest whose building craftsmen can raise by the party (siteHere); none: null.
	[[nodiscard]] const QuestRow* buildingSite() const;
	// Its use: the work begun.
	Done beginBuilding();
	// The buildings that stand by now: their quests met, their craftsmen home, the fort's keepers settled; what to say.
	std::vector<std::string> finishBuildings();
	// The steward's desk: the plots here, if this is the fort's land (empty elsewhere).
	[[nodiscard]] FortDesk fortDesk();
	// An order, a pulling down: it stands so once the talk is over (the map is staged anew); the party out of a tent
	// that goes aside.
	void plotChanged(const std::string& plot);
	// Who keeps `building` on the map the party is on (craftsmanOf; empty: everyone npcs.tsv puts there).
	[[nodiscard]] std::string craftsman(const std::string& building);

  private:
	[[nodiscard]] const Outdoors* outdoors() const;

	const Tables& tables_;
	const PartyTables& partyTables_;
	GameState& game_;
	const std::unique_ptr<World>& world_;
	const QuestRow* raised_ = nullptr;
};

#endif
