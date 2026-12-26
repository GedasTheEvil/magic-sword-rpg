#include "animal_sounds.h"
#include "soundscape.h"
#include "../core/paths.h"
#include "../world/calendar.h"
#include "../world/monster_row.h"
#include "../world/monsters.h"
#include "../world/tables.h"
#include <filesystem>

namespace {
constexpr float GAIN = 0.7f; // the fight's (fight.cpp): the files' own levels set them against each other
} // namespace

AnimalSounds::AnimalSounds(bool sound, const Tables& tables, std::uint64_t seed) : voices_(seed) {
	const auto add = [sound](std::deque<Clip>& to, const std::string& name) {
		const std::string file = Paths::find(MEDIA_DIR "sounds/monsters", name + ".wav");
		if (!std::filesystem::is_regular_file(file))
			return false;
		Clip& clip = to.emplace_back();
		clip.name = name;
		if (sound)
			clip.sound.Load(file.c_str());
		return true;
	};
	for (const MonsterRow& row : tables.monsters) {
		const std::string& voice = row.voice.name;
		if (voice.empty() || clips_.contains(voice))
			continue;
		Clips& clips = clips_[voice];
		for (int n = 1; add(clips.idle, voice + "_idle_" + std::to_string(n)); n++) {
		}
		add(clips.flee, voice + "_flee");
	}
}

void AnimalSounds::update(
	const std::vector<Monster>& monsters,
	const PartySpot& party,
	const GameTime& time,
	float world,
	Soundscape& soundscape
) {
	const int day = dayOfYear(time.day());
	const double minute = time.minuteOfDay();
	const bool night = minute < sunrise(day) || minute > sunset(day);
	for (const AnimalCall& call : voices_.update(monsters, {.x = party.x, .z = party.z, .night = night}, world)) {
		const Clips& of = clips_[call.voice->name];
		const std::deque<Clip>& clips = call.flees ? of.flee : of.idle;
		if (clips.empty())
			continue;
		const Clip& clip = clips[call.pick % clips.size()];
		const Monster& m = monsters[static_cast<size_t>(call.monster)];
		soundscape.playAt(clip.sound, m.x, m.z, GAIN, call.voice->heard);
		last_ = clip.name;
	}
}
