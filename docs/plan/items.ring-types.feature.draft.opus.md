# Ring types: five rings modelled anew, plain until enchanted

Status: draft 2026-12-29, size M, needs nothing first.

## Idea

The user, 2026-12-29: `ring_band.png` and `ring_gem.png` are two parts of one ring from dungeon-crawl (there the engine drew the
gem into the band), shown here as two rings. Both go. Instead 4 to 5 new rings, modelled from scratch in Blender.

## Decided (the user)

* Better rings cost more. That is their only difference: no ring has a property of its own unless it is enchanted.
* Prices from 100 (copper) to 1500 (the user, 2026-12-29; the first draft's 30 to 700 was too low).
* Both old rings are removed, the new ones are modelled from scratch (nothing from `rings.py`'s old shapes).

## The rings

Five; names, looks, values and shops are the agent's, open to change. The
level is the row's `treasure` override: by value alone (`TREASURE_VALUE`, loot.cpp) copper would be level 3, and finds of level 1 and 2 would have no jewellery.

| id | Name | Look | Value | Level | Found |
|---|---|---|---|---|---|
| `copper_ring` | Copper ring | a plain, slightly uneven hammered band | 100 | 1 | traders, magic shop |
| `silver_ring` | Silver ring | two twisted wires, the ends wound round the band | 250 | 3 | traders, magic shop |
| `amber_ring` | Amber ring | silver band, a big domed honey amber in a plain bezel | 500 | 4 | Wendel, Dieter, magic shop |
| `gold_ring` | Gold ring | a broad signet, a sun sign cut into its flat face | 900 | 5 | Wendel (1), loot |
| `garnet_ring` | Garnet ring | gold band, a faceted dark red garnet in four claws, small beads beside it | 1500 | 6 | loot |

## Plan

* **Models**: rewrite `tools/blender/models/rings.py`: one `build_*` a ring, band and stone in one model, a texture each. The
  silhouettes must differ (band, setting, stone), not only the metal: the picture is one cell (64 px), so exaggerate. Stones
  opaque with a painted glint: the engine here draws no see-through part.
* **Pictures**: rendered from the models in one Blender run, seen a little from above so that the hole and the stone both show.
  `tools/weapon_render.py` does weapons only; reuse its picture code or `tools/item_pictures.py`. Look at a sheet of all five
  at 64 px and in the grid. Rings are not drawn on the doll's body, only in the column beside it: no `doll_offset`.
* **Rows** in `items/jewellery.tsv` (add the `treasure` column, as in armour.tsv), each with a description in our own voice; `ring_band` and `ring_gem` go.
* **Old saves**: `readSave` drops an item whose id the tables lack, so the old ids must be mapped: `ring_band` to `copper_ring`,
  `ring_gem` to `amber_ring` (the nearest looks; both gain value, 30 to 100 and 120 to 500: fine), keeping enchantment, amount, identified and broken. In one place that serves every
  line holding an item: worn, pack, shop stock, and the `kill-item` and `chest-item` lines, which hold it as `parseItem` text.
  Do not touch the fixtures in `tests/saves/`: they hold `ring_gem` and are the test.
* **Shops** (`shops.tsv`: wendel, skaiste, saulius, rimtautas, dieter): the new ids by the table above. **Chests**: `bandit-camp/indoor.map` holds one of
  each old ring.
* **Remove**: the two pictures, `ring_band.md3`, `ring_gem.md3`, and the five textures in `media/textures/items/jewellery/` (`ring_band_*`, `ring_gem`).
* **Tests**: values rise and no ring row gives anything unenchanted; a save with the old ids loads with the new rings, their enchantments
  kept, in each kind of line. Some 10 unit test files and 6 scenarios name the old ids (`git grep -nE 'ring_(band|gem)' tests`).
* **Docs**: design/items.md (the rings), modeling.md's `rings.py` row, the `ring_gem+of_might=3` examples in testing.md, item.h and loot.h.

## Effects on balance

* An enchantment's price is plan [enchantment-prices](balance.enchantment-prices.feature.draft.opus.md)'s: it adds gold by the bonus, the same on every ring (until that plan is done,
  `price_factor` times the value). A better ring is loot to sell, never a stronger one. This follows from the user's rule.
* Found jewellery is always enchanted (`rollTreasure`), so a plain ring comes only from a shop or a chest's `holds`.
* Low finds pay more: copper is worth 100 instead of 30, before its enchantment. Check the early gold against it.
* Today no jewellery is above level 3, so finds of level 5 and 6 have none. The amber, gold and garnet rings add it there: rings then
  take a share of those finds from weapons and armour.
* Repair's difficulty is the value over 30: plain copper needs 4, amber 17, garnet 50, more with an enchantment until enchantment-prices is done. The dear ones
  in practice need a grandmaster or a shop. `repair-identify-in-use.txt` and `repair_test.cpp` use the old rings: check their numbers.
* The amulets get the same treatment in plan [amulet-types](items.amulet-types.feature.draft.opus.md).

## Play-test

* `tests/play/ring-types.txt`: a character with all five rings, plain, and one enchanted. Each picture in the grid, in the ring column
  and in its info box: five different rings, told apart at a glance.
* Wear a plain ring: no number on the Stats page changes. Wear the enchanted one: its bonus shows.
* Wendel's and Skaistė's shelves: the new rings, dearer from copper up.
* Load a save from before this plan: the old rings are copper and amber rings, the enchantments kept.
