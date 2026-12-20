# Soundscape: music, layered ambience and positional one-shots on the mixer

Status: draft 2026-12-20, size M, needs nothing first.

## Problem

Three drafts ([map-music](map-music.feature.draft.opus.md), [nature-ambience](nature-ambience.feature.draft.opus.md),
[animal-sounds](animal-sounds.feature.draft.opus.md)) each need the same audio layer, which is missing:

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
  track by map (needs the map's `music` line: [map-common](map-common.tooling.draft.opus.md), or a default until then).
* No audible change: rain and the fight sounds as before (`--no-sound` runs unchanged).

Benefits: map-music, nature-ambience, animal-sounds; later monster-spell sounds.
