#ifndef SOUNDSCAPE_H
#define SOUNDSCAPE_H

// What the party hears around it (plan soundscape): the map's music, the looped ambience layers (the birds, a river, a
// cave's drips, rain...: AmbienceLayer), each on a reserved mixer channel, and one-shots at a place in the world, heard
// by distance and side. The choices are the rules' (src/rules/soundscape_mix.h); this plays them.
// Exploration::updateWorld drives it once per frame.

#include "../audio/sound.h"
#include "../rules/soundscape_mix.h"
#include <array>
#include <string>
#include <vector>

// At most this many positional one-shots play at once (Soundscape::playAt); the effects channels stay free for the
// party's own sounds.
inline constexpr int MAX_ONE_SHOTS = 4;

class Soundscape {
  public:
	// One frame's soundscape: the files and gains the rules chose.
	struct Frame {
		std::string music; // musicTrack: empty for none
		std::string bed; // ambienceBed of an indoor map: empty for none
		LayerGains gains{}; // layerGains, faded to (towards)
		Listener listener;
	};

	explicit Soundscape(Music& music) : music_(music) {} // the game's one, which outlives it (plan map-music)
	// Steps the mixer's fades (once per frame, Audio::Update), then plays the music and the layers as `frame` says.
	void update(const Frame& frame, float seconds);
	[[nodiscard]] const LayerGains& gains() const { return gains_; } // the layers' now, on their way
	// `sound` as heard at (x, z) from the last frame's listener, at `gain` of its distance's, silent past `maxM`
	// (heardFrom). The channel it plays on, -1: too far to hear, MAX_ONE_SHOTS already playing, or none free.
	int playAt(const Sound& sound, float x, float z, float gain = 1.f, float maxM = HEARD_MAX_M);

  private:
	Music& music_;
	std::array<Ambience, AMBIENCE_LAYERS> layers_{
		Ambience(0),
		Ambience(1),
		Ambience(2),
		Ambience(3),
		Ambience(4),
		Ambience(5),
		Ambience(6),
		Ambience(7),
		Ambience(8)
	}; // by AmbienceLayer
	LayerGains gains_{};
	std::string bed_; // the last indoor bed, while it fades out
	Listener listener_;
	std::vector<int> oneShots_; // the channels of the positional one-shots, while they play
};

#endif
