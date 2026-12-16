#include "turn_mode.h"
#include <algorithm>
#include <tuple>
#include <utility>

std::vector<TurnActor> turnOrder(std::vector<TurnActor> actors) {
	std::ranges::stable_sort(actors, [](const TurnActor& a, const TurnActor& b) {
		return std::tuple(a.ready, !a.character(), a.character() ? a.member : a.monster) <
			   std::tuple(b.ready, !b.character(), b.character() ? b.member : b.monster);
	});
	return actors;
}

std::string TurnMode::toggle(bool monsterNear) {
	if (on_) {
		on_ = false;
		stepLeft_ = 0.f;
		return "Turn mode off";
	}
	if (!monsterNear)
		return "No monster near: no turn mode";
	on_ = true;
	return "Turn mode: the world waits for each turn (B lets one pass)";
}

bool TurnMode::keep(bool monsterNear) {
	if (!on_ || monsterNear)
		return false;
	on_ = false;
	stepLeft_ = 0.f;
	return true;
}

void TurnMode::step(int member) {
	stepLeft_ = TurnTuning::STEP_SECONDS;
	stepper_ = member;
}

float TurnMode::worldSeconds(float seconds, bool characterReady, bool missileFlying) const {
	if (!on_ || stepping() || missileFlying || !characterReady)
		return seconds;
	return 0.f;
}

int TurnMode::pass(float seconds) {
	if (!stepping())
		return -1;
	stepLeft_ -= seconds;
	if (stepping())
		return -1;
	stepLeft_ = 0.f;
	return std::exchange(stepper_, -1);
}
