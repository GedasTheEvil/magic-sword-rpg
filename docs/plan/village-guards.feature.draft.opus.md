# Village guards: Baltic hunters with bow, axe and fur

Status: draft 2026-12-20, size M, needs nothing first.

## Idea

The user, 2026-12-20: villages have guards. A Baltic village's are hunters: a bow, an axe, fur armour. The other
peoples' guards (Germanic, Slavic) come with their towns' plans, the same way.

## Plan

* A guard model (MPFB human, skinned `.glb`, docs/modeling.md): a fur coat or cape over a linen shirt, a fur cap, a bow
  on the back or in hand, an axe at the belt. Clips walk, idle, `att` (axe), a ranged clip (the bow), die. The
  villagers' look ([Looks of the peoples](../design.md#looks-of-the-peoples)).
* Laumkiemis: two or three guards (`npcs.tsv` walkers, Lithuanian names of our own), one at each road into the
  village, one walking the street. A shared talk file: a few lines (the forest, the wolves, the bog).
* Fight: a `monsters.tsv` row `baltic_guard`: shoots with the bow at range (the monster missiles of
  [fight-damage-paths](solved/fight-damage-paths.tooling.md)), the axe in reach. Attacking a villager turns them too,
  as every walker (Combat, temper). Stronger than the party at the start.
* The fur armour as an item: `fur_armour`, body, `light_armour`, a little better than leather (armour.tsv, model, doll
  layer). Sold by the smith Tautvydas or not sold: agent's choice.
* Not here: guards helping against monsters that reach the village; night watch (plan night-lights).

## Play-test

* Laumkiemis: guards at the roads and in the street, they talk. Attack one (from a save): it shoots, then closes
  with the axe.
