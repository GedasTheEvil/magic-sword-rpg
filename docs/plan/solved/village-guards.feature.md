# Village guards: Baltic hunters with bow, axe and fur

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs nothing first.

## Idea

The user, 2026-12-20: villages have guards. A Baltic village's are hunters: a bow, an axe, fur armour. The other
peoples' guards (Germanic, Slavic) come with their towns' plans, the same way.

## Plan

* A guard model (MPFB human, skinned `.glb`, docs/modeling.md): a fur coat or cape over a linen shirt, a fur cap, a bow
  on the back or in hand, an axe at the belt. Clips walk, idle, `att` (axe), a ranged clip (the bow), die. The
  villagers' look ([Looks of the peoples](../../design.md#looks-of-the-peoples)).
* Laumkiemis: two or three guards (`npcs.tsv` walkers, Lithuanian names of our own), one at each road into the
  village, one walking the street. A shared talk file: a few lines (the forest, the wolves, the bog).
* Fight: a `monsters.tsv` row `baltic_guard`: shoots with the bow at range (the monster missiles of
  [fight-damage-paths](fight-damage-paths.tooling.md)), the axe in reach. Attacking a villager turns them too,
  as every walker (Combat, temper). Stronger than the party at the start.
* The fur armour as an item: `fur_armour`, body, `light_armour`, a little better than leather (armour.tsv, model, doll
  layer). Sold by the smith Tautvydas or not sold: agent's choice.
* Not here: guards helping against monsters that reach the village; night watch (plan night-lights).

## As built (2026-12-22)

* Three guards: Norbutas on the west road, Dargis on the track east, Gintaras in the street (Norbutas' model, his own
  portrait). One talk file, `content/talk/laumkiemis/guards.txt`, six lines.
* The monsters' way to shoot is new: monsters.tsv `shot`, `shot_range`; `Monsters`' state `Shoot`, `FightState::shoot`.
  The arrow is the party's missile. Any later monster with a clip `att_ranged` can use it.
* `npcs.tsv` `fights`: what a walker fights as; default `villager`.
* `baltic_guard`: 60 health, armour 10, the axe 2d6, the arrow 2d4 from up to 25 m. The agent's numbers.
* Between shots he comes nearer; a hit does not spoil a shot under way.
* The bow is always in the left hand, the axe at the belt; it is in the right hand in the axe's clip.
* Fur armour: 90 gold, armour 8 (leather 6). Sold by the fur trader Radko in Kernavė (the agent's choice), not by Tautvydas.
* Left out: guards who help against monsters, night watch (not in this plan).

## Play-test

* `bin/game --play tests/play/village-guards.txt`: Norbutas ahead on the road. Walk up, Space: he talks. Dargis stands on
  the track east of the yard, Gintaras walks between the yard and the well.
* Save, then Q from afar: Darius shoots, Norbutas shoots back, comes nearer and strikes with the axe. The other
  villagers turn too.
* Kernavė, the fur trader Radko sells Fur armour; put it on: it shows on the doll.
