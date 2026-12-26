#ifndef ANIMAL_VOICES_H
#define ANIMAL_VOICES_H

// Which animal makes its sound now (plan animal-sounds), pure and GL-free: every voice of monsters.tsv (`voice`) has
// one timer for the whole map, so a flock never sounds all at once; when it runs out, one of the calm ones within
// hearing calls. One that takes to flight cries once. The game's AnimalSounds (src/game/animal_sounds.h) plays them.

#include "../core/rng.h"
#include <cstdint>
#include <map>
#include <string_view>
#include <vector>

struct AnimalVoice;
struct Monster;

inline constexpr float FLEE_CRY_GAP = 2.f; // seconds: of a flock that scatters one cries, not each

struct AnimalCall {
	const AnimalVoice* voice = nullptr;
	int monster = 0; // its index
	bool flees = false; // the cry (the wings) of one that takes to flight or fights back, else an idle call
	std::uint32_t pick = 0; // random: which of the voice's variants
};

// Where the party hears from, and when.
struct AnimalHearing {
	float x = 0.f, z = 0.f;
	bool night = false; // the sun is down
};

class AnimalVoices {
  public:
	// Its own stream: the fight's stays as it is.
	explicit AnimalVoices(std::uint64_t seed) : rng_(seed) {}
	// Another map's monsters: what those of the last one did is forgotten.
	void enter();
	// `seconds` of the world's time later (0: it stands still, nobody calls).
	[[nodiscard]] std::vector<AnimalCall>
	update(const std::vector<Monster>& monsters, const AnimalHearing& party, float seconds);

  private:
	struct Timer {
		float idle = 0.f; // seconds until the voice's next call
		float cry = 0.f; // seconds until one may cry again
	};
	Rng rng_;
	std::map<std::string_view, Timer> timers_; // by the voice's name (the tables')
	std::vector<int> alarm_; // by monster: whether it fought or fled at the last update
	bool fresh_ = true; // the first update of a map: one already in flight does not cry
	float share(); // 0..1
};

#endif
