# Pictures of the insides: every trade, church, guild and hall its own

Status: implemented 2026-12-27, waiting for the user's play-test. Was: draft 2026-12-26, size L. Plan [building-screen](solved/building-screen.feature.md), which it needs, is solved.

## Idea

The user, 2026-12-26: the building screen's pictures are rendered by us in Blender, one per type of building, separate for
Baltic, Slavic and Germanic. Plan building-screen makes the layout, the tool and one picture, `home_baltic`, the
placeholder of every building; this one makes the other 36, a separate one
for each kind below. The user, 2026-12-26: `home_baltic` is OK as everyone's picture until then, and so is its style. The list and the grouping are the agent's, open to change.

## Rule

* The same style, light, size and safe area as `home_baltic` (`tools/interiors.py`, `tools/blender/models/interiors.py`). No
  people in them. Our own scenes: nothing copied from MM.
* The peoples' looks as in [design.md](../design.md#buildings-of-the-peoples): Baltic grey logs, open hearth, low; Germanic timber frame,
  lime white, straight rows; Slavic yellow logs, a tiled or whitewashed stove, carved and painted wood.
* What a room holds: the old `text` of its row in `buildings.tsv`, dropped by plan building-screen
  (`git show e13b390d:content/tables/buildings.tsv`).

## Pictures

| Kind | Pictures (buildings) |
|---|---|
| Homes | `home_germanic`, `home_slavic` (every building not in this table shows its people's) |
| Granary | `granary` (Laumkiemis: bins, sacks, gnawed holes) |
| Stables | `stable_baltic` (Laumkiemis, Kernavė, Medvėgalis: horses in their stalls, the covered wagon), `stable_germanic` (Ritterburg), `stable_slavic` (Belozersk) |
| Taverns | `tavern_baltic` (tavern, town_inn, hill_tavern), `tavern_germanic` (crossed_keys), `tavern_slavic` (belozersk_tavern) |
| Smithies | `smithy_baltic` (smith, town_smithy, hill_smithy), `smithy_germanic` (armoury), `smithy_slavic` (belozersk_smithy) |
| Stores | `store_baltic` (town_market, trader_house), `store_germanic` (germanic_merchant, merchant_store), `store_slavic` (fur_trader, belozersk_market) |
| Churches | `church_planks` (town_church), `church_brick` (brick_church), `church_domes` (belozersk_church) |
| Temple | `temple_baltic` (town_temple, grove_temple, grove_sanctuary) |
| Baths | `pirtis` (Kernavė, Medvėgalis), `banya` (Belozersk) |
| Guilds | `guild_fire`, `guild_air`, `guild_water`, `guild_earth`, `guild_body`, `guild_spirit`, `guild_mind` (both of a school share one) |
| Halls | `hall_duke`, `hall_chief`, `terem` (prince_terem), `hall_commander` |
| Others | `herb_house` (herb_woman, wise_woman_house), `charm_house` (magic_shop), `scriptorium`, `drill_hall` |

## Plan

* Render kind by kind, the stables first (the screen the user disliked most), then the taverns and homes, shared parts before each; a contact sheet (`--sheet`) per kind for the user. Each kind can be committed alone.
* Set `picture` in `buildings.tsv`. A unit test: no trade, church, bath, guild or hall shows a home.
* Look at each in the game at 4:3, 16:9 and 21:9 with the text box open.
* Docs: the list in design.md; the tool in ui.md is there already.

## Play-test

* `bin/game --play tests/play/building-pictures.txt`: Kernavė, at the market house. Visit the smithy, the inn, the church, the
  temple, the pirtis, the guilds and the duke's hall: each shows its own inside.
* The contact sheet of all 37 (`python3 tools/interiors.py --sheet tmp/interiors.png`): one style, the three peoples told apart at a glance.
