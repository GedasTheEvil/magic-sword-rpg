# Animal sounds: the farm, the birds, the forest

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-19, size M, prio low, needs [soundscape](soundscape.tooling.md) first.

## Idea

The village animals (plan [village-animals](village-animals.feature.md)) are silent: design.md Monsters says
"no animal sounds yet". Each kind should now and then make its sound while idle, heard by distance, so the yard and the
meadow sound alive: a cow lows, a goat bleats, a dog barks, hens cluck, crows caw, sparrows chirp.

The user, 2026-12-26, wants it kept as a plan with the newer animals in it. On maps today and silent too: horses (a snort,
a whinny), donkeys (a bray). Still drafts; each gets its sounds here if it exists by then, else its own plan adds them:
the bull (plan [bull](../bull.feature.draft.opus.md): a deep bellow), deer, stag and fox
([forest-wildlife](../forest-wildlife.feature.draft.opus.md): a hind's alarm bark, a stag's roar in autumn, a fox's bark).
Wolves have attack, death and notice sounds; idle they howl far off, rarely, at night.

## Plan

* Sounds per kind in `media/sounds/monsters/animals/` (the media group of the bat and rat sounds): `cow_idle_1.wav`,
  `cow_idle_2.wav`, ... two or three variants per kind, plus a flee sound for the timid ones (a hen's squawk, the
  crows' and sparrows' wing flutter on take-off). Source: CC0 recordings (Freesound, CC0 filter; OpenGameArt) with
  their source and licence noted, as `media/sounds/music/CREDITS.md` does for music; or synthesized in
  `tools/audio/` (birds chirp well synthesized, a cow's low hardly). The implementer picks per sound, recordings first.
* Rule (`world/monsters.*`, pure, unit-tested): an idle animal (no flee, not aloft) makes its sound at random times,
  an average gap per kind (a monsters.tsv column, e.g. `idle_sound` seconds: cows ~40 s, dogs ~25 s, hens ~8 s,
  sparrows ~5 s); a flock of one kind near each other does not all sound at once (one timer per group, or a
  minimum gap per kind across the map). Seeded random, so scenarios stay reproducible.
* Heard by distance: gain falls with the distance to the party, silent beyond ~40 m; indoors (a house, a cave) the
  outdoor animals are silent. Left/right panning by bearing if the mixer has it cheaply (`Mix_SetPanning`), else
  mono.
* Flee: a timid animal that starts fleeing plays its flee sound once; a bird that takes wing its flutter.
* Fighting back (plan [animals-fight-back](../animals-fight-back.feature.draft.opus.md)): an attack and a death sound per kind, if
  that plan is in: a dog's growl, a cow's angry low.
* Dogs: the user decided they neither bark at nor follow the party (village-animals); an idle bark now and then
  stays within that. A dog barking at the party is a later question for the user, not this plan.
* `--no-sound` and scenario runs stay silent; a scenario `expect` on the sound events (a log or a counter) if the
  runner has one, else the unit test covers the rule.
* design.md Monsters: drop "no animal sounds yet", say what they sound and when.

## Decisions (2026-12-26)

* A column `voice` in monsters.tsv: `NAME SECONDS always|day|night METRES`; one timer per NAME on the map. Hen 8 s, sparrow 5,
  crow 15 (by day only), goat 20, dog 25, laika 30, cow 40, horse 45, donkey 60; wolf 240, at night, heard 400 m (the packs
  live 200 m and more from the towns). The gaps vary from half to one and a half. The first call on a map comes earlier.
* Of a flock that scatters one cries, at most one cry in 2 s per kind.
* The rule has its own random stream: the fights' rolls stay as they were.
* No cry of flight for cows and donkeys. No attack and death sounds for farm animals: plan animals-fight-back is not in.
* Sounds: CC0 recordings from archive.org, each licence read on its own page (`media/sounds/monsters/animals/CREDITS.md`),
  their noise taken out. Synthesized: the cows' lows (the CC0 herds found have men shouting or engines in them), the
  sparrows, the wolves' far howl. The laika's whimper is the spitz's, deeper. Not from OpenGameArt or Freesound: their
  robots.txt shuts AI agents out.
* Bull, deer, stag and fox: not in the game yet, their own plans add them.
* Nobody has heard it: chosen by spectrograms and levels.

## Play-test

* `python3 tools/audio/animals.py play`: every sound in turn with its name (`q`: the next): keep or change each. The cows'
  lows first: synthesized, the likeliest to sound wrong.
* `bin/game --play tests/play/animal-sounds.txt` (the yard): hens cluck, sparrows chirp, a dog barks now and then; walk
  to the meadow north-west: the cows low and the goats bleat, louder as you come near, fainter as you leave.
* Walk at the hens: a squawk as they scatter; walk at the crows on the fields west: wings as they take off.
* Enter a house: the animals fall silent; leave: they are back.
* `bin/game --play tests/play/animal-sounds.night.txt`: wolves howl far off, some minutes apart; no birds.
