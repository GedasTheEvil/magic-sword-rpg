# Design

What the game is, and the decisions taken so far. The source of truth for design questions: a draft plan that
changes a decision here changes this doc in the same commit. Open questions are listed at the end; the user answers
them (a grill-me session), then the answer moves up into its section.

## Pillars

A first-person party RPG in the spirit of Might and Magic 6, 7 and 8: a wide world to walk, towns full of trainers and
shops, dungeons under it, a party that grows from four nobodies into heroes. Our own world, names, story, art and
music: the series is the inspiration for the feel and the systems, never a source of content.

* **A party of four, in first person.** The player leads four characters; the view is their shared eyes. Each has a
  class, stats, skills, gear and a portrait.
* **Real time, or turn by turn.** The world runs in real time; a key switches combat to turns, the monsters waiting
  while each character acts, and back.
* **Outdoor and indoor maps.** Open outdoor regions (terrain, towns, roads, water) and indoor maps under them
  (dungeons, caves, castles, houses), entered through doors and stairs.
* **3D monsters.** Monsters are animated 3D models (MD3), not sprites: the dungeon-crawl models first, new ones from
  Blender later.

## Party

Four characters, made at the start. To decide: classes, stats, skill ranks. See [open questions](#open-questions).

## Combat

Real time by default, a turn mode on a key. To decide: hit and damage rules, recovery times, ranged and magic, what
the turn mode freezes. See [open questions](#open-questions).

## World

Units: metres, Y up (`EYE_HEIGHT` in `src/game/main.cpp`). Outdoor maps are heightmap terrain with placed models;
indoor maps are their own geometry. The map formats and their checker are plans
([map-format](plan/map-format.feature.draft.opus.md)).

## Monsters

Reused from dungeon-crawl (`media/models/monsters/`, textures and sounds alongside): rat (giant rat), bat (giant,
vampire), scorpion (giant, queen), camel spider (mother, tiny), cobra (giant, Apep), crocodile (Sobek), hippo (Seth),
scarab (giant, Khepri), worm (Rerek), mummy, mummy priest, Anubis (boss), baboon, Babi, egg cluster, plant, lotus,
mimic (cursed), mimic jar, ushabti. Their Egyptian names belong to that game: each gets a name of this world when it
enters the monster table, and the boss textures become the stronger tiers (MM's three tiers per monster family fit
the base, giant and boss textures).

Characters (`media/models/characters/`): archeologist, guard, hunter, guide, lector: NPCs and portrait material.
Items (`media/models/items/`): weapons, missiles, potions, chests, rings, amulets.

## Open questions

1. Party: fixed four, or hire and dismiss (MM7/8 style)? Classes and promotions (MM6/7), or races and classes (MM8)?
2. Skills: MM's four ranks (normal, expert, master, grandmaster) from trainers?
3. Movement: free (smooth) movement as MM6-8, or step-by-step on a grid?
4. Magic: schools of magic and spell books as MM, or our own system?
5. Time: a calendar with days, rest and food?
6. Setting and story: the world, its tone, the main quest.
7. Art direction: the toon ink look of dungeon-crawl, or plain lit?
8. Scope of a first playable: one town, one outdoor region, one dungeon?
