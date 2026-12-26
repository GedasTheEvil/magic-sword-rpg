#ifndef SOUNDSCAPE_MIX_H
#define SOUNDSCAPE_MIX_H

// The soundscape's choices (plan soundscape), pure and GL-free: how loud and from which side a sound at a place is
// heard, how loud each ambience layer plays, which music track and ambience bed a map has. The game's Soundscape
// (src/game/soundscape.h) plays what they choose on the mixer.

#include "../core/paths.h"
#include "../world/map_lines.h"
#include "../world/movement.h"
#include <array>
#include <cstdint>
#include <string>

// Where the party hears from: its place and the way it looks (Camera::yawDeg: 0 north, -z, anticlockwise from above).
struct Listener {
	float x = 0.f;
	float z = 0.f;
	float yawDeg = 0.f;
};

// A sound as the party hears it: gain 0..1 (0: too far to hear), pan -1 (left) .. 1 (right).
struct Heard {
	float gain = 0.f;
	float pan = 0.f;
};

inline constexpr float HEARD_FULL_M = 3.f; // nearer than this: full gain
inline constexpr float HEARD_MAX_M = 40.f; // farther: silent (plan animal-sounds: ~40 m)
inline constexpr float PAN_WIDTH = 0.8f; // a sound right beside the party: never all in one ear

// A sound at (x, z): its gain falls from 1 at HEARD_FULL_M to 0 at HEARD_MAX_M (squared, so it fades out softly), its
// pan the sine of its bearing from the way the listener looks, times PAN_WIDTH (behind sounds as in front).
[[nodiscard]] Heard heardFrom(const Listener& listener, float x, float z);

// The looped ambience layers, each on a channel of its own (Mixer::RESERVED): the map's bed (birds, a cave's drips;
// plan nature-ambience), water near the party, rain (plan rain).
enum class AmbienceLayer : std::uint8_t { Bed, Water, Rain };
inline constexpr int AMBIENCE_LAYERS = 3;
using LayerGains = std::array<float, AMBIENCE_LAYERS>; // by AmbienceLayer

// What the layers' gains depend on this frame.
struct AmbienceScene {
	bool outdoors = false;
	double minuteOfDay = 0.; // GameTime::minuteOfDay
	float falling = 0.f; // Weather::falling, 0..1
	bool snow = false; // what falls is snow (silent)
	Tread tread; // the ground under the party: in water or not
};

inline constexpr float BED_NIGHT = 0.6f; // the bed's gain at night (day: 1)
inline constexpr float BED_RAIN_HUSH = 0.5f; // heavy rain hushes the bed by this share (the birds go quiet)

// Rain: outdoors while rain (not snow) falls, by how much. Water: while the party treads water. Bed: indoors 1;
// outdoors 1 by day, BED_NIGHT at night, a straight line over the hour of dawn and dusk (05-06, 20-21), hushed by rain.
[[nodiscard]] LayerGains layerGains(const AmbienceScene& scene);

// The music (plan map-music): one track per map, its file under the media folder.
inline constexpr const char* MENU_TRACK = MEDIA_DIR "sounds/music/menu.ogg"; // the title and the party's creation
inline constexpr const char* REGION_TRACK = MEDIA_DIR "sounds/music/medieval_1.ogg"; // a region with no `music` line
inline constexpr const char* INDOOR_TRACK = MEDIA_DIR "sounds/music/dungeon_1.ogg"; // an indoor map with none
inline constexpr const char* FALLBACK_TRACK = REGION_TRACK; // for a track whose file is missing (Music)
// The map's track: its `music` line (own or from its exit's region), `none`: empty, no line: the default by kind.
[[nodiscard]] std::string musicTrack(const MapHeader& header, bool indoors);
// A track's name, its file without folder and `.ogg` (as a map's `music` line has it); `none` for an empty one.
[[nodiscard]] std::string trackName(const std::string& file);
// The map's ambience bed (its `ambience` line; plan nature-ambience): its file under the media folder, empty for none.
[[nodiscard]] std::string ambienceBed(const MapHeader& header);

#endif
