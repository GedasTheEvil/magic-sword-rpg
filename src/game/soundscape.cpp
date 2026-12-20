#include "soundscape.h"
#include "../core/paths.h"
#include <algorithm>

namespace {
// The water layer's loop: none yet (plan nature-ambience brings it), so the layer is silent.
const std::string WATER_LOOP;
const std::string RAIN_LOOP = MEDIA_DIR "sounds/weather/rain.wav"; // plan rain
} // namespace

void Soundscape::update(const Frame& frame) {
	Audio::Update();
	listener_ = frame.listener;
	music_.Play(frame.music);
	const std::array<const std::string*, AMBIENCE_LAYERS> files{&frame.bed, &WATER_LOOP, &RAIN_LOOP};
	for (size_t layer = 0; layer < layers_.size(); layer++) {
		const float gain = frame.gains[layer];
		layers_[layer].Play(gain > 0.f ? *files[layer] : std::string(), gain);
	}
}

int Soundscape::playAt(const Sound& sound, float x, float z, float gain) {
	std::erase_if(oneShots_, [](int channel) { return !Sound::Playing(channel); });
	const Heard heard = heardFrom(listener_, x, z);
	if (heard.gain <= 0.f || std::ssize(oneShots_) >= MAX_ONE_SHOTS)
		return -1;
	const int channel = sound.Play(gain * heard.gain, heard.pan);
	if (channel >= 0)
		oneShots_.push_back(channel);
	return channel;
}
