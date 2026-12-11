# Glossary

The words used in the game, the code and the docs, and what they mean. One row per term, so a grep returns the whole
entry: `grep -i '| party ' docs/glossary.md`.

* **In game:** the word the player sees, empty for dev-only terms.
* **Code:** where the term lives (type, constant, function, file).
* A term with more than one meaning says so in its row.
* New term, or unsure of one: grep here first, add a row when you name a new thing.

Sections: [World](#world), [Party](#party), [Models](#models), [Tooling](#tooling).

## World

| Term | In game | Meaning | Code |
|---|---|---|---|
| outdoor map | | an open region of the world: heightmap terrain, water, roads and placed models ([design.md](design.md#world)) | |
| indoor map | | a dungeon, cave, castle or house, entered through a door from an outdoor map ([design.md](design.md#world)) | |
| metre | | the world's unit: 1 GL unit is 1 metre, Y up; x east, z south | `EYE_HEIGHT`, `CELL_METRES` |
| region | | an outdoor map: `content/maps/<name>/` with `region.map`, a heightmap and a surface map, 256 x 256 cells of 2 m (plan map-outdoor, [design.md](design.md#maps)) | `Region`, `world/region.h` |
| region.map | | a region's text: one keyword a line (`region`, `heights`, `surfaces`, `surface`, `water`, `edge`, `start`, `model`, `monster`, `door`), `#` comments, metres | `parseRegionText`, `world/map_lines.h` |
| heightmap | | a region's 16-bit grey PNG: a height sample per cell corner, metres = base + grey x scale | `Region::heights`, `heightAt` |
| surface map | | a region's indexed PNG: a surface kind per cell through the `surface N kind` legend | `Region::surfaces`, `readIndexedPng` |
| surface kind | | what the ground is: grass, dirt, sand, road, rock, lakebed; drives the ground texture (later footsteps, walking) | `SurfaceKind`, `SURFACE_NAMES` |
| lakebed | | the surface kind under water | `SurfaceKind::Lakebed` |
| placed thing | | what a map places by position: a model (decor), a monster group, a door, the start | `PlacedModel`, `PlacedMonster`, `RegionDoor`, `RegionStart` |
| decor model | | a static model placed on a map (trees), in metres, `media/models/decor/` | `PlacedModel` |
| chunk | | 32 x 32 cells of terrain drawn as one mesh, a pass per surface kind | `TerrainView`, `game/terrain_view.*` |

## Party

| Term | In game | Meaning | Code |
|---|---|---|---|
| party | | the four characters the player leads, in first person ([design.md](design.md#party)) | |
| turn mode | | combat paused between actions: each character and monster acts in turn; a key switches it on and off ([design.md](design.md#combat)) | |

## Models

| Term | In game | Meaning | Code |
|---|---|---|---|
| clip | | one animation of a model, one MD3 file (`<name>_att.md3`: the attack clip) | `ModelState`, `ClipFile` |
| reference clip | | the first clip of a model's list: required, sets the normalization of every clip (frame 0) | `ModelInfo::reference` |
| tier | | one of the three strengths of a monster family (base, giant, boss in dungeon-crawl's textures) | |

## Tooling

| Term | In game | Meaning | Code |
|---|---|---|---|
| draft plan | | an idea for later, `docs/plan/<slug>.<kind>.draft.<model>.md` (`sonet` simple, `opus` complex) ([plans.md](plans.md)) | `docs/plan`, `tools/plan.py` |
| version | | the game's version in `.version`, pride versioning `PROUD.DEFAULT.SHAME`, `-dev` after it while a plan waits for its play-test ([development.md](development.md#build-and-run)) | `tools/plan.py` |
| load gate | | the job cap and resource floors every compile, link and tidy goes through | `tools/load_gate.sh` |
