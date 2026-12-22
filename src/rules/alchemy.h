#ifndef ALCHEMY_H
#define ALCHEMY_H

#include "../core/rng.h"
#include "../world/tables.h"
#include "character.h"
#include "item.h"
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

// Alchemy (plan alchemy-base, design.md Alchemy), GL-free: a reagent or a potion dropped on an empty bottle or a potion
// in a character's grid is brewed by that character. alchemy.tsv's row for the pair (Tables::mix) says the result and
// the rank it needs: a reagent in a bottle needs no skill (a basic colour), two potions Alchemy at the row's rank. The
// result carries the brewer's power (skillPower, character.h). A pair with no row, a brewer below the row's rank, or
// two potions with no Alchemy explode, MM's way: both inputs lost, the brewer hurt by the higher input's tier.
// tests/unit/alchemy_test.cpp.

constexpr std::string_view EMPTY_BOTTLE = "empty_bottle"; // misc.tsv: shops sell it, an alchemist keeps it

// Whether `held` dropped on `target` brews: a reagent or a potion onto an empty bottle or a potion.
[[nodiscard]] bool mixable(const ItemRow& held, const ItemRow& target);

// An input's tier: the lowest rank of the rows that make it; none for a reagent, the bottle and a basic colour (a
// rank-none row's), normal for a potion no row makes (bought, found).
[[nodiscard]] std::optional<Rank> mixTier(const Tables& tables, std::string_view id);
// The explosion's damage dice by the higher input's tier: none (a reagent, a colour) 2d4, normal 4d6, expert 6d8,
// master 10d10, grandmaster 20d10 (it can kill).
constexpr Dice EXPLOSION_NONE{2, 4, 0};
constexpr std::array<Dice, RANKS> EXPLOSION_DICE = {{{4, 6, 0}, {6, 8, 0}, {10, 10, 0}, {20, 10, 0}}};
[[nodiscard]] Dice explosionDice(std::optional<Rank> tier);

enum class BrewOutcome : std::uint8_t { Refused, Brewed, Exploded };
struct Brew {
	BrewOutcome outcome = BrewOutcome::Refused;
	Item result; // Brewed: in the target's place
	int damage = 0; // Exploded: what the brewer took
	std::string text; // the message line: "Egle brews an Essence of magic", "The mixture explodes! Darius takes 7
					  // damage", why refused
	std::optional<Rank> tier; // Exploded: the higher input's (mixTier), for its sound too (plan action-sounds)
};
// The brewer mixes `held` into `target` (mixable): brewed, or exploded (the damage taken, damageCharacter's, physical,
// rolled with `rng`). Refused, nothing changed, when the brewer is not conscious.
[[nodiscard]] Brew brew(const Tables& tables, Character& brewer, const Item& held, const Item& target, Rng& rng);

// Whether a drinker keeps the empty bottle (the user, 2026-12-20: an alchemist is careful): Alchemy at expert or
// above; anyone else breaks it.
[[nodiscard]] bool keepsBottle(const Character& c);

#endif
