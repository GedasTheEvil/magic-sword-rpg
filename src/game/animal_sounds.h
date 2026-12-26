#ifndef ANIMAL_SOUNDS_H
#define ANIMAL_SOUNDS_H

#include "../audio/sound.h"
#include "../world/animal_voices.h"
#include <cstdint>
#include <deque>
#include <map>
#include <string>
#include <string_view>
#include <vector>

class Soundscape;
struct GameTime;
struct PartySpot;
struct Tables;

// The animals' voices (plan animal-sounds; tools/audio/animals.py makes the files): the rule (AnimalVoices) says who
// calls, this plays it at its place on the soundscape.
class AnimalSounds {
  public:
	// sound false (--no-sound, a shot): the files are named (last), none is loaded or heard.
	AnimalSounds(bool sound, const Tables& tables, std::uint64_t seed);
	void enter() { voices_.enter(); } // another map
	// After the monsters' and the soundscape's update; `world`: the world's seconds, 0 while a screen (a house) holds
	// it.
	void update(
		const std::vector<Monster>& monsters,
		const PartySpot& party,
		const GameTime& time,
		float world,
		Soundscape& soundscape
	);
	[[nodiscard]] const std::string& last() const { return last_; } // the last call's file name, none: `none`

  private:
	struct Clip {
		std::string name;
		Sound sound;
	};
	struct Clips {
		std::deque<Clip> idle, flee; // a Sound never moves
	};
	std::map<std::string_view, Clips> clips_; // by the voice's name (the tables')
	AnimalVoices voices_;
	std::string last_ = "none";
};

#endif
