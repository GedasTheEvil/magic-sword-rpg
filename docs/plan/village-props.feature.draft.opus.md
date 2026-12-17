# Village props: a windmill, a stable, flower beds, carts, beer barrels

Status: draft 2026-12-17, size M, needs nothing first.

## Idea

Laumkiemis (`content/maps/regions/pagirys/`) has houses, a smithy, a tavern, a granary, a barn, the sweep well and
fences, but no mill, no place for horses, nothing in bloom and nothing left lying about. These props make it read as
a working farm village. The fenced animal field is its own draft, [animal-pen](animal-pen.feature.draft.sonet.md),
as it needs the animals first.

## Plan

* Models in `tools/blender/models/village.py` (Blender 5, [modeling.md](../modeling.md)), same log-and-thatch look as
  the other buildings, real metres:
  * `windmill`: a Baltic post mill (stulpinis malūnas): a wooden body on a post over a trestle, four lattice sails,
    a tail pole and a ladder to the door. Goes to `media/models/decor/buildings/`.
  * `stable`: a long low log building with a thatched roof, wide double doors, a hay rack and a hitching rail in
    front. Goes to `media/models/decor/buildings/`.
  * `flower_bed`: a low bed edged with stones or wattle, mixed flowers (rue, marigolds, peonies, lilies: Baltic
    farmyard flowers), one or two variants (round, long). Goes to `media/models/decor/village/`.
  * `cart`: a two-wheeled wooden farm cart with shafts resting on the ground; a loaded variant (hay or sacks) is the
    implementer's choice. Goes to `media/models/decor/village/`.
  * `barrel`: a stave beer barrel with hoops, standing; a stack or a barrel on its side as a second variant. Goes to
    `media/models/decor/village/`.
* Rows in `content/tables/decor.tsv`: name (what a look shows), collision `box` for the mill, the stable, the carts and the barrels; flower
  beds low enough to need no box, or a low one (implementer's choice).
* Place them in `region.map`: the windmill on open rising ground by the fields, away from the trees (wind); the stable
  near the gate or the road out; flower beds by the house fronts and the elder's house;
  carts by the barn, the granary and the road; beer barrels outside the tavern by its door (not blocking it). `bin/mapcheck` clean.
* Doors: none for now. The stable's later service is horse travel, a building-screen service (design.md, Maps); with
  one region there is nowhere to ride, so it stays decor until a travel plan gives it a door and a screen.
* Glossary rows for new terms (post mill, flower bed, cart, barrel) if missing; Where is X row "Village buildings and decor" gets
  the new names.

Open points (implementer's choice, warn when reporting):

* Windmill sails: static (decor is MD3) or turning. Turning needs either a skinned `.glb` with a spin clip or a
  decor spin field for one sub-mesh; pick the smaller change, or keep them still and leave a draft.
* A miller NPC at the mill (a door to a building screen, flour to buy) belongs to village-npcs / village-shops work,
  not here.

## Play-test

* `bin/game --play tests/play/village-props.txt`: start in Laumkiemis facing the windmill.
* The windmill stands on its post by the fields, sails visible from the village; the party can't walk through it.
* The stable stands near the gate with its double doors and rail; solid.
* Flower beds in front of houses; look (right-click) shows their names.
* Barrels stand outside the tavern, carts by the barn and the road; both solid.
