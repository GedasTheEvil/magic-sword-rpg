# Village props: a windmill, a stable, flower beds, carts, beer barrels

Status: solved 2026-12-19 (play-tested by the user). Was: implemented 2026-12-18, waiting for the user's play-test. Was: draft 2026-12-17, size M, needs nothing first.

## Idea

Laumkiemis (`content/maps/regions/pagirys/`) has houses, a smithy, a tavern, a granary, a barn, the sweep well and
fences, but no mill, no place for horses, nothing in bloom and nothing left lying about. These props make it read as
a working farm village. The fenced animal field is its own draft, [animal-pen](animal-pen.feature.md),
as it needs the animals first.

## Plan

* Models in `tools/blender/models/village.py` (Blender 5, [modeling.md](../../modeling.md)), same log-and-thatch look as
  the other buildings, real metres:
  * `windmill`: a Baltic post mill (stulpinis malūnas; round 1: not Baltic, a smock mill instead, the post mill kept as `windmill_post`): a wooden body on a post over a trestle, four lattice sails,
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

## Done

* Models in `village.py`: `windmill`, a Lithuanian smock mill (sails still, in an X; turning them: draft [windmill-sails](../windmill-sails.feature.draft.opus.md)),
  `windmill_post` (the post mill, placed nowhere: Slavic or Germanic villages', design.md Buildings of the peoples), `stable`, `flower_bed` (round, stones), `flower_bed_long` (wattle), `cart`, `cart_hay`, `barrel`, `barrel_stack`.
* Boxes: the mill's stone base (the post mill's trestle, ladder and tail); the stable, its rack and rail; the flower beds 0.6 m (jumped
  over, not walked through); the carts' bed and wheels, their shafts low; the barrels the box round their model.
* Placed: the mill on the rise north of the barns (186 194), the stable by the south lane where the party comes in
  (the village has no gate), flower beds at the elder's porch and four house fronts, barrels by the tavern door,
  carts by the east barn and the granary, a hay cart where the west road leaves the fields.

## Play-test

* `bin/game --play tests/play/village-props.txt`: start on the road north-west of Laumkiemis facing the windmill (the village behind you).
* The windmill, a shingled octagonal tower on a fieldstone base, stands on the rise north of the barns, sails visible from the village; solid.
* The stable stands by the south lane (where the game starts) with its double doors, hay rack and rail; solid.
* Flower beds in front of the elder's porch and the houses; look (right-click) shows "Flower bed"; jump to cross one.
* Barrels stand by the tavern door, clear of it; carts by the barn and the granary, a hay cart by the west road; all solid.

## Play-test feedback

### Round 1 (2026-12-18)

- [x] The post mill looks nice but is not Baltic: keep it for Slavic or Germanic villages; Laumkiemis gets a Lithuanian smock mill (the user's reference: a tapered octagonal tower clad in shingles on a fieldstone base, a turning cap, four lattice sails)
