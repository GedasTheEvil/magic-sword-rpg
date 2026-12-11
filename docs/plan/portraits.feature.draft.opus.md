# Character portraits with expressions

Status: draft 2026-12-11, size L, needs [party-ui](solved/party-ui.feature.md) first.

## Idea

Plan party-ui draws placeholder portraits (a class-coloured silhouette with an initial). This plan gives each class
and sex a real portrait, MM's way, with expressions: the face reacts to what happens (hurt, afraid, poisoned,
unconscious, dead), as the user asked in the party-ui refine (2026-12-11). Our own faces, never MM's.

## Plan

* 8 portraits, tied to no class (user, 2026-12-11): any member may have any of them, all four the same one too.
  Painted 2D, drawn procedurally in code (user, 2026-12-11; not Blender busts).
* Expressions per portrait: neutral, hurt (a hit), afraid, sick (poisoned, diseased), unconscious, dead, stoned; picked
  by the worst condition, a short hurt face on damage. The choice GL-free and unit-tested.
* `Character::portrait` names one (party-create later lets the player pick).

## Play-test

* `bin/game`: the four members show portraits; a hit shows the hurt face for a moment.
