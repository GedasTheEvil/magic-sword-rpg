// The audio mixer on SDL3 streams (plan sdl3-audio): the fades' gain ramps and the channels' bookkeeping, on the
// dummy driver (silent); the pans and the reserved ambience layers (plan soundscape).
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_timer.h>
#include "../../external/doctest/doctest.h"
#include "../../src/audio/mixer.h"
#include "../../src/audio/sound.h"
#include "../../src/core/paths.h"
#include <cstring>
#include <vector>

namespace {
// The dummy driver plays nothing out loud; the hint is read when the audio subsystem starts (the Mixer).
Mixer& silentMixer() {
	SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
	static Mixer mixer;
	return mixer;
}

// Seconds of silence in the device format: long enough to stay queued for the whole test.
Clip silence(const Mixer& mixer, int seconds) {
	const SDL_AudioSpec& spec = mixer.Spec();
	return Clip(static_cast<size_t>(SDL_AUDIO_FRAMESIZE(spec) * spec.freq * seconds), 0);
}

void haltAll(Mixer& mixer) {
	for (int channel = 0; channel < Mixer::CHANNELS; channel++)
		mixer.Halt(channel);
}
} // namespace

TEST_CASE("GainRamp: a straight line from one level to another, steady before and after") {
	const GainRamp ramp{.from = 0.f, .to = 1.f, .startMs = 1000, .durationMs = 1500};
	CHECK(ramp.At(0) == doctest::Approx(0.f));
	CHECK(ramp.At(1000) == doctest::Approx(0.f));
	CHECK(ramp.At(1750) == doctest::Approx(0.5f));
	CHECK_FALSE(ramp.Done(2499));
	CHECK(ramp.Done(2500));
	CHECK(ramp.At(2500) == doctest::Approx(1.f));
	CHECK(ramp.At(9000) == doctest::Approx(1.f));
	const GainRamp out{.from = 0.8f, .to = 0.f, .startMs = 0, .durationMs = 1000};
	CHECK(out.At(250) == doctest::Approx(0.6f));
	const GainRamp none{.from = 0.3f, .to = 0.7f, .startMs = 50, .durationMs = 0};
	CHECK(none.Done(50));
	CHECK(none.At(50) == doctest::Approx(0.7f));
}

TEST_CASE("Mixer: an effect takes the first free channel past the reserved one, none free gives -1") {
	Mixer& mixer = silentMixer();
	REQUIRE(mixer.Open());
	haltAll(mixer);
	const Clip clip = silence(mixer, 5);
	for (int expected = Mixer::RESERVED; expected < Mixer::CHANNELS; expected++)
		CHECK(mixer.Play(clip, -1, 1.f, false, 0, 0) == expected);
	CHECK(mixer.Play(clip, -1, 1.f, false, 0, 0) == -1);
	CHECK_FALSE(mixer.Playing(0));

	const int freed = Mixer::RESERVED;
	mixer.Halt(freed);
	CHECK_FALSE(mixer.Playing(freed));
	CHECK(mixer.Play(clip, -1, 1.f, false, 0, 0) == freed);
	// The reserved channel plays only when asked for by number.
	CHECK(mixer.Play(clip, 0, 1.f, false, 0, 0) == 0);
	CHECK(mixer.Playing(0));
	CHECK(mixer.Play(Clip(), -1, 1.f, false, 0, 0) == -1); // nothing loaded
	mixer.Halt(-1); // nothing
	haltAll(mixer);
	for (int channel = 0; channel < Mixer::CHANNELS; channel++)
		CHECK_FALSE(mixer.Playing(channel));
}

TEST_CASE("Mixer: a looped clip plays until halted, even a short one") {
	Mixer& mixer = silentMixer();
	REQUIRE(mixer.Open());
	haltAll(mixer);
	const Clip shortClip(static_cast<size_t>(SDL_AUDIO_FRAMESIZE(mixer.Spec())), 0); // one frame
	CHECK(mixer.Play(shortClip, 0, 1.f, true, 0, 0) == 0);
	SDL_Delay(100); // the dummy device pulls the frame many times over
	CHECK(mixer.Playing(0));
	mixer.Halt(0);
	CHECK_FALSE(mixer.Playing(0));
}

