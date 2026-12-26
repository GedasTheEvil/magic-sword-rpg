#ifndef MIXER_H
#define MIXER_H

#include <SDL3/SDL_audio.h>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

// stb_vorbis's decoder (external/stb/stb_vorbis.c), opaque here.
struct stb_vorbis;

// A fade: the level goes in a straight line from one gain to another over a time, then stays there.
struct GainRamp {
	float from = 1.f;
	float to = 1.f;
	uint64_t startMs = 0;
	int durationMs = 0;

	[[nodiscard]] float At(uint64_t nowMs) const;
	[[nodiscard]] bool Done(uint64_t nowMs) const;
};

// PCM as float samples at the device's rate and channel count (Mixer::Spec), converted once at load (a sound effect,
// an ambience loop): a pan scales the samples (plan soundscape).
using Clip = std::vector<Uint8>;

// A pan's gain on each side (plan soundscape): -1 all left, 0 both at 1 (as unpanned), 1 all right. A balance, not a
// constant-power law, so a centred sound is as loud as before pans were.
struct PanGains {
	float left = 1.f;
	float right = 1.f;
};
[[nodiscard]] PanGains panGains(float pan);
// The clip (float samples, `channels` interleaved) panned: the first channel (front left) and the fifth (back left)
// take the left gain, the second and the sixth the right one, the others (centre, LFE) stay. Mono: unchanged.
void panClip(Clip& clip, int channels, float pan);

// The game's audio mixer on SDL3 (plan sdl3-audio; SDL3_mixer is not packaged): one opened playback device, one
// SDL_AudioStream per channel and one for the music, all bound to it, so SDL mixes and converts them. A channel's
// volume and fade are its stream's gain, its pan scales the clip's samples (plan soundscape); the fades move when
// Update steps them, once per frame (the Soundscape, src/game/soundscape.h). Silent (plays nothing, loads nothing)
// when the device does not open.
class Mixer {
  public:
	// Channels 0 to RESERVED - 1: the ambience layers (AmbienceLayer; plans soundscape, nature-ambience), played by
	// number only. The effects share the rest, as many as before the layers (7). The music has a stream of its own.
	static constexpr int RESERVED = 9;
	static constexpr int CHANNELS = RESERVED + 7;

	// Opens the default playback device (the audio subsystem too; SDL_AUDIO_DRIVER=dummy for silence).
	Mixer();
	~Mixer();
	Mixer(const Mixer&) = delete;
	Mixer& operator=(const Mixer&) = delete;

	[[nodiscard]] bool Open() const { return device != 0; }
	// The clips' format: float samples at the device's rate and channel count.
	[[nodiscard]] const SDL_AudioSpec& Spec() const { return clipSpec; }
	// A WAV file in the clips' format; empty if it failed (logged) or no device.
	[[nodiscard]] Clip LoadWav(const char path[]) const;

	// Plays the clip on the channel (-1: the first free one past the reserved; none free: -1) at volume 0..1, from
	// silence over fadeMs, panned (-1 left .. 1 right; panGains). A looped clip plays until Halt and must live until
	// then (unless panned: the channel keeps its panned copy). Returns the channel or -1.
	int Play(const Clip& clip, int channel, float volume, bool loop, int fadeMs, uint64_t nowMs, float pan = 0.f);
	// The .ogg file (stb_vorbis) looped on the channel, decoded as it plays; false if it did not open (logged). The one
	// the channel played last goes on from where Halt left it, so a layer that comes and goes does not repeat its
	// start.
	bool PlayLoop(const std::string& path, int channel, float volume, int fadeMs, uint64_t nowMs);
	void Halt(int channel); // -1: nothing
	[[nodiscard]] bool Playing(int channel) const;
	void SetVolume(int channel, float volume); // -1: every channel
	[[nodiscard]] float Gain(int channel) const; // its stream's gain now: volume times fade

	// Opens the .ogg (stb_vorbis) and stops the music playing; false if it failed (logged) or no device.
	bool LoadMusic(const std::string& path);
	// The loaded music from its start, looped, from silence over fadeMs.
	void FadeInMusic(int fadeMs, uint64_t nowMs);
	// To silence from its level now; it stops at the end (MusicPlaying is true until then).
	void FadeOutMusic(int fadeMs, uint64_t nowMs);
	void HaltMusic();
	[[nodiscard]] bool MusicPlaying() const;
	void SetMusicVolume(float volume);
	[[nodiscard]] float MusicGain() const;

	// Steps every fade to nowMs (the channels' and the music's) and stops the music whose fade-out ended. Once per
	// frame: Audio::Update, from the Soundscape.
	void Update(uint64_t nowMs);
	// Closes the device (its thread ends); the streams stay, unheard. For a scenario batch before it forks.
	void CloseDevice();

  private:
	// An .ogg file decoded as its stream wants more (audio thread, under the stream's lock), from the start again at
	// its end.
	struct OggLoop {
		stb_vorbis* vorbis = nullptr;
		int channels = 0;
		bool playing = false;
		std::string path;
	};
	struct Channel {
		SDL_AudioStream* stream = nullptr;
		const Clip* loop = nullptr; // the looped clip, put again whenever the stream runs dry (audio thread)
		Clip panned; // a panned play's copy of its clip
		OggLoop ogg; // PlayLoop's file, kept open while halted
		float volume = 1.f;
		GainRamp fade;
	};
	struct MusicTrack {
		SDL_AudioStream* stream = nullptr;
		OggLoop ogg;
		bool stopping = false; // a fade-out: halts when the fade ends
		float volume = 1.f;
		GainRamp fade;
	};

	static void SDLCALL refillLoop(void* userdata, SDL_AudioStream* stream, int additional, int total);
	static void SDLCALL decodeMusic(void* userdata, SDL_AudioStream* stream, int additional, int total);
	static bool openOgg(OggLoop& ogg, SDL_AudioStream* stream, const std::string& path);
	static void closeOgg(OggLoop& ogg);
	static void decodeOgg(OggLoop& ogg, SDL_AudioStream* stream, int additional);
	void applyGain(const Channel& channel) const;
	void applyMusicGain() const;

	SDL_AudioDeviceID device = 0;
	SDL_AudioSpec spec{}; // the device's
	SDL_AudioSpec clipSpec{}; // the clips': F32 at the device's rate and channels
	std::array<Channel, CHANNELS> channels{};
	MusicTrack music;
	uint64_t lastUpdateMs = 0; // the last Update's time
};

#endif
