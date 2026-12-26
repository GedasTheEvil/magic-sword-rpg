#include "soundscape.h"
#include "../audio/mixer.h"
#include <algorithm>

static_assert(AMBIENCE_LAYERS == Mixer::RESERVED);

void Soundscape::update(const Frame& frame, float seconds) {
	Audio::Update();
	listener_ = frame.listener;
	music_.Play(frame.music);
	if (!frame.bed.empty())
		bed_ = frame.bed;
	gains_ = towards(gains_, frame.gains, seconds);
	for (size_t i = 0; i < layers_.size(); i++) {
		const auto layer = static_cast<AmbienceLayer>(i);
		const std::string file = layer == AmbienceLayer::Indoor ? bed_ : layerFile(layer);
		layers_[i].Play(gains_[i] > 0.f ? file : std::string(), gains_[i]);
	}
}

int Soundscape::playAt(const Sound& sound, float x, float z, float gain, float maxM) {
	std::erase_if(oneShots_, [](int channel) { return !Sound::Playing(channel); });
	const Heard heard = heardFrom(listener_, x, z, maxM);
	if (heard.gain <= 0.f || std::ssize(oneShots_) >= MAX_ONE_SHOTS)
		return -1;
	const int channel = sound.Play(gain * heard.gain, heard.pan);
	if (channel >= 0)
		oneShots_.push_back(channel);
	return channel;
}
