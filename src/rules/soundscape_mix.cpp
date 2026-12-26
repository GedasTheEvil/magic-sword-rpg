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
// 1 by day, BED_NIGHT at night, a straight line from 05:00 to 06:00 and from 20:00 to 21:00.
float bedByHour(double minuteOfDay) {
	constexpr double DAWN = 5. * 60., DAY = 6. * 60., DUSK = 20. * 60., NIGHT = 21. * 60.;
	double day = 1.;
	if (minuteOfDay < DAWN || minuteOfDay >= NIGHT)
		day = 0.;
	else if (minuteOfDay < DAY)
		day = (minuteOfDay - DAWN) / (DAY - DAWN);
	else if (minuteOfDay >= DUSK)
		day = (NIGHT - minuteOfDay) / (NIGHT - DUSK);
	return BED_NIGHT + (1.f - BED_NIGHT) * static_cast<float>(day);
}
} // namespace

LayerGains layerGains(const AmbienceScene& scene) {
	LayerGains gains{};
	const float rain = scene.outdoors && !scene.snow ? std::clamp(scene.falling, 0.f, 1.f) : 0.f;
	gains[static_cast<size_t>(AmbienceLayer::Rain)] = rain;
	gains[static_cast<size_t>(AmbienceLayer::Water)] = scene.tread.water ? 1.f : 0.f;
	gains[static_cast<size_t>(AmbienceLayer::Bed)] = scene.outdoors
														 ? bedByHour(scene.minuteOfDay) * (1.f - BED_RAIN_HUSH * rain)
														 : 1.f;
	return gains;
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
	return header.ambience.value.empty() ? "" : MEDIA_DIR "sounds/nature/" + header.ambience.value + ".wav";
}
