# Design

What the game is, and the decisions taken so far. The source of truth for design questions: a draft plan that
changes a decision here changes this doc in the same commit. Open questions are listed at the end; the user answers
them (a grill-me session), then the answer moves up into its section.

## The files

One subject a file; read only the one you need.

| File | What is in it |
|---|---|
| [setting.md](design/setting.md) | the world in short, the looks of the peoples and of their buildings, the duke's sign |
| [places.md](design/places.md) | the first map; who lives and trades in Ritterburg, Medvėgalis and Belozersk; plots and stages, Vilkakalnis |
| [party.md](design/party.md) | the four characters, classes and promotions, the path, attributes, training halls, conditions, inventory |
| [skills.md](design/skills.md) | skills and ranks, who teaches them, what the ranks do, knowledge, magic guilds |
| [people.md](design/people.md) | the people's tables, the building screen, portraits, walkers, guards; hired help and quest followers |
| [combat.md](design/combat.md) | hit and damage, recovery, attacking, monsters that shoot and cast, temper, death, turn mode |
| [magic.md](design/magic.md) | the spells, learning and casting them, the spellbook, buffs, scrolls, the magic shop |
| [alchemy.md](design/alchemy.md) | the colours, mixing, elements, master and grey potions, weapon oils, foraging |
| [movement.md](design/movement.md) | walking, looking, jumping, swimming, what blocks |
| [screens.md](design/screens.md) | the game's screens and keys (their look and parts: [ui.md](ui.md)) |
| [maps.md](design/maps.md) | the map files, regions, indoor maps, movers, chests, traps, spell marks, the checker, the tools |
| [travel.md](design/travel.md) | doors and links, church and temple, bathhouse, walking and the coach, locked ways |
| [items.md](design/items.md) | the item tables, pictures and the paper doll, enchantments, broken and unidentified items |
| [trade.md](design/trade.md) | shops, prices, haggling |
| [monsters.md](design/monsters.md) | the kinds, the time of day, animals, the wild, the dungeons' dwellers |
| [quests.md](design/quests.md) | quests, stages, promotions, the duke's errand, the steward; reputation |
| [time.md](design/time.md) | the calendar, the clock, light, weather, sounds and music, the two years' reset |

## Pillars

A first-person party RPG in the spirit of Might and Magic 6, 7 and 8: a wide world to walk, towns full of trainers and
shops, dungeons under it, a party that grows from four nobodies into heroes. Our own world, names, story, art and
music: the series is the inspiration for the feel and the systems, never a source of content.

A tribute, not a continuation and not a copy: the readme and the credits say "inspired by Might and Magic", nothing
more; the name is never used in the game. From MM we take systems (attributes, skill ranks, magic schools, alchemy by
mixing, building screens, travel), never its named lore (its peoples, gods, villains, places, story).

* **A party of four, in first person.** The player leads four characters; the view is their shared eyes. Each has a
  class, stats, skills, gear and a portrait.
* **Real time, or turn by turn.** The world runs in real time; a key switches combat to turns, the monsters waiting
  while each character acts, and back.
* **Outdoor and indoor maps.** Open outdoor regions (terrain, towns, roads, water) and indoor maps under them
  (dungeons, caves, castles, houses), entered through doors and stairs.
