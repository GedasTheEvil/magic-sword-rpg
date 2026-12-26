# Music: one soundtrack per map, free medieval, Baltic, Slavic and dungeon tracks

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-19, size M, prio high, needs [soundscape](soundscape.tooling.md), [map-common](map-common.tooling.md) first.

## Idea

The game plays no music today: `Music` (src/audio/sound.h, from dungeon-crawl's plan zone-music) has no caller, and
`media/sounds/music/menu.ogg` is dungeon-crawl's Egyptian track. As in dungeon-crawl (its plan zone-music, solved;
read it first: the licence research and `tools/audio/zone_music.py` that fetched the tracks), find free tracks on
the internet and give each map one soundtrack (the user, 2026-12-19).

Wanted: semi-ambient, calm, looping well, not tavern jigs. Two tracks of each type, plus 3 or 4 for dungeons:

* Medieval (2): Germanic, the Order's lands; also a fallback.
* Baltic (2): Pagirys and the Baltic villages; kanklės, kokle, kantele (the Baltic psaltery family), drones, a
  sutartinė feel.
* Slavic (2): the Slavic lands; gusli, flutes, hurdy-gurdy, drones.
* Dungeon (3 or 4): caves, crypts, the bat cave.
* The main menu: one of these (a Baltic one), replacing dungeon-crawl's Egyptian `menu.ogg`.

## Plan

* Map line `music <file>` (without `.ogg`) in `region.map` / `indoor.map` (docs/level-format.md); a map with no line
  plays a default by kind (region: `medieval_1`, indoor: `dungeon_1`); a missing file: the fallback, one log line.
  Pagirys `baltic_1`, the bat cave `dungeon_1`; test maps none.
* Call `Music::Play` each update with the map's track (it already fades between files); the main menu plays `menu`.
  Entering a house keeps the region's track; a dungeon switches. Volume: `settings.sound.music`; `--no-sound` silent.
* Unit test: the track choice (map line, default by kind, menu, missing → fallback) as a pure function.
* Files: `media/sounds/music/<type>_<n>.ogg` (`medieval_1`, `baltic_1`, `slavic_1`, `dungeon_1`, ...), fetched and
  converted by a `tools/audio/map_music.py` with a table (url, author, licence), which writes
  `media/sounds/music/CREDITS.md` (the dungeon-crawl pattern). Drop the dungeon-crawl tracks not used.
* Credits: CC-BY tracks need their line in the credits page (plan [credits](credits.feature.md)).
* docs/development.md (media/sounds line), design.md: a Music line (one track per map, the types).

## Decisions (2026-12-26)

* CC0 only (the user, 2026-12-23): no CC-BY or OGA-BY track was taken.
* Kernavė (mixed peoples) and Medvėgalis share `baltic_2`; Ritterburg `medieval_1`, Belozersk `slavic_1`, the bog cave
  `dungeon_2`, the fire proving grounds `dungeon_3`. `medieval_2` and `slavic_2` have no map yet.
* The Baltic tracks are Finnish kantele and drone (Aanimaisema-tiimi): the same family as the kanklės, no Lithuanian
  recording. Slavic: nothing CC0 found; both are stand-ins, marked so in CREDITS.md.
* An indoor map without a line takes its exit region's track first (map-common), only then `dungeon_1`; `music none` is
  silence and not the default.
* The main menu over a game keeps the map's track; `menu` is the title's and the creation's.
* The tracks were chosen by the authors' words and by measures (length, loudness, seams), not heard.
* To hear them: `python3 tools/audio/map_music.py play` (`--all`: the runners-up too).

## Licences

Committable only (the repo is public): CC0 first, CC-BY / OGA-BY with a credit. No NC/ND, no Pixabay licence (no
standalone redistribution), no AI-generated tracks (Suno etc.), unless the user decides otherwise. Check the licence
on each track's own page.

## Candidates (web search 2026-12-19, not heard: the user's ear decides)

Medieval, CC0, OpenGameArt:
* RandomMind "Medieval: The Old Tower Inn" (calm, full + loop) <https://opengameart.org/content/medieval-the-old-tower-inn>
* RandomMind "Medieval: Harvest Season", "The Bard's Tale" (collection "CC0 - Calm / Relaxing Music",
  <https://opengameart.org/content/cc0-calm-relaxing-music>, also "Peasant Theme", "Calm Ambient 1-3", "Within The
  Abandoned Castle")
* Umplix "Medieval Theme" (lute, recorder) <https://opengameart.org/content/medieval-theme>
* RandomMind "King's Feast", "Minstrel Dance", "Market Day" are livelier: for a town later, not a map bed.

Dungeon:
* yd "Dungeon Ambience" (CC0) <https://opengameart.org/content/dungeon-ambience>
* Paul Wortmann "Dark Cavern Ambient" (CC0, a loop version) <https://opengameart.org/content/dark-cavern-ambient>
* Brandon75689 "Cave Theme" (CC0 / OGA-BY) <https://opengameart.org/content/cave-theme>
* cynicmusic "Mysterious Ambience (song21)" (CC0 among others) <https://opengameart.org/content/mysterious-ambience-song21>
* vandalorum "Dark Dungeon Music" (CC-BY, credit) <https://opengameart.org/content/dark-dungeon-music>
* Collection "Dark Fantasy" (mixed licences: check each) <https://opengameart.org/content/dark-fantasy>
* Dungeon-crawl's own tracks (CC0, already fetched there): "Forgoten tomb ambience", "Cave 2" (HoliznaCC0), "Dark
  Cavern Ambient" (same as above).

Baltic and Slavic: the hard part. No CC0 track named Baltic or Slavic turned up; Pixabay has many (licence: avoid)
and paid packs exist (GamingLoops "Land of Wolves", BLACKMID "Viking Pagan Nordic Music"). Where to look:
* Openverse (<https://openverse.org>, audio: Jamendo, Freesound, Wikimedia Commons) for kanklės, kankles, kokle,
  kantele, kannel, gusli, hurdy-gurdy, sutartinės; Freesound CC0 kanklės / kantele recordings, long enough or
  loopable.
* Wikimedia Commons and archive.org: folk recordings and netlabels; check the performer's and the recording's
  rights, not only the tune's (an old folk tune is public domain, a recording of it is not by that).
* Free Music Archive and ccMixter by tag (folk, ambient, Lithuanian, Latvian, Russian, Polish), CC-BY only.
* Kevin MacLeod (incompetech, CC-BY): calm folk or "world" pieces, as a stand-in.
* OpenGameArt "Ambient/loading screen game music Pack" (SpringySpringo, CC0) for a drone-like bed.
* Not found free and committable: say so to the user with the best paid or stand-in options; do not ship a weak
  match without asking. A Baltic or Slavic slot may stay on a medieval stand-in until the user picks.

## Play-test

* `python3 tools/audio/map_music.py play --all`: every slot's track and its runner-up, `q` for the next: keep or swap each.
* `bin/game --play tests/play/map-music.txt`: the main menu plays its track; a new game in Pagirys fades to the
  Baltic track; enter a house: it goes on.
* `bin/game --play tests/play/map-music.cave.txt`: F into the bat cave: it fades to the dungeon track; out: back.
* Options > Sound > Music volume 0: silent; up again: back.
