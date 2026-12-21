# Leitis gear: the duke's guards' armour, shield, helm and spear

Status: draft 2026-12-20, size M, prio medium, needs nothing first.

## Idea

The user, 2026-12-20: the Leitis is a warrior serving the duke ([game-lore.md](../game-lore.md#classes-and-homelands)):
the duke's castle guards (plan [leitis-guards](leitis-guards.feature.draft.opus.md)), the Fighter's Pagan third tier
(plan [tier3-perks](tier3-perks.feature.draft.opus.md)), and a set of gear: armour, shield, helm and spear, the top tier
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
  `tools/paper_doll.py` ([Items](../design.md#items)); the shield tall in the grid.
* Where found: none yet. A row is enough: later plans place them (the duke's reward, a guard's loot, a Kernavė shop).
  A play script gives them.
* The duke's sign (the user, 2026-12-20), yellow on red: a mix of Baltic (the duke's people) and Roman (the origin
  of nobility), as the real Columns of Gediminas are partly Roman. A Baltic sign from
  `references/ancient-baltic-pagan-symbols-lithuania-latvia.webp` (sun, light, sky, land, star; not the fire row's
  hooked crosses) joined with a Roman form (a column, a gate or arch, a standard's pole and crossbar, laurel). The
  agent draws two or three sketches (a texture each, `tools/textures/`), the user picks one. Our own, not a copy of a
  real coat of arms. The same sign on the guards (plan leitis-guards) and later the duke's banners.

## Open questions

* The duke's sign: the user picks one of the sketches.

## Play-test

* A play script gives a Fighter with master skills the four pieces: the doll shows them, the Stats page the armour.
