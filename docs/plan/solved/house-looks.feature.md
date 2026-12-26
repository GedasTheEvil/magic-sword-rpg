# Houses new and old: fresh wood, fresh paint, weathered wood, flaked paint for every people

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-26, size L, needs nothing first.

## Idea

The user, 2026-12-26: every Baltic house is of the same old grey wood, the Slavic ones of fresh, more colourful wood, so the Balts look
old beside the others. Both peoples use both woods, on the same models; Baltic shutters get paint too. The same goes for the
Germanic houses: "not every townsman maintains his house properly, especially when they get old". Looks only: no
gameplay, model, collision or save change.

## Decisions

A house has one of four looks; the shares (the user) hold for every people:

| Look | Share | Wood | Roof | Paint |
|---|---|---|---|---|
| `new_painted` | 40 % | fresh | new | bright, whole |
| `new_plain` | 20 % | fresh | new | none |
| `old_plain` | 20 % | weathered (the Baltic one of today) | old, mossy or grey | none, never had any |
| `old_faded` | 20 % | weathered | old | painted long ago: pale, cracked, flaked off to the grey wood |

Fresh paint is on new houses only. So 60 % are of fresh wood, 40 % of old: it replaces the "half and half" said before. The new roof on
the painted ones too is the agent's reading.

* **Baltic paint** (the user): earthy iron-oxide reds, ochres, coastal blues. The Slavs keep their blue, green and red: the models
  tell the peoples apart. On the shutters, and on some of the crossed horse heads (some stay bare, fresh wood above all).
* **Slavic**: `new_painted` is the izba of today. Old: grey logs, a grey board roof, the white carving greyed and flaked.
* **Germanic** (agent's reading of the user's word): the paint is the limewash. `new_plain` is white, `new_painted` ochre or red, as today; `old_plain`
  a stained white, grey split beams, dark mossy tiles; `old_faded` the washed-out ochre or red, plaster fallen off in patches near the ground.

The agent's, open to change:

* In it: `log_house`, `log_house_small`, `log_house_shingle`, `log_house_elder`, `tavern`, `smithy`, `granary`, `barn`, `stable`; `izba`, `izba_long`,
  `stable_slavic`, `ambar`; `timber_frame_house`, `timber_frame_cottage`, `merchant_house`. Barns, stables, granaries: only the two plain looks.
* Not in it: guilds, temples, churches, halls, castles, kremlin, mills, both bathhouses (the pirtis is dark from smoke).
* Every town has the mix: no village is "the old one", the Baltic village outside Ritterburg neither. The shares count per people
  over all maps, about so in a town of eight houses or more.
* Next neighbours differ in look or colour. A granary, barn or stable takes its house's age. A house whose owner is known fits them: the elder's, the taverns, merchants
  and the trader's new; the old widow's and Gedvydė's old.

## Pictures

A building has one baked picture, walls, roof and shutters together; a look is another bake of the same model, a decor row with its
`texture` (as `izba_red`). It shares the model, detail map and normal map (`loadShared`). About 35 new ones of 1.6 MB, 55 MB in all:

* The three log houses: `new_plain`, `new_painted` in two colours, `old_faded` in one (12), so that the three models between them have
  red, ochre and blue in both ages. Today's picture is `old_plain`.
* `log_house_elder` `new_painted`; `tavern` `new_painted`, `old_faded`; `smithy` `new_plain`, `old_faded`; `granary`, `barn`, `stable` `new_plain` (8).
* `izba` `new_plain`, `old_plain`, `old_faded` in blue and red; `izba_long` `old_plain`, `old_faded`; `stable_slavic`, `ambar` `old_plain` (8).
* `timber_frame_house` `old_plain`, `old_faded` in ochre and red; `timber_frame_cottage` `old_plain`, `old_faded` ochre; `merchant_house` `old_plain` (6).

## Plan

First bake `log_house` in its four looks, show the user a shot of them side by side in daylight, and wait for the OK.

* **Bake**: a look is a table of material swaps applied to `materials()` (`village.py`, `outbuildings.py`): wood to `honey` or back, new
  thatch (golden, no moss), new shingles and boards (pale yellow), old tiles (dark, mossy), shutters and horse heads painted. New
  materials: fresh paint on planks (the boards and grain show through), flaked paint (a noise mask: pale paint over grey wood,
  cracks along the grain), stained and broken plaster. The geometry must not move; shutters and horse heads may need a material slot of their own.
* A new bake must fit the committed `.md3`'s UVs: check it as `tools/blender/rebake.py` does, which is the place for a `--look` option.
  A material keeps its detail layer (wood, plank, straw, tile), or the shared detail map is wrong.
* The Germanic faded colours: `tools/textures/house_colours.py` on the `old_plain` bake may do. Its `izba_green` and `izba_red` stay.
* **Table**: `decor.tsv` rows `<model>_<look>` with a colour where there are two (`log_house_new_red`, `log_house_old_blue`), box and windows as the
  model's. The ids of today keep their look, so no map breaks.
* **Maps**: a small tool, `tools/map/house_looks.py`: `report` (the shares per people and town, neighbours that are twins, outbuildings
  that do not match their house) and `assign` (a first draft, the same every run, that swaps only the ids in `region.map`). Then by hand for the known owners.
* **Decor sets** (`tools/map/sets/*_yard*.tsv`): they place today's ids; mention the tool in their comments.
* **Tests**: a unit test on the shares and the neighbours over the shipped maps; every look's box equals its model's. Tests that count or find houses by
  id (`outbuildings_test`, `belozersk_town_life_test`, `medvegalis_fort_test`, `ritterburg_quarters_test`, `night_lights_test`, ...) take the looks too.
* **Docs**: design.md (Buildings of the peoples: "grey logs" and "honey-coloured logs" are no longer a people's mark), modeling.md (`--look`), glossary.md
  (look of a house), where-is-x.md.

## Play-test

* `bin/game --play tests/play/house-looks.txt`: Medvėgalis' village. Walk the lane: new golden roofs beside mossy ones, bright shutters
  beside flaked and bare ones, no twins next to each other.
* `tests/play/house-looks.belozersk.txt`: some izbas grey with flaked blue or red shutters, others fresh.
* `tests/play/house-looks.ritterburg.txt`: stained and flaked limewash among the clean houses; the widow's house is old.
* From a step away: the paint's cracks look like cracks, not like noise. From afar you still tell whose village it is.
