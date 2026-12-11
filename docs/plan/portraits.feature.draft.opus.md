# Character portraits with expressions

Status: draft 2026-12-11, size L, needs [party-ui](party-ui.feature.draft.opus.md) first.

## Idea

Plan party-ui draws placeholder portraits (a class-coloured silhouette with an initial). This plan gives each class
and sex a real portrait, MM's way, with expressions: the face reacts to what happens (hurt, afraid, poisoned,
unconscious, dead), as the user asked in the party-ui refine (2026-12-11). Our own faces, never MM's.

## Plan

* One portrait per class and sex (5 classes x 2), painted or rendered from new Blender busts
  ([modeling.md](../modeling.md)); the implementer's choice, asked of the user before modelling.
* Expressions per portrait: neutral, hurt (a hit), afraid, sick (poisoned, diseased), unconscious, dead, stoned; picked
  by the worst condition, a short hurt face on damage. The choice GL-free and unit-tested.
* `Character::portrait` names one (party-create later lets the player pick).

## Play-test

* `bin/game`: four portraits fit their classes; a hit shows the hurt face for a moment.
