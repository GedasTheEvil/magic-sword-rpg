# Alchemy bottle looks: see-through glass and liquid

Status: draft 2026-12-31, size M, needs nothing first.

## Idea

The user, 2026-12-31: the alchemy bottles in the inventory use the PNG's transparency, so the grid's granite shows through them.

Today: 35 pictures in `media/textures/inventory/alchemy/`, 1 x 2 cells: `empty_bottle` and every row of `items/potions.tsv` (18 `potion_*`,
8 `essence_*`, 8 `*_oil`). `tools/item_pictures.py` renders them from the opaque models `empty_bottle` and `potion_bottle`: only their edges are see-through.

## Decided (the user)

* The glass is 50 % transparent.
* The liquid is 10 to 30 % transparent.

## The looks

The agent's, open to change. The numbers are the finished picture's alpha (of 255), not a material setting:

| Part | Transparent | Alpha |
|---|---|---|
| plain glass: the neck, the shoulder, the whole empty bottle | 50 % | 128 |
| liquid, essences | 30 % | 179 |
| liquid, potions | 20 % | 204 |
| liquid, oils, the dark and the grey potion | 10 % | 230 |
| highlights, the lip, the foot, the glass's outer edge | 0 to 20 % | 204 to 255 |

* The liquid's numbers hold for what is seen in the belly, the glass in front of it included.
* The highlights and the dense edge keep the shape readable: without them an empty bottle at 50 % is lost on the granite.
* Same bottle for all (the user, 2026-12-20, [design/alchemy.md](../design/alchemy.md)): only liquid and glass tint differ. The colours stay those of
  `POTIONS` in `tools/blender/models/items.py`, the tinted glass too (`MILKY`, `SOOTY`, `ASHEN`, the attack and armour potions').

## Plan

* **Script**: `tools/blender/models/alchemy_bottles.py` (the looks) and `tools/alchemy_bottles.py [--sheet] [NAME...]`, built as `spell_books.py` of both
  folders: the stage of `item_stage.py`, one Blender run for the batch, `fit` of `ui_icons.py` into 64 x 128. The outline from
  `BOTTLE_OUTSIDE` and `BOTTLE_LIQUID_TOP`, the colours from `POTIONS`: share them, do not copy them.
* **Alpha**: no real glass shader: with a transparent film Cycles renders it opaque unless `film_transparent_glass` is set, and its alpha is then hard to
  steer. Mix a Transparent BSDF with the Principled one by the wanted alpha, and make back faces fully transparent, so
  front and back wall do not add up (two layers at 50 % are 75 % opaque). Raise the alpha at the rim (Layer Weight) and in the highlights.
* **Keep `item_pictures.py` off them**: `--force`, or an id by name, would paint the opaque model over the renders. Skip these ids there with a
  message, as it does for the paper doll's.
* **Its `fit`** pastes the picture with itself as the mask, so alpha counts twice (90 % comes out as 81 %, and darker). Not used here; fix
  it in passing (`paste` without the mask), without rendering other pictures again.
* **No engine change**: the PNG's alpha is loaded and the inventory, shop and chest screens blend it (read in the code, not yet seen on screen).
  Look at the held bottle and the info box too.
* **Not in this plan**: the bottles lying in the world stay opaque (a model's texture alpha is its metal mask, [modeling.md](../modeling.md)).
* **Test**: the tool checks its own output: 64 x 128, and the middle alpha of the neck and of the belly within 5 % of the table.
* **Docs**: design/alchemy.md (the look), design/items.md, modeling.md, development.md, where-is-x.

## Open (the implementer's choice)

* The empty bottle's description says "with a cork"; the model has none. Add a cork to the empty one, or change the text.
* The white potion and the milky glass over pale granite: if they fade, a darker edge before less transparency.

## Play-test

* `tests/play/alchemy-bottle-looks.txt`: a character with the empty bottle and all 34 filled ones, in the pack and a chest.
* The granite shows clearly through the necks and the empty bottle, faintly through the liquids.
* Every bottle is still told from its neighbours by colour, and the empty one is easy to spot.
* The same on a shop's shelf (the herb woman), held on the pointer and in the info box.
* `tests/out/alchemy_bottles.png`, the sheet: all 35 on the granite, large and at the grid's size.
