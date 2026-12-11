# Region generator and terrain editing tool

Status: solved 2026-12-11. Was: draft 2026-12-11, size M, needs [map-outdoor](map-outdoor.feature.md) first.

## Problem

Regions are 256 x 256 cells of heights and surfaces: too many to write by hand. Decided in [design.md](../../design.md#maps).

## Plan

* `tools/map/region_gen.py NAME --seed N`: the first draft of a region: seeded noise hills, a river or lake under the
  water height, roads between given points, flat spots for towns (`--flat X,Z,R`), surfaces from height and slope.
  Writes `heights.png`, `surfaces.png` and a skeleton `region.map`; refuses to overwrite an existing region.
* `tools/map/terrain.py REGION raise|lower|flatten|smooth|paint X Z RADIUS [AMOUNT|SURFACE]`: edits the PNGs in place.
  From the first draft on, the PNGs are the source: never generate a region again (AGENTS.md gets the rule, as
  dungeon-crawl's levels).
* Python tests of both tools (`make check` runs them).

## Choices (taken while implementing, the user away)

* Positions and lengths in metres, as region.map. `--flat X,Z,R`, `--lake X,Z,R`, `--river X,Z;X,Z;...` and
  `--road X,Z;X,Z;...` repeat; rivers and lakes only where asked (no random water). `--out DIR` writes elsewhere than
  `content/maps/NAME` (scratch regions in `tmp/`, the tests); `--size` below 256 for the tests.
* Heights: grey scale 0.01 m, base -20 m (-20 m to 635 m); water 0; hills from 1.5 m over the water up to `--hills`
  (30 m) of seeded fractal value noise (numpy, no new package). Order: hills, flats, roads, then water, so a river
  cuts a road (the bridge is the author's). Banks: the hills scaled down to the shore over 100 m, no cliffs.
* Surfaces: lakebed under the water, road, rock over 30 degrees, dirt over 20, sand up to 0.4 m over the water, else
  grass. The legend is SURFACE_NAMES' order (a test compares it with `surface.h`).
* region.map skeleton: the legend, `water 0`, a start (the first flat spot, else the middle), the flats, lakes, rivers
  and roads as comments, the command that made it; no edges, decor or monsters.
* terrain.py: a cosine falloff to RADIUS; flatten is flat inside half the radius (to the given height, else the
  centre's); smooth: three 5 x 5 box passes, STRENGTH 0..1; paint by cell centre, a kind must be in the legend.
  Heights out of the grey range are clamped with a warning. PNG formats are kept (16-bit grey, indexed with its
  palette); an edit by 0 leaves the files byte for byte.
* Checked: a scratch region (flat, lake, river, road) loads in `bin/game --map tmp/... --shot` and looks right.
