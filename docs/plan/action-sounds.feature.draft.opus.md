# In-game action sounds: drinking, learning a spell, mixing a potion and more

Status: draft 2026-12-21, size M, prio low, needs nothing first.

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
  licence noted (for the [credits](credits.feature.draft.sonet.md) page). Media groups: `tools/media_check.py`.
* Code: one place loads them (as `Fight` loads its own), the rules return an event the game layer plays (the rules
  stay free of audio, as `FightEvent`). Unit test: the rule hands out the right event (drink, learn, learn refused,
  brew, explosion).
* Where is X: a row for the action sounds.

Open points:

* A sound per potion colour or one for all.
* How loud against the footsteps and the music (the mixer's gains).

## Play-test

* `bin/game --play tests/play/action-sounds.txt` (a character with a potion, a reagent, an empty bottle and a spell
  book): drink the potion, hear it; read the book, hear the learn chime; read it again, hear the "no".
* Mix a reagent on the bottle: clink and bubble; mix a bad pair: the explosion.
