# Leitis: the duke's castle guards

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size M, prio medium, needs [duke-castle](duke-castle.feature.md), [leitis-gear](../leitis-gear.feature.md) first.

## Idea

The user, 2026-12-20: the Leitis guard the duke's castle in Kernavė. Their look: the references and the gear of plan
[leitis-gear](../leitis-gear.feature.md) (mail, red surcoat with the duke's yellow sign, conical helm, tall
shield, spear).

## Plan

* A guard model (MPFB human, `doll_body.py` presets, docs/modeling.md; a skinned `.glb`): the Leitis gear on the body,
  the spear in hand and the shield on the arm; clips walk, idle, `att` (a spear thrust), die. Two or three faces or
  beards so a row of them is not one man.
* `npcs.tsv` walkers: guards at the castle gate (they stand, a radius 0), two walking the palisade or the yard. Their
  talk a shared file (a few lines: the duke, the gate, keep the peace). The steward Daugirdas stays the gate's person
  (plan kernave-duke).
* In a fight: as every walker attacked (Combat, the temper), but strong: monster numbers well above the party's early
  levels, so attacking them early is a mistake. A `monsters.tsv` row `leitis_guard`.
* Later, not here: they turn hostile on the other path (plan [path-hostility](../path-hostility.feature.draft.opus.md)),
  the Leitis on horseback.

## As built (2026-12-22)

* Three models (`leitis_1` to `leitis_3`: brown beard, clean-shaven, grey beard) and four men, each with his own portrait
  in the gear: Mantvydas and Tautginas before the gate, Vilgaudas along the palisade's outside, Jaugaila in the yard.
  Their role is "a Leitis"; they share `content/talk/kernave/leitis.txt`.
* The gear is plan leitis-gear's own builders on the villager's body. The spear lies on a bone of its own: upright in idle
  and walk, levelled and thrust in `att`, let fall in `die`. The shield is a separate low mesh (the decimation tore it).
* New: `walker ... yaw D`, the way a standing walker looks. Talked to, he turns to the party, and back once it has gone.
* `leitis_guard`: 160 health, armour 28, attack 24, 4d6, reach 2.2 m, 600 experience, 8d10 gold, 60 % loot of level 3
  (first numbers; the hunters of Laumkiemis: 60, 10, 12, 2d6). They do not shoot.
* As with every village, attacking one turns all of Kernavė's walkers.

## Play-test

* `bin/game --play tests/play/leitis-guards.txt`: on the ramp before the castle gate, two Leitis on watch.
* One talks: he turns to you; walk away and he looks down the ramp again.
* Vilgaudas walks the palisade's outside, Jaugaila the yard; neither gets stuck.
* Save first, then attack one: he comes with the spear and hits hard.
