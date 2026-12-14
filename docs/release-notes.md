# Release notes

One section per tagged version, oldest first: the feature and bug plans solved since the tag before. Written by
`tools/plan.py` (solve, verdict) when the version drops its `-dev`, never by hand.

## 0.2.0 (2026-12-11)

Features:

* `map-outdoor`: Outdoor regions: heightmap, surface map, placed things, terrain drawing

## 0.3.0 (2026-12-11)

Features:

* `data-tables`: Monster, decor, item and enchantment tables with a validator

## 0.4.0 (2026-12-11)

Features:

* `map-indoor`: Indoor maps: sectors, rooms over rooms, textures, lights, decor

## 0.5.0 (2026-12-11)

Features:

* `first-person-movement`: Party movement with collision on terrain and in indoor maps

## 0.6.0 (2026-12-11)

Features:

* `object-collision`: Collision boxes for placed models and monsters

## 0.7.0 (2026-12-11)

Features:

* `outdoor-lighting`: Sun, sky and distance fog for outdoor maps
* `party-stats`: Party stats: characters, classes, attributes, skills

## 0.8.0 (2026-12-11)

Features:

* `party-ui`: The party bar, portraits and the RPG look of the UI

## 0.9.0 (2026-12-13)

Features:

* `inventory-screen`: Inventory screen and paper doll
* `item-skill-ranks`: Items that need a skill rank to use
* `map-links`: Doors, entrances, building screens and region travel
* `map-movers`: Moving doors and lifts, switches and keys
* `party-create`: Party creation screen
* `portraits`: Character portraits with expressions
* `unidentified-items`: Unidentified items: what they do before identifying

Bugs:

* `movement-unjoined-walls`: The party passes through a wall between sectors that do not join

## 0.10.0 (2026-12-13)

Features:

* `character-stats-page`: Character screen: the Stats page
* `right-click-info`: Info on right-click only, no hover tooltips (MM6-8)

## 0.11.0 (2026-12-13)

Features:

* `dark-character-screen`: Dark character screen: a granite sett grid, dark wood panels

## 0.12.0 (2026-12-13)

Features:

* `character-skills-page`: Character screen: the Skills page
* `forest-flora`: Forest and bog decor models: old oak, birch, spruce, reeds, dead tree

## 0.13.0 (2026-12-13)

Features:

* `village-buildings`: Village building models: log houses, smithy, tavern, granary, barn, well, altar, pier, palisade

## 0.14.0 (2026-12-14)

Features:

* `village-map`: The first region: a village at a forest edge

## 0.15.0 (2026-12-14)

Features:

* `awards-page`: Awards page on the character screen: quests done, promotions, knowledge
* `full-screen-screens`: The character and spellbook screens fill the window above the bar, no 3D view around them
* `inventory-ux`: Inventory: drink a potion on the doll, swap worn gear

## 0.16.0 (2026-12-14)

Features:

* `key-rebind`: Key rebind: A D strafe, X jumps, Space uses, Enter for the turn mode, Q attacks
* `monster-combat`: Monsters that move and fight, and the party fighting them

## 0.17.0 (2026-12-14)

Features:

* `realistic-shadows`: Realistic shadows from the lights and the sun