* **3D monsters.** Monsters are animated 3D models, not sprites: the dungeon-crawl models first (MD3), new ones from
  Blender. Every new animated model is a skinned `.glb` (rule of 2026-12-15;
  [modeling.md](modeling.md#skeletal-models)).

## Art

dungeon-crawl's lighting: per-pixel point lights, normal maps on every surface, metal highlights, shadows. Never
toon shading or ink outlines (removed from the engine). Outdoors adds a sun and sky (plan outdoor-lighting).

## Open questions

1. Magic: schools of magic and spell books as MM, or our own system? (The schools a class learns: [Party](design/party.md).)
   Decided so far (the user, 2026-12-15): spells are learned from two sources. The Christian towns sell spell books
   (letters and a tongue to read them). The Baltic magic shops sell **rune stones** (rune lore to read them) for
   fire, air, water and earth at normal and expert rank, for the normal spells of spirit, mind and body (the user,
   2026-12-20) and for Cure Poison (an expert spell, the user 2026-12-15). Done: plan magic-expert.
   Mind, spirit and body from expert rank up (Cure Poison aside) come only from the Christian books; the master spells
   of every school come from books only, no stones (the user, 2026-12-27). Grandmaster ranks and Light / Dark follow the
   party's path ([The path](design/party.md#the-path)). Magic starts with the normal-rank spells of the elemental and self schools
   (the user, 2026-12-15; plan [magic-normal-spells](plan/solved/magic-normal-spells.feature.md)); Light and Dark come
   late in the game and are not refined yet. The first spells: [Magic](design/magic.md) (each magic school a class starts with brings its cheapest
   normal spell's rune stone, or book where no stone teaches it).
2. Time: how food is found or bought beyond the tavern; the seasons' look (snow, bare trees).
3. Story: the main quest, the tone of the pagan and Christian conflict; the proposals in [game-lore.md](game-lore.md).
   Decided so far (the user, 2026-12-17): the opening is the duke's letter of invitation (freedom of faith, land,
   trade, arms) to his city, the main quest's place, with an abandoned hill fort as the prize: restoring it over
   several quests is the main line's first part, the devil worshippers' first hints; their raids on the restored fort
   push the party to pick an ally, which is the path choice; the duke Vytenis (placeholder); the party starts on the road, in Laumkiemis
   ([game-lore.md](game-lore.md#the-invitation)); the world roughly the Baltic map, travel between areas taking days
   ([game-lore.md](game-lore.md#the-world)). The devil worshippers of Saturn, enemies of both sides, not mentioned at the
   beginning, met later, fought midgame, their devils the late game's focus ([game-lore.md](game-lore.md#the-devil-worshippers)). Classes take
   names by their homeland ([game-lore.md](game-lore.md#classes-and-homelands)). The fort's arc up to the path choice is decided
   (the user, 2026-12-26; [game-lore.md](game-lore.md#vilkakalnis)); open: what follows it, but for the late game's magic sword
   (the user, 2026-12-28; [game-lore.md](game-lore.md#the-magic-sword)). After the path choice the other
   side feels betrayed; it turns hostile only by its [reputation](design/quests.md#reputation) (the user, 2026-12-28)
   ([game-lore.md](game-lore.md#the-path-and-betrayal)).
4. Alchemy: the mixing rules. Decided so far (the user, 2026-12-20): [Alchemy](design/alchemy.md) (five basic colours, white
   and dark, the elements, grey, the table). Built since: the master and the grey
   mixes. Open: what grey + yellow and grey + the elements make (they explode now), the grandmaster's rare rows (plan
   alchemy-grandmaster).

## Old chapters

Where the chapters of the old single file went; code and solved plans name them.

## Setting

Now [design/setting.md](design/setting.md).

### Looks of the peoples

Now [design/setting.md](design/setting.md#looks-of-the-peoples).

### Buildings of the peoples

Now [design/setting.md](design/setting.md#buildings-of-the-peoples).

## First map

Now [design/places.md](design/places.md#first-map).

## Alchemy

Now [design/alchemy.md](design/alchemy.md).

## Party

Now [design/party.md](design/party.md); skills, knowledge, guilds: [design/skills.md](design/skills.md).

### Hired help

Now [design/people.md](design/people.md#hired-help).

## Combat

Now [design/combat.md](design/combat.md).

## Magic

Now [design/magic.md](design/magic.md).

## Movement

Now [design/movement.md](design/movement.md).

## UI

Now [design/screens.md](design/screens.md).

## World

Now [design/maps.md](design/maps.md).

## Maps

Now [design/maps.md](design/maps.md); links, church, bathhouse, coach, locked ways: [design/travel.md](design/travel.md); plots, Vilkakalnis: [design/places.md](design/places.md).

## Items

Now [design/items.md](design/items.md).

## Monsters

Now [design/monsters.md](design/monsters.md).

## People

Now [design/people.md](design/people.md).

## Quests

Now [design/quests.md](design/quests.md).

## Reputation

Now [design/quests.md](design/quests.md#reputation).

## Trade

Now [design/trade.md](design/trade.md).

## Time

Now [design/time.md](design/time.md).

### Reset

Now [design/time.md](design/time.md#reset).
