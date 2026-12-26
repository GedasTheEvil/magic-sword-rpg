#include "mixer.h"
#include <SDL3/SDL_init.h>
#include <algorithm>
#include <cstring>
#include <utility>
#include "../core/logger.h"
#include "../../external/stb/stb_vorbis.h"

float GainRamp::At(uint64_t nowMs) const {
	if (Done(nowMs))
		return to;
	if (nowMs <= startMs)
		return from;
	const float t = static_cast<float>(nowMs - startMs) / static_cast<float>(durationMs);
	return from + (to - from) * t;
}

bool GainRamp::Done(uint64_t nowMs) const { return nowMs >= startMs + static_cast<uint64_t>(std::max(durationMs, 0)); }

PanGains panGains(float pan) {
	const float p = std::clamp(pan, -1.f, 1.f);
	return {.left = std::min(1.f, 1.f - p), .right = std::min(1.f, 1.f + p)};
}

void panClip(Clip& clip, int channels, float pan) {
	if (channels < 2)
		return;
	const PanGains gains = panGains(pan);
	const size_t frames = clip.size() / (sizeof(float) * static_cast<size_t>(channels));
	for (size_t f = 0; f < frames; f++)
		for (int c = 0; c < channels; c++) {
			const bool left = c == 0 || c == 4, right = c == 1 || c == 5; // SDL's order: FL FR FC LFE BL BR ...
			if (!left && !right)
				continue;
			float sample = 0.f;
			Uint8* at = clip.data() + (f * static_cast<size_t>(channels) + static_cast<size_t>(c)) * sizeof(float);
			std::memcpy(&sample, at, sizeof(float));
			sample *= left ? gains.left : gains.right;
			std::memcpy(at, &sample, sizeof(float));
		}
}

namespace {
GainRamp steady(float level) { return {.from = level, .to = level}; }

bool validChannel(int channel) { return channel >= 0 && channel < Mixer::CHANNELS; }
} // namespace

Mixer::Mixer() {
	if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
		LOG_ERRORF("audio", "Unable to start SDL audio: %s", SDL_GetError());
		return;
	}
	device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
	if (device == 0 || !SDL_GetAudioDeviceFormat(device, &spec, nullptr)) {
		LOG_ERRORF("audio", "Unable to open audio: %s", SDL_GetError());
		if (device != 0)
			SDL_CloseAudioDevice(device);
		device = 0;
		return;
	}
	clipSpec = {.format = SDL_AUDIO_F32, .channels = spec.channels, .freq = spec.freq};
	for (Channel& channel : channels) {
		channel.stream = SDL_CreateAudioStream(&clipSpec, &spec);
		SDL_SetAudioStreamGetCallback(channel.stream, &Mixer::refillLoop, &channel);
		SDL_BindAudioStream(device, channel.stream);
	}
	// The source format follows each track (SDL_SetAudioStreamFormat in LoadMusic).
	music.stream = SDL_CreateAudioStream(&spec, &spec);
	SDL_SetAudioStreamGetCallback(music.stream, &Mixer::decodeMusic, &music);
	SDL_BindAudioStream(device, music.stream);
}

