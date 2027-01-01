# Amulet types: five amulets modelled anew, plain until enchanted

Status: draft 2026-12-29, size M, needs nothing first.

## Idea

The user, 2026-12-29, on [ring-types](items.ring-types.feature.draft.opus.md): the cheapest amulet will be 200, the most expensive one 2000.
Today there is one, at 80 gold, a carnelian heart from dungeon-crawl (`amulet_health`).

## Decided

* Prices from 200 to 2000 (the user).
* As the rings (the agent's reading of a price range): several amulets, modelled from scratch in Blender, the price their only
  difference, nothing of their own unless enchanted; the old one is removed.

## The amulets

Names, looks, the prices between and levels are the agent's, open to change. The level is the row's `treasure` override.

| id | Name | Look | Value | Level | Found |
|---|---|---|---|---|---|
| `bone_amulet` | Bone amulet | a bear's tooth, drilled, on a leather cord | 200 | 2 | Saulius, magic shop |
| `bronze_amulet` | Bronze amulet | a round openwork disc with a sun wheel, on a cord | 450 | 3 | Saulius, Dieter, magic shop |
| `amber_amulet` | Amber amulet | a big drop of clear amber with a fly in it, silver cap, on a cord | 800 | 4 | Wendel, Dieter, magic shop |
| `silver_amulet` | Silver amulet | a crescent moon with three small pendants, on a silver chain | 1300 | 5 | Wendel (1), loot |
| `gold_amulet` | Gold amulet | a gold sun disc, a garnet in its middle, on a gold chain | 2000 | 6 | loot |

## Plan

* **Models**: a `build_*` each, pendant and texture; the silhouettes must differ (tooth, wheel, drop, crescent, disc), not only the metal.
* **On the doll**: unlike the rings an amulet is drawn on the body. `amulet()` in `tools/blender/models/paper_doll.py` hangs `amulet_health` on
  a cord: give it the model and the cord or chain as parameters, a line for each amulet, and run `tools/paper_doll.py` (it writes the
  picture and `doll_offset`). `FULL_SET` in that tool names `amulet`. The picture today is mostly cord: make the pendant bigger in it.
* **Rows** in `items/jewellery.tsv` with descriptions in our own voice; `amulet` goes.
* **Old saves**: the id `amulet` becomes `bone_amulet`, enchantment and state kept, by the map of old ids of plan
  [ring-types](items.ring-types.feature.draft.opus.md) (Old saves there); whichever plan comes first writes it.
* **Shops** (wendel, skaiste, saulius, dieter) and the chest in `bandit-camp/indoor.map`: the new ids.
* **Remove**: the old picture, and all sixteen `amulet_*` models and textures in `media/*/items/jewellery/` with their builders: only `amulet_health` is used. Grep
  each before it goes. Keep the sound `amulet.wav`: the coins use it (fight.cpp).
* **Tests**: values rise, no row gives anything unenchanted, an old save's `amulet` loads as the bone one. Tests naming `amulet`: `git grep -nw amulet tests`.
* **Docs**: design/items.md, modeling.md.

## Play-test

* `tests/play/amulet-types.txt`: a character with all five, one of them enchanted. Each in the grid, on the doll (over a shirt and over
  plate) and in its info box: five different amulets.
* A plain one changes no number on the Stats page; the enchanted one does.
* Wendel's and Skaistė's shelves show them, 200 gold and up before haggling.
