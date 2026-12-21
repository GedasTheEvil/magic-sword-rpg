# Leitis: the duke's castle guards

Status: draft 2026-12-20, size M, prio medium, needs [duke-castle](solved/duke-castle.feature.md), [leitis-gear](leitis-gear.feature.draft.opus.md) first.

## Idea

The user, 2026-12-20: the Leitis guard the duke's castle in Kernavė. Their look: the references and the gear of plan
[leitis-gear](leitis-gear.feature.draft.opus.md) (mail, red surcoat with the duke's yellow sign, conical helm, tall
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
* Later, not here: they turn hostile on the other path (plan [path-hostility](path-hostility.feature.draft.opus.md)),
  the Leitis on horseback.

## Play-test

* Kernavė, the castle gate: the guards stand with spear and shield; one talks; the ones in the yard walk.
