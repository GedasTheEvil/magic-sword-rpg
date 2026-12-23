#ifndef REST_H
#define REST_H

#include "character.h"
#include "../world/calendar.h"
#include <cstdint>
#include <string>
#include <vector>

// Rest and wait (plan calendar, design.md Time): the rest screen (key R or a click on the sundial) rests the party 8
// hours, health and mana back, for a meal a character; with the knowledge calendar it also waits an hour or until
// dawn, for nothing. Neither with an enemy near. GL-free; tests/unit/rest_test.cpp.

constexpr int REST_MINUTES = 8 * 60;
constexpr int WAIT_MINUTES = 60;
// No rest and no wait with a living monster this near (metres to its middle), or one chasing the party anywhere.
constexpr float SAFE_DISTANCE = 30.f;

// The rest screen's buttons, in the order they show.
enum class RestButton : std::uint8_t { Rest, WaitHour, WaitDawn, Leave };
// Rest and Leave for every party; the two waits only with calendar.
[[nodiscard]] std::vector<RestButton> restButtons(bool calendar);
[[nodiscard]] const char* restButtonName(RestButton button); // "Wait 1 hour"

// Whether the character eats and sleeps: not dead or stoned.
[[nodiscard]] bool eats(const Character& c);
// The meals a rest eats: one for each character who eats, a hired cook's fewer (plan hirelings), at least one.
[[nodiscard]] int restFood(const Party& party);

enum class RestCheck : std::uint8_t { Ok, Food, Enemies };
// Whether the party can rest now: no enemy near, restFood in store.
[[nodiscard]] RestCheck canRest(const Party& party, bool enemiesNear);
// Whether it can wait: no enemy near.
[[nodiscard]] RestCheck canWait(bool enemiesNear);
// Why not: "Not enough food.", "There are enemies nearby."; empty for Ok.
[[nodiscard]] std::string restRefusal(RestCheck check);

// The meals of a rest leave the store (canRest said Ok); at its end, rested() heals.
void eatForRest(Party& party);
// After 8 hours' sleep (MM's): every character not dead or stoned back to full health and mana; weak and afraid go,
// unconscious with the health back. Poisoned, diseased, cursed, insane and paralysed stay (their cures: temple.h,
// afflictions.h); the diseased get no health, only awake (plan party-conditions).
void rested(Party& party);

// How long a night in a rented room is (plan tavern-bed) from the clock's `minutes`: a rest's 8 hours, or on until dawn
// when that is 8 to 12 hours off (gone to bed in the evening, the party wakes at dawn).
[[nodiscard]] double bedMinutes(double minutes);

// A rest or a wait under way (the rest screen's): the game minutes still to pass on the clock (GameTime::minutes).
struct RestRun {
	RestButton what = RestButton::Rest;
	double left = 0.0;

	[[nodiscard]] bool running() const { return left > 0.0; }
	// Starts `button`'s run at the clock's `minutes` if canRest (a rest: its meals eaten) or canWait allows it; what
	// they said. Leave, or a run already under way: Ok, nothing starts.
	RestCheck start(RestButton button, Party& party, double minutes, bool enemiesNear);
	// Passes at most `minutes` of the run onto `clock`; at the end of a rest the party is rested(). True when the run
	// ended in this call.
	bool pass(double minutes, double& clock, Party& party);
};

#endif
