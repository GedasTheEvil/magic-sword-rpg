// The exploration's key table (plan exploration-split): one action per key, the debug keys off F5 and F9 (quick save
// and load) and off with DEBUG_KEYS, no action on a walk key.
#include "../../external/doctest/doctest.h"
#include "../../src/game/key_actions.h"
#include "../../src/game/party_move.h"
#include <algorithm>
#include <cstddef>

TEST_CASE("key actions: no two actions share a key") {
	for (size_t i = 0; i < KEY_BINDINGS.size(); i++)
		for (size_t j = i + 1; j < KEY_BINDINGS.size(); j++)
			CHECK_MESSAGE(KEY_BINDINGS[i].key != KEY_BINDINGS[j].key, SDL_GetScancodeName(KEY_BINDINGS[i].key));
}

TEST_CASE("key actions: no action on a walk key, none on F5 or F9") {
	for (const KeyBinding& b : KEY_BINDINGS) {
		CHECK_FALSE(std::ranges::contains(WALK_KEYS, b.key));
		CHECK(b.key != SDL_SCANCODE_F5);
		CHECK(b.key != SDL_SCANCODE_F9);
	}
}

TEST_CASE("key actions: a key's action, an action's first key, the debug keys behind their flag") {
	CHECK(actionOf(SDL_SCANCODE_SPACE) == Action::Use);
	CHECK(actionOf(SDL_SCANCODE_F) == Action::Use);
	CHECK(keyOf(Action::Use) == SDL_SCANCODE_SPACE);
	CHECK(actionOf(SDL_SCANCODE_P) == Action::None);
	CHECK(actionOf(SDL_SCANCODE_F6, true) == Action::DebugRespawn);
	CHECK(actionOf(SDL_SCANCODE_F6, false) == Action::None);
	CHECK(actionOf(SDL_SCANCODE_K, false) == Action::None);
	CHECK(actionOf(SDL_SCANCODE_Q, false) == Action::Attack);
	CHECK(memberOf(actionOf(SDL_SCANCODE_3)) == 2);
	CHECK(memberOf(Action::Use) == -1);
}
