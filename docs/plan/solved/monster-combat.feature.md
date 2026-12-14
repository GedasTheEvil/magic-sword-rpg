# Monsters that move and fight, and the party fighting them

Status: solved 2026-12-14 (play-tested by the user). Was: implemented 2026-12-14, waiting for the user's play-test. Was: draft 2026-12-13, size L, needs first: [key-rebind](key-rebind.feature.md).

## Idea

The first map's quests clear rats and bats; today monsters only stand. Grilled with the user 2026-12-14: every rule is
in [design.md Combat](../../design.md#combat) (hit and damage, recovery, attacking, temper and nerve, behaviour, death,
feedback). The monster table holds MM's numbers (hp, armour, attack, damage dice, speed, xp); the Stats page computes
MM7's attack and damage (`meleeAttack`, `rangedAttack`, `armourClass` in `src/rules/character_stats.h`).
dungeon-crawl solved much of the monster side: read its solved plans before porting (monster-attack-reach,
hit-wakes-monster, monster-hitboxes, monster-kiting, paths-failures, refactor-update-monsters, kill-monster-command,
attack-timers).

Split out: [turn-mode](../turn-mode.feature.draft.opus.md) (after this),
[monster-resistances](../monster-resistances.feature.draft.opus.md) (after this; here every hit is physical and
unresisted), [classic-mouse-mode](../classic-mouse-mode.feature.draft.opus.md) (the right-click info on a monster).
Later, their own plans: monster ranged attacks, magic, loot items, healing and raising, respawn with time.

## Plan

* Tables: `monsters.tsv` gains `temper` (peaceful, territorial, hostile), `nerve` (reckless, wary, coward), `sight`
  (metres), `reach` (metres; territorial's trigger too), `gold` (dice), `flies` (bats), `wander` (radius, metres);
  weapons gain `recovery` (seconds); an unarmed row or constant. The validator checks them. Rats: peaceful, wary; giant
  and plague rats hostile; bats hostile, flying. Balance in the tables.
* Rules (`src/rules/`, GL-free, unit-tested first): the hit chance and roll (MM7's: (5 + 2A) / (5 + 2A + AC), clamped
  about 5 to 95 %), damage (dice + might bonus melee), recovery (weapon less speed bonus, at least 30 %), the xp split
  (only characters able to act: not unconscious, dead, stoned, paralysed), unconscious at 0 and dead at minus
  endurance, the temper and nerve decisions (when to turn hostile, when to flee), the whole party down.
* Monsters (`src/world/`): state per live monster (health, recovery, state: idle, wander, chase, attack, flee, home,
  dead; target); noticing by sight with line of sight or a hit, nearby ones of the kind join; peaceful ones turn
  hostile when they see their kind attacked; chase over the walkable grid (water and steep slopes block, mapcheck's
  walk), indoors over sectors; give up after about 10 s; bats fly at a height and swoop. Clips: walk, attack, hurt,
  die (model_info.h).
* Party: Q attacks the closest monster in view; a left click on a monster attacks it (free look: under the crosshair;
  fixed: under the pointer); the next ready character in party order acts, a portrait click picks the next. In reach
  melee, else a shot (a visible missile from `media/models/items/`, about 30 m, can miss), else nothing. Recovering
  portraits grey; the acting one flashes.
* Monsters attack a random conscious character in reach; damage, the hurt face; unconscious and dead per the rules.
* Death: death clip, corpse blocks nothing and stays until looted (MM6's: also after leaving the
  map and coming back); a click takes its gold into the purse and removes it; kills and corpses remembered per map
  for the session. The whole party down: fade out, wake at the first village (the
  map's start or a named spot) with 1 health each, the dead too, half the gold lost.
* Message line: hits, misses, damage, deaths, gold, experience. Sounds: dungeon-crawl's monster sounds; a swing and a
  hit sound for the party (from what exists).
* Debug: a scenario command and a debug key to respawn the map's monsters (and kill one: dungeon-crawl's
  kill-monster-command).
* Scenarios: a rat bites a character (health down, hurt face); the party kills it (xp, gold in the message line);
  peaceful rats left alone do not attack, hitting one turns the others; the party down wakes at the village.
* Resize after the split if needed; design.md Combat stays the source of the rules.

## As built

* Every point above, outdoors. Left out: indoors over sectors (no indoor map places a monster yet: the first one
  that does adds it, `Fight::enter` holds none indoors); the hurt clip (no model has one: a hit monster flashes red).
* Rules: `src/rules/combat.*`; monsters: `src/world/monsters.*` (`WalkGrid`, A* over the region's cells); the game:
  `src/game/fight.*`. Tables: `monsters.tsv` temper, nerve, sight, reach, gold, flies, wander; weapons `recovery`.
* Decisions taken (design.md Combat, As built): monsters bite only characters able to fight; a monster stops at 90 %
  of its reach; Q's cone 35 degrees, 30 m; a corpse looted by a click or Space within 3 m; wake at Pagirys's start.
* Open for the user: monsters at bite range stand low in the view, behind the party bar (the 3D view fills the window
  behind the bar, design.md UI): rats need a look down (Page Down) to be seen biting.
* Tests: `tests/unit/combat_test.cpp`, `tests/unit/monsters_test.cpp`; scenarios `tests/scenarios/monster-combat-*.txt`
  (bite and kill and loot, peaceful rats, the party down, corpses across maps and respawn).

## Play-test

* `bin/game --play tests/play/monster-combat.txt`: common rats ignore the party until one is hit, then the ones that
  saw it come and bite; giant rats rush in; Q kills them (melee near, a shot with Darius's bow from afar), the message
  line shows hits, damage, experience; a click or Space at a corpse takes its gold; a wary rat flees when low; bats
  (east, near 330 200) swoop; the whole party down fades out and wakes at Pagirys. K kills the nearest, F5 respawns.
