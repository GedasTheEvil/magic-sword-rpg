#include "animal_voices.h"
#include "monster_row.h"
#include "monsters.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace {

bool calm(const Monster& m) {
	const bool rests = m.state == MonsterState::Idle || m.state == MonsterState::Wander ||
					   m.state == MonsterState::Home;
	return rests && !m.aloft && !helpless(m);
}

// 0 calm, 1 fighting back, 2 fleeing: each start of one is a cry.
int alarm(const Monster& m) {
	if (m.state == MonsterState::Flee)
		return 2;
	return m.state == MonsterState::Chase || m.state == MonsterState::Attack ? 1 : 0;
}

bool heard(const Monster& m, const AnimalHearing& party) {
	return std::hypot(m.x - party.x, m.z - party.z) < m.row->voice.heard;
}

bool awake(const AnimalVoice& voice, bool night) {
	return voice.hours == VoiceHours::Always || (voice.hours == VoiceHours::Night) == night;
}

} // namespace

float AnimalVoices::share() { return static_cast<float>(rng_.below(1001)) / 1000.f; }

void AnimalVoices::enter() {
	timers_.clear();
	alarm_.clear();
	fresh_ = true;
}

std::vector<AnimalCall>
AnimalVoices::update(const std::vector<Monster>& monsters, const AnimalHearing& party, float seconds) {
	std::vector<AnimalCall> calls;
	if (seconds <= 0.f)
		return calls;
	for (auto& [name, timer] : timers_) {
		timer.idle -= seconds;
		timer.cry -= seconds;
	}
	alarm_.resize(monsters.size(), 0);
	std::map<std::string_view, std::vector<int>> ready; // the calm ones within hearing of each voice whose time is up
	for (int i = 0; i < std::ssize(monsters); i++) {
		const Monster& m = monsters[static_cast<size_t>(i)];
		const AnimalVoice& voice = m.row->voice;
		if (voice.name.empty())
			continue;
		// A map just entered: the first call comes anywhere in the voice's gap.
		const auto [at, added] = timers_.try_emplace(voice.name);
		Timer& timer = at->second;
		if (added)
			timer.idle = voice.gap * share();
		// From the bite back to the chase it does not cry again.
		const int now = alarm(m);
		const bool starts = now > std::exchange(alarm_[static_cast<size_t>(i)], now) && !fresh_;
		if (starts && timer.cry <= 0.f && heard(m, party)) {
			timer.cry = FLEE_CRY_GAP;
			calls.push_back({.voice = &voice, .monster = i, .flees = true, .pick = rng_.next()});
		}
		if (timer.idle <= 0.f && calm(m) && awake(voice, party.night) && heard(m, party))
			ready[voice.name].push_back(i);
	}
	fresh_ = false;
	for (const auto& [name, group] : ready) {
		const int i = group[static_cast<size_t>(rng_.below(static_cast<int>(group.size())))];
		const AnimalVoice& voice = monsters[static_cast<size_t>(i)].row->voice;
		calls.push_back({.voice = &voice, .monster = i, .flees = false, .pick = rng_.next()});
		timers_[name].idle = voice.gap * (0.5f + share());
	}
	return calls;
}
