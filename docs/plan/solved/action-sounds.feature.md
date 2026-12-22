# In-game action sounds: drinking, learning a spell, mixing a potion and more

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-21, size M, prio low, needs nothing first.

## Idea

The party's own actions are silent outside the fight: drinking a potion, learning a spell, brewing in the grid. Each
action gets a short sound so it is clear that it worked (the user, 2026-12-21). The fight already has its sounds
(`game/fight.cpp`: swing, hit, release, cast, spell hit, coins); this plan does the same for the rest.

Found so far: `media/sounds/items/alchemy/potion_drink.wav` and `media/sounds/ui/page_turn.wav` are in `media/` but
nothing plays them; `items/food/meat_eat.wav` comes from dungeon-crawl.

## Plan

* Sounds, one short one-shot each (on the mixer's sound channel, not positional; `--no-sound` stays silent):
  * Drinking a potion (on the doll or by its key): `potion_drink.wav`.
  * Learning a spell, from a book or a rune stone (`learnSpell`): one generic sound for every school, a bright chime
    or a rising shimmer; no character voice (MM's "yes"): voices would be a voice set per character, a plan of their
    own (the user, 2026-12-21). A failed learn (already known, skill too low) gets a dull "no" sound.
  * Mixing a potion in the grid (`brew`, `DropOn::Mix`): glass clinks with a bubble. The explosion of a bad mix
    (plan alchemy-base): a pop or blast, its loudness by its tier.
  * More ideas (the implementer picks those that are cheap): picking up and dropping an item in the grid, equipping
    (metal vs cloth, from the item's kind), the spellbook opened or a page turned (`page_turn.wav`), eating food
    (`meat_eat.wav`), gold received outside the fight, a cast refused (not enough mana), a buff that ends.
* Source: synthesized in a script as `tools/audio/weather.py` and `footsteps.py` do (no samples, fixed seed; e.g.
  `tools/audio/actions.py` writing to `media/sounds/items/...` and `media/sounds/ui/`), or a free pack with its
  licence noted (for the [credits](credits.feature.md) page). Media groups: `tools/media_check.py`.
* Code: one place loads them (as `Fight` loads its own), the rules return an event the game layer plays (the rules
  stay free of audio, as `FightEvent`). Unit test: the rule hands out the right event (drink, learn, learn refused,
  brew, explosion).
* Where is X: a row for the action sounds.

Decided (2026-12-22):

* One drinking sound for every colour.
* All sounds synthesized by `tools/audio/actions.py` (a fixed seed per sound), none downloaded. The old
  `potion_drink.wav` is replaced by a synthesized one: it came from dungeon-crawl in another format (ADPCM) than its
  scripts write, and no script or note there says where it is from.
* From "more ideas": picking up, putting down and putting on an item (cloth or metal, `wornAsMetal`), opening the
  spellbook, a refused cast (a fizzle). A click on a portrait, a grid or nowhere is the same "put down".
* The dull "no" is also heard for every other refused drop (an item not worn, no room, an unconscious brewer).
* The event comes with the drop's text (`Dropped`: the text and an `ActionEvent`); `ActionSounds` loads and plays them.
* Loudness: the files' levels are set in the script against the fight's (the loudest 50 ms above 300 Hz: the fight's
  about -17 dB, drinking and learning -17, brewing -18, the "no" -20, items -19 to -24, footsteps -21 to -29), all
  played at the fight's gain 0.7; the explosion -13 at 0.4 (no tier) to 1 (grandmaster). The Options' effects volume
  covers them all.

Left out: turning a page in the spellbook, eating food, gold received outside the fight, a buff that ends, an oil put
on a weapon (silent).

Nobody has listened to the sounds yet: they were checked by numbers and spectrograms only. The play-test is the first
hearing; a sound that is wrong is changed in its function in the script.

## Play-test

* `bin/game --play tests/play/action-sounds.txt` (Eglė's screen): drag the Healing potion onto the doll: cork and gulps.
  Drag a Sparks rune stone (blue wind) onto the doll: a rising chime; the second one: a dull "no".
* Drag the bilberry onto the empty bottle: clinks and bubbles. Drag one essence onto the other: the explosion.
* Drag the cloak, then the dagger onto the doll (cloth, metal); lay an item elsewhere in the grid (up, down).
* Escape, then C: the book opens. On the air bookmark click Feather Fall, then at once C and Feather Fall again: the
  second cast fizzles.
* Judge the levels against the footsteps and a fight.
