# Leitis gear: the duke's guards' armour, shield, helm and spear

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size M, prio medium, needs nothing first.

## Idea

The user, 2026-12-20: the Leitis is a warrior serving the duke ([game-lore.md](../../game-lore.md#classes-and-homelands)):
the duke's castle guards (plan [leitis-guards](leitis-guards.feature.md)), the Fighter's Pagan third tier
(plan [tier3-perks](../tier3-perks.feature.md)), and a set of gear: armour, shield, helm and spear, the top tier
short of relics.

References (local only, `docs/plan/references/` is not tracked): `Lithuanian_soldiers_LEITIS.jpg`, `leitis-rider.jpg`,
`leitis-rider-drawing.webp`. The look in them: a mail coat to mid-thigh under a red sleeveless surcoat with a yellow
sign on the chest; plate on the arms and shins; a conical steel helm with a brim band and a mail aventail; a tall
rectangular wooden shield (a pavise, ridged down the middle), its face brown, a red lozenge with the yellow sign, brass
bosses near the corners; a long spear with a narrow leaf head.

## Plan

* Four items (`content/tables/items/armour.tsv`, `melee.tsv`), the strongest of their kind short of relics:
  * Leitis armour: body, `medium_armour` (the user, 2026-12-20: medium, mail as in the pictures; the Leitis's +5
    is medium armour too), the highest armour value of any medium piece.
  * Leitis shield: `shield`, the highest shield armour.
  * Leitis helm: head, no skill (helms need none), the highest helm armour.
  * Leitis spear: `spear`, the best spear dice and attack; two-handed or not as the spear row is.
  * Anyone may wear them (the user, 2026-12-20: not only a Leitis), with the skill and the rank: master (agent's
    default) so it is late gear; values to balance in the tables.
* Models (Blender 5, docs/modeling.md) for the world and `tools/item_pictures.py`, doll layers by
  `tools/paper_doll.py` ([Items](../../design.md#items)); the shield tall in the grid.
* Where found: none yet. A row is enough: later plans place them (the duke's reward, a guard's loot, a Kernavė shop).
  A play script gives them.
* The duke's sign (the user, 2026-12-20), yellow on red: a mix of Baltic (the duke's people) and Roman (the origin
  of nobility), as the real Columns of Gediminas are partly Roman. A Baltic sign from
  `references/ancient-baltic-pagan-symbols-lithuania-latvia.webp` (sun, light, sky, land, star; not the fire row's
  hooked crosses) joined with a Roman form (a column, a gate or arch, a standard's pole and crossbar, laurel). The
  agent draws two or three sketches (a texture each, `tools/textures/`), the user picks one. Our own, not a copy of a
  real coat of arms. The same sign on the guards (plan leitis-guards) and later the duke's banners.

## As built

* Values: armour 20 (knight's plate, heavy, 24), shield 9, helm 6, spear 2d10+3, attack +4, recovery 1.9.
* The spear is one-handed (the plain spear is two-handed): the set is worn with its shield, as in the pictures.
* The spear has a model in `media/models/items/`. The armour, shield and helm have only their doll pictures, as every
  other armour has: nothing in the game draws an item lying in the world yet.
* No plate on the shins: the boots' slot stays free for boots.
* The sign: three sketches in `tools/textures/duke_sign.py` (run it: `tests/out/duke_sign.png`), the gate worn (the user's pick, 2026-12-23).

## Decided

* The duke's sign: the gate (the user, 2026-12-23), not the standard or the column. A change: `CHOSEN` in
  `tools/textures/duke_sign.py`, then `python3 tools/paper_doll.py --only leitis_armour,leitis_shield`.

## Play-test

* `bin/game --play tests/play/leitis-gear.txt`: Darius's doll shows the mail and red surcoat, the conical helm, the tall
  shield and the spear, the duke's sign on chest and shield.
* His Stats page: the armour class with the set (35 from the items).
* Drag a piece off and on again; Bruno's spare helm in the grid.
* The three sketches of the sign: which one?
