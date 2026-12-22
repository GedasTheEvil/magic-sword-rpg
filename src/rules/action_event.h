#ifndef ACTION_EVENT_H
#define ACTION_EVENT_H

#include <cstdint>

// What the party did outside the fight that the game lets hear (plan action-sounds), as FightEvent for the fight: the
// rules say it (drop, character_screen.h), src/game/action_sounds.h plays it.
struct ActionEvent {
	enum class Kind : std::uint8_t {
		None,
		PickUp, // an item taken onto the pointer
		PutDown, // laid in a grid, or back where it was
		EquipCloth, // put on: cloth, leather, wood (wornAsMetal)
		EquipMetal,
		Drink, // a potion, any colour
		Learn, // a spell, any school
		Refused, // a drop that is not allowed: a spell not learned, an item not worn, no room
		Brew, // a mix that worked
		Explode, // a mix that did not; tier
		OpenSpellbook,
		CastRefused, // too little mana, not ready, no target
	};
	static constexpr int TIERS = 5; // no tier (a reagent, a basic colour), then the four ranks
	Kind kind = Kind::None;
	int tier = 0; // Explode: how strong, 0 to TIERS - 1 (the higher input's: mixTier)
	bool operator==(const ActionEvent&) const = default;
};

#endif