TEST_CASE("Mixer: a channel's gain is its volume times its fade, stepped by Update") {
	Mixer& mixer = silentMixer();
	REQUIRE(mixer.Open());
	haltAll(mixer);
	mixer.Update(0);
	const Clip clip = silence(mixer, 5);
	const int channel = mixer.Play(clip, -1, 0.8f, false, 1000, 0);
	REQUIRE(channel >= 0);
	CHECK(mixer.Gain(channel) == doctest::Approx(0.f));
	mixer.Update(500);
	CHECK(mixer.Gain(channel) == doctest::Approx(0.4f));
	mixer.Update(1000);
	CHECK(mixer.Gain(channel) == doctest::Approx(0.8f));
	mixer.SetVolume(-1, 0.5f); // Options: every channel at once
	CHECK(mixer.Gain(channel) == doctest::Approx(0.5f));
	// A new play on the channel leaves no volume behind.
	CHECK(mixer.Play(clip, channel, 0.25f, false, 0, 1000) == channel);
	CHECK(mixer.Gain(channel) == doctest::Approx(0.25f));
	CHECK(mixer.Play(clip, Mixer::CHANNELS, 1.f, false, 0, 0) == -1); // no such channel
	haltAll(mixer);
}

TEST_CASE("Mixer: the music fades in, follows its volume, fades out and stops") {
	Mixer& mixer = silentMixer();
	REQUIRE(mixer.Open());
	mixer.Update(0);
	CHECK_FALSE(mixer.LoadMusic(MEDIA_DIR "sounds/music/no_such_track.ogg"));
	REQUIRE(mixer.LoadMusic(MEDIA_DIR "sounds/music/menu.ogg"));
	CHECK_FALSE(mixer.MusicPlaying());
	mixer.SetMusicVolume(0.5f);
	mixer.FadeInMusic(1500, 0);
	CHECK(mixer.MusicPlaying());
	CHECK(mixer.MusicGain() == doctest::Approx(0.f));
	mixer.Update(750);
	CHECK(mixer.MusicGain() == doctest::Approx(0.25f));
	mixer.Update(1500);
	CHECK(mixer.MusicGain() == doctest::Approx(0.5f));
	mixer.SetMusicVolume(1.f);
	CHECK(mixer.MusicGain() == doctest::Approx(1.f));

	mixer.FadeOutMusic(1500, 2000);
	mixer.Update(2750);
	CHECK(mixer.MusicPlaying()); // until the fade ends
	CHECK(mixer.MusicGain() == doctest::Approx(0.5f));
	mixer.Update(3500);
	CHECK_FALSE(mixer.MusicPlaying());

	// A fade-out cut short by a fade-in: back from silence.
	mixer.FadeInMusic(1000, 4000);
	mixer.FadeOutMusic(1000, 4500); // from half way up, down over a second
	mixer.Update(4750);
	CHECK(mixer.MusicGain() == doctest::Approx(0.375f));
	mixer.HaltMusic();
	CHECK_FALSE(mixer.MusicPlaying());
}

TEST_CASE("Mixer: a pan's gains, centred as unpanned, clamped past the sides") {
	CHECK(panGains(0.f).left == doctest::Approx(1.f));
	CHECK(panGains(0.f).right == doctest::Approx(1.f));
	CHECK(panGains(-1.f).left == doctest::Approx(1.f));
	CHECK(panGains(-1.f).right == doctest::Approx(0.f));
	CHECK(panGains(0.5f).left == doctest::Approx(0.5f));
	CHECK(panGains(0.5f).right == doctest::Approx(1.f));
	CHECK(panGains(3.f).left == doctest::Approx(0.f));
	CHECK(panGains(3.f).right == doctest::Approx(1.f));
}

TEST_CASE("Mixer: panClip scales the left and right samples, mono and the centre stay") {
	const auto clipOf = [](const std::vector<float>& samples) {
		Clip clip(samples.size() * sizeof(float));
		std::memcpy(clip.data(), samples.data(), clip.size());
		return clip;
	};
	const auto samplesOf = [](const Clip& clip) {
		std::vector<float> samples(clip.size() / sizeof(float));
		std::memcpy(samples.data(), clip.data(), clip.size());
		return samples;
	};
	Clip stereo = clipOf({1.f, 1.f, 0.5f, -0.5f});
	panClip(stereo, 2, 0.25f); // right of centre: the left side quieter
	CHECK(samplesOf(stereo) == std::vector<float>{0.75f, 1.f, 0.375f, -0.5f});
	Clip mono = clipOf({1.f, 1.f});
	panClip(mono, 1, -1.f);
	CHECK(samplesOf(mono) == std::vector<float>{1.f, 1.f});
	Clip surround = clipOf({1.f, 1.f, 1.f, 1.f, 1.f, 1.f}); // FL FR FC LFE BL BR
	panClip(surround, 6, -1.f);
	CHECK(samplesOf(surround) == std::vector<float>{1.f, 0.f, 1.f, 1.f, 1.f, 0.f});
}

