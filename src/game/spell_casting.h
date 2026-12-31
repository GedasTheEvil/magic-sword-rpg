#ifndef SPELL_CASTING_H
#define SPELL_CASTING_H

// Magic in the exploration (plan magic-normal-spells; out of exploration.cpp, plan exploration-topics): a spell picked
// in the spellbook is cast at once (party, none), or aimed: at a monster (a click on one, Q the closest) or at a
// portrait (a click, 1 to 4); Escape drops the aim. A scroll read is cast or aimed the same (plan spell-scrolls); Way
// Home asks which town first (plan magic-master); Z casts the quick spell. The rules are in src/rules/magic.h; the
// fight casts (fight.h).

#include "action_sounds.h"
#include "fight.h"
#include "link_screens.h"
#include "../rules/game_state.h"
#include "../world/links.h"
#include "../world/tables_fwd.h"
#include <functional>
#include <optional>

class SpellCasting {
  public:
	// What only the exploration knows: the party as the fight sees it, whether the turn mode lets the party act now
	// (it ends the walk phase, turn_mode.h), a trip to take (Way Home's).
	struct Hooks {
		std::function<FightParty()> party;
		std::function<bool()> mayAct;
		std::function<void(const Trip&)> travel;
	};
	// They outlive it.
	SpellCasting(
		const Tables& tables,
		const PartyTables& partyTables,
		GameState& game,
		Fight& fight,
		ActionSounds& actions,
		LinkScreens& links,
		Hooks hooks
	);

	void pickSpell(const SpellRow& spell); // the selected one's, from the spellbook
	void readScroll(int member, const ItemRow& scroll); // plan spell-scrolls: cast or aimed as a picked spell
	void quickSpell(); // Z: the quick spell of who casts it (quickCaster), as Q attacks
	// The aimed spell cast: at a monster, a character, a spell mark (plan fire-proving-grounds); -1 each: the closest
	// monster in view. No aim: nothing.
	void aimAt(int monster, int character, int mark = -1);
	// The spell waiting for its target, or null.
	[[nodiscard]] const SpellRow* aimed() const { return aim_ ? aim_->spell : nullptr; }
	void dropAim() { aim_.reset(); }

  private:
	// Cast at once, or aimed where the spell at `rank` needs a target.
	void startSpell(int member, const SpellRow& spell, Rank rank, const ItemRow* scroll);
	// Way Home (plan magic-master): which town, then the cast and the trip.
	void askHome(int member, const SpellRow& spell, const ItemRow* scroll);
	bool castSpell(
		int member,
		const SpellRow& spell,
		int monster,
		int character,
		const ItemRow* scroll = nullptr,
		int mark = -1
	);

	const Tables& tables_;
	const PartyTables& partyTables_;
	GameState& game_;
	Fight& fight_;
	ActionSounds& actions_;
	LinkScreens& links_;
	Hooks hooks_;
	// A spell waiting for its target: a monster's click or a portrait's.
	struct Aim {
		const SpellRow* spell = nullptr;
		int caster = -1;
		const ItemRow* scroll = nullptr; // cast from it (plan spell-scrolls)
	};
	std::optional<Aim> aim_;
};

#endif
