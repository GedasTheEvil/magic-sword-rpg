# A fight simulator: how often a party wins a dungeon, where it loses, how many rests it needs

Status: solved 2026-12-28. Was: draft 2026-12-28, size M, needs nothing first.

## Problem

Plans bog-cave, fire-proving-grounds and bandit-camp each wrote a fight simulation to tune their map and threw it away;
`tools/balance.py` gives only an estimate (wear). Four lairs and three proving grounds are to come. The user asked for a tool.

## Plan

* `tools/fight_sim.py MAP`, on `bin/fightsim` (`tools/fightsim/`, as `tools/balance.py` on `bin/balance`): the game's `FightState` on
  any shipped indoor map, a simple bot, a seed a try, on a few cores through the load gate. Outdoor regions: not.
* The fights and their order from the map (`src/world/fight_order.h`): lines in one sector or within 8 m on foot, by the way from the entrance.
* The party from a play script by the game's own setup, moved out of `src/game/scenario.cpp` to `src/rules/party_script.h`; else
  the plain party of the balance report. A warning when its skills cost more points than its level gives.
* It reports, it does not judge. Its tests hold no win rate.

## Built

* Every door open from the start, spell marks struck, no traps: the simple assumption (the tool's help).
* `Sector::contains` first asks the sector's box: the same answers, a fight indoors two to three times as fast (the game's too).
* Against bandit-camp's throwaway (200 seeds, the same party): the den, rested, 200 won in both; the den without magic 197 (it had 185);
  the whole cave 184 won, 16 lost, none unfinished (174, 20 and 6). Two faults of the throwaway's bot made the difference: it stood still under the
  arrows of an archer over 22 m off, and before an enemy between 2 and 3 m away that did not come closer.
