#include "spell_casting.h"
#include "../core/timer.h"
#include "../render/ui_draw.h"
#include "../rules/combat.h"
#include "../rules/magic.h"
#include "../rules/quests.h"
#include "../rules/scrolls.h"
#include "../rules/travel.h"
#include "../world/item_row.h"
#include "../world/spell_row.h"
#include "../world/tables.h"
#include <array>
#include <string>
#include <utility>
#include <vector>

SpellCasting::SpellCasting(
	const Tables& tables,
	const PartyTables& partyTables,
	GameState& game,
	Fight& fight,
	ActionSounds& actions,
	LinkScreens& links,
	Hooks hooks
)
	: tables_(tables), partyTables_(partyTables), game_(game), fight_(fight), actions_(actions), links_(links),
	  hooks_(std::move(hooks)) {}

bool SpellCasting::castSpell(
	int member,
	const SpellRow& spell,
	int monster,
	int character,
	const ItemRow* scroll,
	int mark
) {
	if (game_.downFor >= 0.f || !hooks_.mayAct())
		return false;
	const bool cast = fight_.cast(hooks_.party(), member, spell, monster, character, GameClock::now(), scroll, mark);
	if (!cast)
		actions_.play({ActionEvent::Kind::CastRefused}); // the fight's message says why
	return cast;
}

void SpellCasting::pickSpell(const SpellRow& spell) {
	GameState& g = game_;
	if (g.selected < 0)
		return;
	const Character& c = g.party.members[static_cast<size_t>(g.selected)];
	const CastCheck check = canCast(partyTables_, c, spell, fight_.state().recovering(g.selected) > 0.f);
	if (check != CastCheck::Ok) {
		ui::message(castRefusal(c, spell, check));
		actions_.play({ActionEvent::Kind::CastRefused});
		return;
	}
	startSpell(g.selected, spell, schoolSkill(c, spell.school).rank, nullptr);
}

void SpellCasting::readScroll(int member, const ItemRow& scroll) {
	const SpellRow* spell = tables_.spell(scroll.casts);
	if (spell == nullptr)
		return;
	const Character& c = game_.party.members[static_cast<size_t>(member)];
	const CastCheck check = canCastScroll(partyTables_, c, scroll, fight_.state().recovering(member) > 0.f);
	if (check != CastCheck::Ok) {
		ui::message(scrollRefusal(partyTables_, c, scroll, *spell, check));
		actions_.play({ActionEvent::Kind::CastRefused});
		return;
	}
	startSpell(member, *spell, scroll.castRank, &scroll);
}

void SpellCasting::startSpell(int member, const SpellRow& spell, Rank rank, const ItemRow* scroll) {
	aim_.reset();
	if (spell.effect == SpellEffect::WayHome)
		askHome(member, spell, scroll);
	else if (spell.target == SpellTarget::Monster) {
		aim_ = Aim{&spell, member, scroll};
		ui::message(spell.name + ": click a monster, Q the closest (Escape: no spell)");
	} else if (spell.target == SpellTarget::Character && !wholeParty(spell, rank)) {
		aim_ = Aim{&spell, member, scroll};
		ui::message(spell.name + ": on whom? A portrait or 1 to 4 (Escape: no spell)");
	} else
		castSpell(member, spell, -1, -1, scroll);
}

void SpellCasting::askHome(int member, const SpellRow& spell, const ItemRow* scroll) {
	GameState& g = game_;
	std::string why = fight_.state().placeRefusal(hooks_.party(), spell);
	std::vector<HomeTown> towns = homeTowns(tables_, g.maps, g.mapDir, [&g](const std::string& quest) {
		return questDone(g.party, quest);
	});
	if (why.empty() && towns.empty())
		why = spell.name + ": the party has been to no town yet";
	if (!why.empty()) {
		ui::message(why);
		actions_.play({ActionEvent::Kind::CastRefused});
		return;
	}
	std::vector<std::string> places;
	places.reserve(towns.size());
	for (const HomeTown& t : towns)
		places.push_back(t.place);
	links_.askWhich(
		spell.name,
		"To the coach stop of which town?",
		std::move(places),
		"Stay",
		[this, member, &spell, scroll, towns = std::move(towns)](int town) {
			if (castSpell(member, spell, -1, -1, scroll) && fight_.state().takeHomeward()) // not a cursed one's
				hooks_.travel(towns[static_cast<size_t>(town)].trip);
		}
	);
}

void SpellCasting::aimAt(int monster, int character, int mark) {
	if (!aim_)
		return;
	const Aim aim = *aim_;
	aim_.reset();
	castSpell(aim.caster, *aim.spell, monster, character, aim.scroll, mark);
}

void SpellCasting::quickSpell() {
	GameState& g = game_;
	const FightState& fight = fight_.state();
	std::array<bool, PARTY_SIZE> ready{};
	for (int i = 0; i < PARTY_SIZE; i++)
		ready[static_cast<size_t>(i)] = fight.recovering(i) <= 0.f &&
										ableToFight(partyTables_, g.party.members[static_cast<size_t>(i)]);
	const int actor = quickCaster(g.selected, ready);
	if (actor < 0)
		return;
	const Character& c = g.party.members[static_cast<size_t>(actor)];
	const SpellRow* spell = tables_.spell(c.quickSpell);
	if (spell == nullptr) {
		ui::message(c.name + " has no quick spell: set one in the spellbook (C)");
		return;
	}
	// It asks first: where to (plan magic-master), whom (magic-master-self: never the caster).
	if (quickAsks(*spell)) {
		g.selected = actor;
		pickSpell(*spell);
		return;
	}
	// A character spell on the caster itself; a monster spell at the closest in view.
	castSpell(actor, *spell, -1, actor);
}
