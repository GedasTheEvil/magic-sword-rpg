# Soundscape: music, layered ambience and positional one-shots on the mixer

Status: solved 2026-12-20. Was: draft 2026-12-20, size M, needs nothing first.

## Problem

Three drafts ([map-music](../map-music.feature.draft.opus.md), [nature-ambience](../nature-ambience.feature.draft.opus.md),
[animal-sounds](../animal-sounds.feature.draft.opus.md)) each need the same audio layer, which is missing:

* `Ambience` uses one reserved channel (`AMBIENCE_CHANNEL = 0`, `sound.cpp`; `RESERVED = 1`, `mixer.h`); only rain
  uses it (`exploration.cpp`). A nature bed would replace the rain instead of layering.
* `Music` (`sound.h`) has no caller. `Music::Play` and `Ambience::Play` both step the mixer's fades (stepped twice
  in one frame when both run).
* 8 channels, no pan, no distance gain. animal-sounds names `Mix_SetPanning`: no SDL_mixer here.
* Each owner loads its own clips (`fight.cpp`, `party_move.cpp`).

## Plan

* Mixer: per-channel L/R gain (pan), `Mixer::Play(..., gain, pan)`; `RESERVED` channels for music + 3 ambience layers
  (bed, water, rain); fades stepped once in `Mixer::Update`.
* `src/game/soundscape.{h,cpp}`: owns the music, the ambience layers and positional one-shots
  (`playAt(pos, clip)`: gain and pan from the listener, a cap on simultaneous one-shots); driven once per frame from
  `Exploration::updateWorld`; rain moves onto its layer.
* Pure choosers in rules/world, unit-tested: distance to gain/pan, the layer gains (by surface, hour, weather), the
  track by map (needs the map's `music` line: [map-common](map-common.tooling.md), or a default until then).
* No audible change: rain and the fight sounds as before (`--no-sound` runs unchanged).

Benefits: map-music, nature-ambience, animal-sounds; later monster-spell sounds.

## As built

* Mixer (`src/audio/mixer.*`): `Mixer::Play(..., pan)`; `panGains` (a balance: centred is 1 and 1, as before pans)
  and `panClip` scale the left and right samples of a panned play's copy (the channel keeps it for a loop). Clips are
  now float samples at the device's rate and channels (`Spec()`), so a pan is a multiply. `RESERVED = 3` (the ambience
  layers bed, water, rain on channels 0-2), `CHANNELS = 10`: the effects keep their 7. The music keeps its own stream
  (no channel needed). `Music::Play` and `Ambience::Play` no longer step the fades; `Audio::Update` does, once per
  frame, from the Soundscape; `FadeOutMusic` no longer steps every fade. `Ambience(channel)` takes its layer's channel;
  `Music::Play("")` no longer tries to load an empty file.
* `src/game/soundscape.{h,cpp}`: `Soundscape::update(Frame)` (steps the mixer, the music track, the three layers) and
  `playAt(sound, x, z, gain)` (gain and pan from the last frame's listener, `MAX_ONE_SHOTS = 4` at once). Driven from
  `Exploration::updateSoundscape` (was `updateWeatherSound`) in `updateWorld`; rain is the Rain layer.
* `src/rules/soundscape_mix.*`: `heardFrom` (full within 3 m, squared fall to silence at 40 m; pan = sine of the
  bearing x 0.8), `layerGains` (rain as before: outdoors, not snow, `falling`; water while the party wades; bed indoors
  1, outdoors 1 by day / 0.6 at night with an hour's ramp at dawn and dusk, hushed by rain), `musicTrack` /
  `ambienceBed` from the map header (`media/sounds/music/<id>.ogg`, `media/sounds/nature/<id>.wav`; none without a
  line). No map has the lines and no water loop exists yet, so only the rain sounds, as before.
* Tests: `tests/unit/soundscape_mix_test.cpp`; `mixer_test.cpp` (pan gains, panClip, the reserved layers, one Update
  stepping every fade).
* Left out: the fight and move sounds keep loading their own clips and play centred (no audible change); animal-sounds
  and monster-spell sounds will be the first `playAt` callers.