TEST_CASE("Mixer: the ambience layers' channels are reserved, the effects keep seven") {
	CHECK(Mixer::RESERVED == 9);
	CHECK(Mixer::CHANNELS - Mixer::RESERVED == 7);
	Mixer& mixer = silentMixer();
	REQUIRE(mixer.Open());
	haltAll(mixer);
	const Clip clip = silence(mixer, 5);
	CHECK(mixer.Play(clip, -1, 1.f, false, 0, 0, -0.5f) == Mixer::RESERVED); // a panned effect: the first free one
	for (int layer = 0; layer < Mixer::RESERVED; layer++)
		CHECK_FALSE(mixer.Playing(layer));
	haltAll(mixer);
}

TEST_CASE("Mixer: one Update steps every fade, the layers' and the music's, to its time") {
	Mixer& mixer = silentMixer();
	REQUIRE(mixer.Open());
	haltAll(mixer);
	mixer.SetVolume(-1, 1.f);
	mixer.SetMusicVolume(1.f);
	mixer.Update(10000);
	const Clip clip = silence(mixer, 5);
	REQUIRE(mixer.Play(clip, 0, 1.f, true, 1000, 10000) == 0);
	REQUIRE(mixer.Play(clip, 2, 0.5f, true, 2000, 10000) == 2);
	REQUIRE(mixer.LoadMusic(MEDIA_DIR "sounds/music/menu.ogg"));
	mixer.FadeInMusic(1000, 10000);
	mixer.Update(10500);
	CHECK(mixer.Gain(0) == doctest::Approx(0.5f));
	CHECK(mixer.Gain(2) == doctest::Approx(0.125f));
	CHECK(mixer.MusicGain() == doctest::Approx(0.5f));
	// A fade-out asked for between updates moves with the next one only.
	mixer.FadeOutMusic(1000, 10500);
	CHECK(mixer.MusicGain() == doctest::Approx(0.5f));
	mixer.Update(11000);
	CHECK(mixer.MusicGain() == doctest::Approx(0.25f));
	CHECK(mixer.Gain(0) == doctest::Approx(1.f));
	mixer.Update(11500);
	CHECK_FALSE(mixer.MusicPlaying());
	haltAll(mixer);
}

TEST_CASE("nature-ambience: a layer's ogg loops on its channel until halted, a clip can follow it") {
	Mixer& mixer = silentMixer();
	REQUIRE(mixer.Open());
	haltAll(mixer);
	mixer.Update(0);
	const std::string loop = MEDIA_DIR "sounds/nature/river.ogg";
	CHECK_FALSE(mixer.PlayLoop(MEDIA_DIR "sounds/nature/no_such_loop.ogg", 1, 1.f, 0, 0));
	CHECK_FALSE(mixer.Playing(1));
	REQUIRE(mixer.PlayLoop(loop, 1, 0.8f, 1000, 0));
	mixer.Update(500);
	CHECK(mixer.Gain(1) == doctest::Approx(0.4f));
	SDL_Delay(50); // the dummy device pulls it
	CHECK(mixer.Playing(1));
	mixer.Halt(1);
	CHECK_FALSE(mixer.Playing(1));
	REQUIRE(mixer.PlayLoop(loop, 1, 0.8f, 0, 0)); // on from there
	CHECK(mixer.Playing(1));
	const Clip clip = silence(mixer, 5);
	CHECK(mixer.Play(clip, 1, 1.f, false, 0, 0) == 1);
	CHECK(mixer.Playing(1));
	haltAll(mixer);
}

TEST_CASE("map-music: a missing track plays the fallback, an empty name silence, the wanted one is kept") {
	silentMixer(); // the dummy driver's hint
	const std::string menu = MEDIA_DIR "sounds/music/menu.ogg", other = MEDIA_DIR "sounds/music/dungeon_1.ogg";
	const std::string missing = MEDIA_DIR "sounds/music/no_such_track.ogg";
	{
		Music music(menu);
		music.Play(other);
		CHECK(music.Playing() == other);
		music.Play(other); // each frame: it goes on
		CHECK(music.Playing() == other);
	}
	{
		Music music(menu);
		music.Play(missing);
		CHECK(music.Playing() == menu);
		CHECK(music.Wanted() == missing);
	}
	{
		Music music;
		music.Play(missing);
		CHECK(music.Playing().empty());
	}
	Music music(menu);
	music.Play("");
	CHECK(music.Playing().empty());
}