Mixer::~Mixer() {
	CloseDevice();
	for (Channel& channel : channels) {
		SDL_DestroyAudioStream(channel.stream);
		closeOgg(channel.ogg);
	}
	SDL_DestroyAudioStream(music.stream);
	closeOgg(music.ogg);
	SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

Clip Mixer::LoadWav(const char path[]) const {
	if (!Open())
		return {};
	SDL_AudioSpec fileSpec{};
	Uint8* data = nullptr;
	Uint32 length = 0;
	if (!SDL_LoadWAV(path, &fileSpec, &data, &length)) {
		LOG_ERRORF("audio", "Sound load error: %s: %s", path, SDL_GetError());
		return {};
	}
	Uint8* converted = nullptr;
	int convertedLength = 0;
	const bool ok =
		SDL_ConvertAudioSamples(&fileSpec, data, static_cast<int>(length), &clipSpec, &converted, &convertedLength);
	SDL_free(data);
	if (!ok) {
		LOG_ERRORF("audio", "Sound convert error: %s: %s", path, SDL_GetError());
		return {};
	}
	Clip clip(converted, converted + convertedLength);
	SDL_free(converted);
	return clip;
}

int Mixer::Play(const Clip& clip, int channel, float volume, bool loop, int fadeMs, uint64_t nowMs, float pan) {
	if (!Open() || clip.empty())
		return -1;
	if (channel < 0) {
		for (int i = RESERVED; i < CHANNELS && channel < 0; i++)
			if (!Playing(i))
				channel = i;
		if (channel < 0)
			return -1;
	}
	if (!validChannel(channel))
		return -1;
	Channel& played = channels[static_cast<size_t>(channel)];
	played.volume = std::clamp(volume, 0.f, 1.f);
	played.fade = fadeMs > 0 ? GainRamp{.from = 0.f, .to = 1.f, .startMs = nowMs, .durationMs = fadeMs} : steady(1.f);
	applyGain(played);
	Clip panned;
	if (pan != 0.f) {
		panned = clip;
		panClip(panned, clipSpec.channels, pan);
	}
	SDL_LockAudioStream(played.stream);
	SDL_ClearAudioStream(played.stream);
	if (played.ogg.vorbis != nullptr) { // the channel played a loop's file, in its own format
		closeOgg(played.ogg);
		SDL_SetAudioStreamFormat(played.stream, &clipSpec, nullptr);
	}
	played.panned = std::move(panned); // the audio thread reads it only under the lock
	const Clip& heard = pan != 0.f ? played.panned : clip;
	played.loop = loop ? &heard : nullptr;
	SDL_PutAudioStreamData(played.stream, heard.data(), static_cast<int>(heard.size()));
	SDL_UnlockAudioStream(played.stream);
	return channel;
}

bool Mixer::PlayLoop(const std::string& path, int channel, float volume, int fadeMs, uint64_t nowMs) {
	if (!Open() || !validChannel(channel))
		return false;
	Channel& played = channels[static_cast<size_t>(channel)];
	if (played.ogg.path != path && !openOgg(played.ogg, played.stream, path))
		return false;
	played.volume = std::clamp(volume, 0.f, 1.f);
	played.fade = fadeMs > 0 ? GainRamp{.from = 0.f, .to = 1.f, .startMs = nowMs, .durationMs = fadeMs} : steady(1.f);
	applyGain(played);
	SDL_LockAudioStream(played.stream);
	played.loop = nullptr;
	SDL_ClearAudioStream(played.stream);
	played.ogg.playing = true;
	SDL_UnlockAudioStream(played.stream);
	return true;
}

void Mixer::Halt(int channel) {
	if (!Open() || !validChannel(channel))
		return;
	Channel& halted = channels[static_cast<size_t>(channel)];
	SDL_LockAudioStream(halted.stream);
	halted.loop = nullptr;
	halted.ogg.playing = false;
	SDL_ClearAudioStream(halted.stream);
	SDL_UnlockAudioStream(halted.stream);
}

bool Mixer::Playing(int channel) const {
	if (!Open() || !validChannel(channel))
		return false;
	const Channel& asked = channels[static_cast<size_t>(channel)];
	SDL_LockAudioStream(asked.stream);
	const bool playing = asked.ogg.playing || asked.loop != nullptr || SDL_GetAudioStreamQueued(asked.stream) > 0;
	SDL_UnlockAudioStream(asked.stream);
	return playing;
}

void Mixer::SetVolume(int channel, float volume) {
	if (!Open())
		return;
	for (int i = 0; i < CHANNELS; i++)
		if (channel < 0 || channel == i) {
			channels[static_cast<size_t>(i)].volume = std::clamp(volume, 0.f, 1.f);
			applyGain(channels[static_cast<size_t>(i)]);
		}
}

float Mixer::Gain(int channel) const {
	return Open() && validChannel(channel) ? SDL_GetAudioStreamGain(channels[static_cast<size_t>(channel)].stream)
										   : 0.f;
}

bool Mixer::LoadMusic(const std::string& path) {
	if (!Open())
		return false;
	music.stopping = false;
	return openOgg(music.ogg, music.stream, path);
}

// The file before is closed only once this one opened.
bool Mixer::openOgg(OggLoop& ogg, SDL_AudioStream* stream, const std::string& path) {
	int error = 0;
	stb_vorbis* vorbis = stb_vorbis_open_filename(path.c_str(), &error, nullptr);
	if (vorbis == nullptr) {
		const char* why = error == VORBIS_file_open_failure ? "cannot open the file" : "not an Ogg Vorbis file";
		LOG_ERRORF("audio", "Ogg load error: %s: %s (stb_vorbis error %d)", path.c_str(), why, error);
		return false;
	}
	const stb_vorbis_info info = stb_vorbis_get_info(vorbis);
	const SDL_AudioSpec fileSpec{
		.format = SDL_AUDIO_F32,
		.channels = info.channels,
		.freq = static_cast<int>(info.sample_rate)
	};
	SDL_LockAudioStream(stream);
	SDL_ClearAudioStream(stream);
	closeOgg(ogg);
	ogg = {.vorbis = vorbis, .channels = info.channels, .playing = false, .path = path};
	SDL_SetAudioStreamFormat(stream, &fileSpec, nullptr);
	SDL_UnlockAudioStream(stream);
	return true;
}

void Mixer::FadeInMusic(int fadeMs, uint64_t nowMs) {
	if (!Open() || music.ogg.vorbis == nullptr)
		return;
	music.stopping = false;
	music.fade = fadeMs > 0 ? GainRamp{.from = 0.f, .to = 1.f, .startMs = nowMs, .durationMs = fadeMs} : steady(1.f);
	applyMusicGain();
	SDL_LockAudioStream(music.stream);
	SDL_ClearAudioStream(music.stream);
	stb_vorbis_seek_start(music.ogg.vorbis);
	music.ogg.playing = true;
	SDL_UnlockAudioStream(music.stream);
}

void Mixer::FadeOutMusic(int fadeMs, uint64_t nowMs) {
	if (!MusicPlaying())
		return;
	music.stopping = true;
	music.fade = GainRamp{.from = music.fade.At(nowMs), .to = 0.f, .startMs = nowMs, .durationMs = fadeMs};
	applyMusicGain(); // the next Update steps it
}

void Mixer::HaltMusic() {
	if (!Open())
		return;
	music.stopping = false;
	SDL_LockAudioStream(music.stream);
	music.ogg.playing = false;
	SDL_ClearAudioStream(music.stream);
	SDL_UnlockAudioStream(music.stream);
}

bool Mixer::MusicPlaying() const {
	if (!Open())
		return false;
	SDL_LockAudioStream(music.stream);
	const bool playing = music.ogg.playing;
	SDL_UnlockAudioStream(music.stream);
	return playing;
}

void Mixer::SetMusicVolume(float volume) {
	music.volume = std::clamp(volume, 0.f, 1.f);
	applyMusicGain();
}

float Mixer::MusicGain() const { return Open() ? SDL_GetAudioStreamGain(music.stream) : 0.f; }

void Mixer::Update(uint64_t now) {
	lastUpdateMs = now;
	if (!Open())
		return;
	for (const Channel& channel : channels)
		applyGain(channel);
	applyMusicGain();
	if (music.stopping && music.fade.Done(now))
		HaltMusic();
}

void Mixer::CloseDevice() {
	if (device != 0)
		SDL_CloseAudioDevice(device);
	device = 0;
}

void Mixer::applyGain(const Channel& channel) const {
	if (channel.stream != nullptr)
		SDL_SetAudioStreamGain(channel.stream, channel.volume * channel.fade.At(lastUpdateMs));
}

void Mixer::applyMusicGain() const {
	if (music.stream != nullptr)
		SDL_SetAudioStreamGain(music.stream, music.volume * music.fade.At(lastUpdateMs));
}

// Under the stream's lock (or without a stream).
void Mixer::closeOgg(OggLoop& ogg) {
	if (ogg.vorbis != nullptr)
		stb_vorbis_close(ogg.vorbis);
	ogg = {};
}

// The audio thread, under the stream's lock: a looped clip is put again while the device wants more.
void SDLCALL Mixer::refillLoop(void* userdata, SDL_AudioStream* stream, int additional, int /*total*/) {
	Channel& channel = *static_cast<Channel*>(userdata);
	decodeOgg(channel.ogg, stream, additional);
	if (channel.loop == nullptr || channel.loop->empty())
		return;
	const int size = static_cast<int>(channel.loop->size());
	for (int put = 0; put < additional; put += size)
		SDL_PutAudioStreamData(stream, channel.loop->data(), size);
}

// The audio thread, under the stream's lock.
void SDLCALL Mixer::decodeMusic(void* userdata, SDL_AudioStream* stream, int additional, int /*total*/) {
	decodeOgg(static_cast<MusicTrack*>(userdata)->ogg, stream, additional);
}

// Decodes what the device wants, from the start again at the end.
void Mixer::decodeOgg(OggLoop& ogg, SDL_AudioStream* stream, int additional) {
	if (!ogg.playing || ogg.vorbis == nullptr || ogg.channels <= 0)
		return;
	constexpr int BUFFER_FLOATS = 4096;
	std::array<float, BUFFER_FLOATS> buffer{};
	bool rewound = false;
	while (additional > 0) {
		const int frames =
			stb_vorbis_get_samples_float_interleaved(ogg.vorbis, ogg.channels, buffer.data(), BUFFER_FLOATS);
		if (frames <= 0) {
			if (rewound) { // nothing decodes from the start either: a broken file, stop
				ogg.playing = false;
				return;
			}
			stb_vorbis_seek_start(ogg.vorbis);
			rewound = true;
			continue;
		}
		rewound = false;
		const int bytes = frames * ogg.channels * static_cast<int>(sizeof(float));
		SDL_PutAudioStreamData(stream, buffer.data(), bytes);
		additional -= bytes;
	}
}
