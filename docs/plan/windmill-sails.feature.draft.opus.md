# Windmill sails turn

Status: draft 2026-12-18, size M, needs nothing first.

## Idea

The smock mill north of Laumkiemis's barns ([village-props](village-props.feature.md)) stands with its four
lattice sails still in an X: decor is a static MD3, one frame. A mill whose sails turn slowly reads as alive from the
village and from the hill fort road.

## Plan

* Pick the smaller of two ways (implementer's choice):
  * A decor spin: split the sails and hub out of `windmill` into their own model (`windmill_sails`, same script
    `tools/blender/models/village.py`, the hub at its origin), and a decor.tsv field that turns a model round its own
    z axis (the game's, out of the front) at N turns a minute; the map places it on the mill's hub (or the mill row
    names its sails model and the hub's offset, so one `decor windmill` line keeps placing both).
  * A skinned `.glb` with one bone for the sails and a looping spin clip ([skeletal models](../modeling.md#skeletal-models)),
    if decor can already play a looping clip; else the spin above is less work.
* Slow: about 6 to 10 turns a minute; the same speed in every weather for now (wind is not modelled).
* Clearance: the smock mill's hub is 10.6 m up, its sails 7.8 m: a sail pointing down clears the ground by 2.8 m, the
  box stays the base's. The post mill (`windmill_post`, for Slavic or Germanic villages) is lower: a sail down reaches
  1.2 m (hub 7.4 m, sails 6.2 m), under the party's 1.8 m; raise it or shorten its sails before it turns.

## Play-test

* `bin/game --play tests/play/windmill-sails.txt`: start by the mill.
* The sails turn slowly and evenly, their hub fixed on the breast; the body, post and ladder stay still.
