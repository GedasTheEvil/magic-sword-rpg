#ifndef SOUND_H
#define SOUND_H

#include <string>
#include <utility>
#include <vector>

// Opens the audio device (the Mixer, mixer.h) while at least one instance lives. Base of every sound and music object.
class AudioUser {
  protected:
	AudioUser();
	~AudioUser();

  public:
	AudioUser(const AudioUser&) = delete;
	AudioUser& operator=(const AudioUser&) = delete;
};

// A WAV effect.
class Sound : AudioUser {
  private:
	std::vector<unsigned char> clip; // PCM in the device format (Mixer::LoadWav); empty: not loaded

  public:
	Sound() = default;
	bool Load(const char filename[]);
	// The channel it plays on, for Stop; -1: none (not loaded, no free channel). gain: of the effects volume, 0..1;
	// pan: -1 left .. 1 right (plan soundscape: Soundscape::playAt).
	int Play(float gain = 1.f, float pan = 0.f) const;
	static void Stop(int channel); // -1: nothing
	[[nodiscard]] static bool Playing(int channel); // -1: false
};

// Looped background music (OGG), one file at a time (plan zone-music), at the music volume. The game has one, from the
// title to its end, so a track fades into the next one across the menus and the games (plan map-music).
class Music : AudioUser {
  private:
	std::string wanted; // the file asked for last
	std::string loaded; // the file last tried in the mixer's music decoder
	std::string fallback; // played for a file that can't be opened; empty: silence
	std::string playing; // the file in the decoder: loaded or fallback; empty: neither opened

  public:
	Music() = default;
	explicit Music(std::string fallback) : fallback(std::move(fallback)) {}
	~Music();
	// Each frame: the file playing goes on; another fades the one playing out, then fades in, looped; empty: silence
	// after the fade-out. The fades move by Audio::Update.
	void Play(const std::string& filename);
	[[nodiscard]] const std::string& Wanted() const { return wanted; } // the file asked for last, playing or not
	[[nodiscard]] const std::string& Playing() const { return playing; }
};

// A looped background sound on a reserved channel of its own (Mixer::RESERVED; plan soundscape: one per ambience
// layer), at the effects volume.
class Ambience : AudioUser {
  private:
	int channel; // reserved: 0 to Mixer::RESERVED - 1
	std::vector<unsigned char> clip; // a .wav loop, which its channel reads while it plays
	std::string playing; // the file looping now

  public:
	explicit Ambience(int channel) : channel(channel) {}
	~Ambience();
	// Fades the file in, looped (.wav loaded whole, .ogg decoded as it plays, from where it was silenced last); the one
	// already playing goes on, at `gain` of the effects volume (plan rain: the rain's level by how much falls). Empty:
	// silence. The fades move by Audio::Update.
	void Play(const std::string& filename, float gain = 1.f);
};

// Music and effects volume, 0-100 each (Options > Sound).
namespace Audio {
void SetVolumes(int music, int effects);
// Steps every fade of the mixer (Mixer::Update), once per frame (the Soundscape's update).
void Update();
// Closes the audio device (its thread ends), keeps the mixer: sounds still play, unheard. For a scenario batch,
// before it forks (Scenario::loadBatch).
void CloseDevice();
} // namespace Audio

#endif
