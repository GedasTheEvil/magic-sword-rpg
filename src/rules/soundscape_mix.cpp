#include "soundscape_mix.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <numbers>

Heard heardFrom(const Listener& listener, float x, float z) {
	const float dx = x - listener.x, dz = z - listener.z;
	const float distance = std::hypot(dx, dz);
	const float near = std::clamp((HEARD_MAX_M - distance) / (HEARD_MAX_M - HEARD_FULL_M), 0.f, 1.f);
	Heard heard{.gain = near * near};
	if (distance <= 0.f)
		return heard;
	const float yaw = listener.yawDeg * std::numbers::pi_v<float> / 180.f;
	const float rightX = std::cos(yaw), rightZ = -std::sin(yaw); // the ahead (-sin, -cos) turned a quarter clockwise
	heard.pan = PAN_WIDTH * (dx * rightX + dz * rightZ) / distance;
	return heard;
}

namespace {
size_t at(AmbienceLayer layer) { return static_cast<size_t>(layer); }

// 1 by day, 0 at night, a straight line over dawn and dusk.
float daylightShare(int dayOfYear, double minuteOfDay) {
	const double up = (minuteOfDay - (sunrise(dayOfYear) - DAWN_HALF)) / (2. * DAWN_HALF);
	const double down = (sunset(dayOfYear) + DAWN_HALF - minuteOfDay) / (2. * DAWN_HALF);
	return static_cast<float>(std::clamp(std::min(up, down), 0., 1.));
}

// Two loops that share a place: at half and half neither dips (equal power).
float share(float part) { return std::sqrt(std::clamp(part, 0.f, 1.f)); }

int monthOfDay(int dayOfYear) {
	int month = 1;
	for (int left = dayOfYear; month < MONTHS && left >= MONTH_DAYS[month - 1]; month++)
		left -= MONTH_DAYS[month - 1];
	return month;
}
} // namespace

SeasonVoices voicesOf(Season season) {
	switch (season) {
	case Season::Spring:
		return {.birds = 1.f, .crickets = 0.6f, .frogs = 1.f};
	case Season::Summer:
		return {.birds = 0.85f, .crickets = 1.f, .frogs = 0.7f};
	case Season::Autumn:
		return {.birds = 0.4f, .crickets = 0.3f, .frogs = 0.f};
	case Season::Winter:
		break;
	}
	return {};
}

LayerGains layerGains(const AmbienceScene& scene) {
	LayerGains gains{};
	const float rain = scene.outdoors && !scene.snow ? std::clamp(scene.falling, 0.f, 1.f) : 0.f;
	gains[at(AmbienceLayer::Rain)] = rain;
	gains[at(AmbienceLayer::Indoor)] = scene.outdoors || scene.house ? 0.f : 1.f;
	if (!scene.outdoors || !scene.nature || scene.house)
		return gains;
	const NaturePlace& place = scene.place;
	const SeasonVoices voices = voicesOf(seasonOf(monthOfDay(scene.dayOfYear)));
	const float day = daylightShare(scene.dayOfYear, scene.minuteOfDay);
	const float below = 1.f - 0.6f * place.height; // up there the birds and the crickets are far down
	const float hush = (1.f - RAIN_HUSH * rain) * below;
	const float birds = share(day) * voices.birds * hush, night = share(1.f - day) * voices.crickets * hush;
	gains[at(AmbienceLayer::Meadow)] = birds * share(1.f - place.forest);
	gains[at(AmbienceLayer::Forest)] = birds * share(place.forest);
	gains[at(AmbienceLayer::Night)] = night;
	const float quiet = BREEZE * (1.f - std::max(birds, night));
	gains[at(AmbienceLayer::Wind)] = std::max(place.height, quiet);
	gains[at(AmbienceLayer::River)] = place.river;
	gains[at(AmbienceLayer::Lake)] = place.lake;
	gains[at(AmbienceLayer::Bog)] = place.bog * voices.frogs * (1.f - 0.5f * day);
	return gains;
}

LayerGains towards(const LayerGains& now, const LayerGains& target, float seconds) {
	const float step = std::max(seconds, 0.f) / LAYER_FADE_S;
	LayerGains next{};
	for (size_t i = 0; i < next.size(); i++)
		next[i] = i == at(AmbienceLayer::Rain) ? target[i] : std::clamp(target[i], now[i] - step, now[i] + step);
	return next;
}

std::string loudestLayer(const LayerGains& gains) {
	const auto loudest = std::ranges::max_element(gains);
	return *loudest <= 0.f ? "none" : AMBIENCE_LAYER_NAMES[static_cast<size_t>(loudest - gains.begin())];
}

std::string musicTrack(const MapHeader& header, bool indoors) {
	if (header.music.none)
		return "";
	if (header.music.value.empty())
		return indoors ? INDOOR_TRACK : REGION_TRACK;
	return MEDIA_DIR "sounds/music/" + header.music.value + ".ogg";
}

std::string trackName(const std::string& file) {
	return file.empty() ? "none" : std::filesystem::path(file).stem().string();
}

std::string ambienceBed(const MapHeader& header) {
	const std::string& id = header.ambience.value;
	return id.empty() || id == NATURE_AMBIENCE ? "" : NATURE_SOUNDS + id + ".ogg";
}

std::string layerFile(AmbienceLayer layer) {
	switch (layer) {
	case AmbienceLayer::Meadow:
		return std::string(NATURE_SOUNDS) + "day_meadow.ogg";
	case AmbienceLayer::Forest:
		return std::string(NATURE_SOUNDS) + "day_forest.ogg";
	case AmbienceLayer::Night:
	case AmbienceLayer::Wind:
	case AmbienceLayer::River:
	case AmbienceLayer::Lake:
	case AmbienceLayer::Bog:
		return NATURE_SOUNDS + std::string(AMBIENCE_LAYER_NAMES[at(layer)]) + ".ogg";
	case AmbienceLayer::Rain:
		return MEDIA_DIR "sounds/weather/rain.wav"; // plan rain
	case AmbienceLayer::Indoor:
		break;
	}
	return "";
}
