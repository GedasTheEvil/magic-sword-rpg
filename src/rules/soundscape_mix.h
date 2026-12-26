#ifndef SOUNDSCAPE_MIX_H
#define SOUNDSCAPE_MIX_H

// The soundscape's choices (plan soundscape), pure and GL-free: how loud and from which side a sound at a place is
// heard, how loud each ambience layer plays, which music track and ambience bed a map has. The game's Soundscape
// (src/game/soundscape.h) plays what they choose on the mixer.

#include "../core/paths.h"
#include "../world/calendar.h"
#include "../world/map_lines.h"
#include "../world/nature_place.h"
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
inline constexpr float HEARD_MAX_M = 40.f; // farther: silent, unless the sound carries farther (a howl)
inline constexpr float PAN_WIDTH = 0.8f; // a sound right beside the party: never all in one ear

// A sound at (x, z): its gain falls from 1 at HEARD_FULL_M to 0 at `maxM` (squared, so it fades out softly), its
// pan the sine of its bearing from the way the listener looks, times PAN_WIDTH (behind sounds as in front).
[[nodiscard]] Heard heardFrom(const Listener& listener, float x, float z, float maxM = HEARD_MAX_M);

// The looped ambience layers, each on a channel of its own (Mixer::RESERVED), so that they add up: outdoors the birds
// of the open land and of the forest, the night's crickets and owl, the wind on the heights, a river, a lake, a bog
// (plan nature-ambience); indoors the map's own bed (a cave's drips); rain (plan rain).
enum class AmbienceLayer : std::uint8_t { Meadow, Forest, Night, Wind, River, Lake, Bog, Indoor, Rain };
inline constexpr int AMBIENCE_LAYERS = 9;
using LayerGains = std::array<float, AMBIENCE_LAYERS>; // by AmbienceLayer
// As the scenarios name them (`expect ambience`).
inline constexpr std::array<const char*, AMBIENCE_LAYERS> AMBIENCE_LAYER_NAMES =
	{"meadow", "forest", "night", "wind", "river", "lake", "bog", "indoor", "rain"};

// What the layers' gains depend on this frame.
struct AmbienceScene {
	bool outdoors = false;
	bool house = false; // a building's screen is open: nature stays outside
	bool nature = false; // the region's `ambience nature`
	NaturePlace place; // outdoors: where the party stands
	int dayOfYear = 0; // calendar.h: the season, the sun's hours
	double minuteOfDay = 0.; // GameTime::minuteOfDay
	float falling = 0.f; // Weather::falling, 0..1
	bool snow = false; // what falls is snow (silent)
};

inline constexpr float RAIN_HUSH = 0.8f; // heavy rain takes this share of the birds, the crickets and the owl
inline constexpr float BREEZE = 0.3f; // the wind on level ground where nothing else sings (a winter's day)

// How much sings in the season, 0..1: birds by day (none in winter), crickets at night, frogs in the bog.
struct SeasonVoices {
	float birds = 0.f, crickets = 0.f, frogs = 0.f;
};
[[nodiscard]] SeasonVoices voicesOf(Season season);

// Rain: outdoors while rain (not snow) falls, by how much. Indoor: always indoors. The rest outdoors on a map of
// nature, none in a house: the birds by day, the crickets at night, one into the other over dawn and dusk (DAWN_HALF
// either side of the sun's rising and setting), hushed by rain, quieter up on a height; the forest's birds for the
// open land's by its share round the party; the wind by the height, a breeze where nothing sings; the waters and the
// bog by their distance, the frogs loudest at night.
[[nodiscard]] LayerGains layerGains(const AmbienceScene& scene);

inline constexpr float LAYER_FADE_S = 2.5f; // seconds from silence to full
// The gains a frame of `seconds` later on the way to `target`: each moves by at most its share of LAYER_FADE_S, so a
// night slept through, a door, a map's change cross one bed into another. The rain follows the sky as it is.
[[nodiscard]] LayerGains towards(const LayerGains& now, const LayerGains& target, float seconds);
// The loudest layer's name, `none` with all of them silent.
[[nodiscard]] std::string loudestLayer(const LayerGains& gains);

// The music (plan map-music): one track per map, its file under the media folder.
inline constexpr const char* MENU_TRACK = MEDIA_DIR "sounds/music/menu.ogg"; // the title and the party's creation
inline constexpr const char* REGION_TRACK = MEDIA_DIR "sounds/music/medieval_1.ogg"; // a region with no `music` line
inline constexpr const char* INDOOR_TRACK = MEDIA_DIR "sounds/music/dungeon_1.ogg"; // an indoor map with none
inline constexpr const char* FALLBACK_TRACK = REGION_TRACK; // for a track whose file is missing (Music)
// The map's track: its `music` line (own or from its exit's region), `none`: empty, no line: the default by kind.
[[nodiscard]] std::string musicTrack(const MapHeader& header, bool indoors);
// A track's name, its file without folder and `.ogg` (as a map's `music` line has it); `none` for an empty one.
[[nodiscard]] std::string trackName(const std::string& file);
// The `ambience` line (plan nature-ambience): a region's is NATURE_AMBIENCE (its place, hour and season choose the
// loops) or none; an indoor map's names its bed, a file in NATURE_SOUNDS (`cave`).
inline constexpr const char* NATURE_AMBIENCE = "nature";
inline constexpr const char* NATURE_SOUNDS = MEDIA_DIR "sounds/nature/";
// An indoor map's bed: its file; empty for none, and for `nature`, which a house takes over from its region.
[[nodiscard]] std::string ambienceBed(const MapHeader& header);
// The layer's loop; empty for Indoor (the map's: ambienceBed).
[[nodiscard]] std::string layerFile(AmbienceLayer layer);

#endif
