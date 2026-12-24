# HUD icons for food and gold, rendered in 3D

Status: solved 2026-12-24. Was: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-22, size S, needs nothing first.

## Idea

The user, 2026-12-22: the party bar's food and gold icons are still placeholders (flat, pixelated, painted by
`tools/textures/ui.py`). Wanted: the 3D coins for gold; for food a composition of an apple, black bread (juoda duona)
and lašiniai (smoked pork back fat), preferably rendered in 3D.

References (local, not in git): `docs/plan/references/juoda-duona.jpg` (a round dark rye loaf, floury cracked crust, a
cut face of dense brown crumb), `docs/plan/references/Saltai-rukyti-Kaimiski-lasiniai-1.webp` (a slab, brown smoked
rind on top, thick white fat with two thin broken red streaks of meat). Shapes and colours only; the photos are not used.

## Plan

* Two new models in `tools/blender/models/ui_icons.py` (`ICONS`), rendered by `tools/ui_icons.py` as the talk tiles'
  icons are: `media/textures/ui/icons/food.png` and `gold.png`, the same light and size (128 x 128).
* **gold**: the coin of the talk tiles (`coin()`, its cross stamp) reused: a low stack of three, a fourth leaning on it
  with its face to the viewer. Split the coin's parts out of `coin()` so that both use one model.
* **food**: the icon is about 25 px at 720p and 38 px at 1080p, so three foods need big shapes, few details and strong
  colour contrast:
  * back: the loaf, a cut half, dark brown crust, its lighter cut face to the viewer: the widest shape, the silhouette;
  * front left: the lašiniai, a thick slab: white fat, a brown rind on top, one or two red streaks drawn thicker than real;
  * front right: a red apple with a short stem and one green leaf, overlapping the loaf.
  * They overlap into one compact, nearly square group. Crumb, flour and cracks only as far as they show at 38 px.
* `PartyHud` loads the two through `src/render/icon_textures.*` (mipmapped: the 128 px picture is drawn much smaller)
  instead of `hud_icons.png`; then that sheet and its part of `tools/textures/ui.py` (`--only hud`) go.
* Compare at the real size before finishing: shots at 720p and 1080p, UI scale 70, 100 and 130 %, on each skin. If the
  three foods are not told apart at 720p, simplify the shapes first, then ask the user before dropping one or making
  the count rows higher.
* The larger picture is there for other uses (a shop's food tile, plan coach's price), not part of this plan.
* Docs: ui.md (the icons), where-is-x (the counts' row), design.md if it names the old icons.

## Done (2026-12-24)

* As planned. All three foods stay. At 720p and 100 % (about 25 px) the apple and the loaf are plain; the slab is the
  weakest: a white block with a dark top and red marks. At 70 % the marks blur to pink.
* The agent's choices (the user was away): the crumb lighter and the rind darker than real, so that loaf and slab part on
  the dark wood skin; flour on the crust gives the loaf its edge there; two streaks one over the other (side by side they
  looked like a mouth). The gold keeps the talk tile's material, so it is less yellow than the painted one was.
* Tried: 1280x720 and 1920x1080, UI scale 70, 100 and 130 %, skins wood-iron and birch.

## Play-test

* `bin/game --play tests/play/hud-icons-rendered.txt`: the party bar, food and gold above the sundial: the coins look like
  the talk tiles' coin; the bread, the lašiniai and the apple are each recognized at your usual window size.
