#include "turn_mode.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <utility>

std::string TurnMode::toggle() {
	on_ = !on_;
	if (!on_)
		return "Turn mode off";
	startRound();
	return "Turn mode: each character acts, then the party walks (B: pass)";
}

void TurnMode::startRound() {
	phase_ = TurnPhase::PartyAttack;
	acted_ = {};
	walkLeft_ = 0.f;
	strikers_.clear();
	strikersSet_ = false;
	timer_ = 0.f;
}

int TurnMode::actor(const std::array<bool, MEMBERS>& able) {
	if (!on_ || phase_ != TurnPhase::PartyAttack)
		return -1;
	for (int i = 0; i < MEMBERS; i++)
		if (able[static_cast<size_t>(i)] && !acted_[static_cast<size_t>(i)])
			return i;
	phase_ = TurnPhase::PartyWalk;
	walkLeft_ = static_cast<float>(TurnTuning::WALK_STEPS) * TurnTuning::STEP_METRES;
	return -1;
}

void TurnMode::acted(int member) {
	if (member >= 0 && member < MEMBERS)
		acted_[static_cast<size_t>(member)] = true;
}

bool TurnMode::done(int member) const {
	return on_ && member >= 0 && member < MEMBERS && acted_[static_cast<size_t>(member)];
}

int TurnMode::stepsLeft() const { return static_cast<int>(std::ceil(walkLeft_ / TurnTuning::STEP_METRES - 1e-3f)); }

float TurnMode::walk(float metres) {
	if (!on_ || phase_ != TurnPhase::PartyWalk)
		return 0.f;
	const float allowed = std::min(metres, walkLeft_);
	walkLeft_ -= allowed;
	if (walkLeft_ <= 1e-3f)
		endWalk();
	return allowed;
}

void TurnMode::endWalk() {
	if (phase_ != TurnPhase::PartyWalk)
		return;
	phase_ = TurnPhase::MonsterAttack;
	walkLeft_ = 0.f;
	strikers_.clear();
	strikersSet_ = false;
	timer_ = 0.f;
}

void TurnMode::monstersStrike(std::vector<int> monsters) {
	strikers_ = std::move(monsters);
	std::ranges::reverse(strikers_); // taken from the back
	strikersSet_ = true;
	timer_ = 0.f;
}

int TurnMode::pass(float seconds) {
	if (!on_)
		return -1;
	if (phase_ == TurnPhase::MonsterAttack && strikersSet_) {
		timer_ -= seconds;
		if (timer_ > 0.f)
			return -1;
		if (strikers_.empty()) { // the last blow's pause over
			phase_ = TurnPhase::MonsterWalk;
			timer_ = TurnTuning::MONSTER_WALK_SECONDS;
			return -1;
		}
		const int next = strikers_.back();
		strikers_.pop_back();
		timer_ = TurnTuning::BLOW_SECONDS;
		return next;
	}
	if (phase_ == TurnPhase::MonsterWalk) {
		timer_ -= seconds;
		if (timer_ <= 0.f)
			startRound();
	}
	return -1;
}

float TurnMode::worldSeconds(float seconds) const {
	if (!on_)
		return seconds;
	return phase_ == TurnPhase::MonsterWalk ? std::clamp(timer_, 0.f, seconds) : 0.f;
}

TurnMode::Action TurnMode::tryAction() {
	if (!on_ || phase_ == TurnPhase::PartyAttack)
		return {};
	if (phase_ != TurnPhase::PartyWalk)
		return {false, {}};
	endWalk();
	return {false, "The walk ends: the monsters' turn"};
}

std::string TurnMode::banner(const std::string& actor) const {
	switch (phase_) {
	case TurnPhase::PartyAttack:
		return actor.empty() ? std::string("Turn mode: the party acts") : "Turn mode: " + actor + " acts (B: pass)";
	case TurnPhase::PartyWalk:
		return std::format(
			"Turn mode: the party walks, {} step{} left (B: end)",
			stepsLeft(),
			stepsLeft() == 1 ? "" : "s"
		);
	case TurnPhase::MonsterAttack:
		return "Turn mode: the monsters attack";
	case TurnPhase::MonsterWalk:
		return "Turn mode: the monsters move";
	}
	return "Turn mode";
}
