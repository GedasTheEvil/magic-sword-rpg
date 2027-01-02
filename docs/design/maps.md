# Maps

Part of the [design](../design.md): the map files, regions, indoor maps, movers, chests, traps, spell marks, the checker, the tools.

Units: metres, Y up (`BodyTuning::EYE_HEIGHT` in `src/world/body.h`). The world is outdoor regions and indoor maps, in our own
line-based text format ([Maps](#maps)).

## The map files

Decided in a grill session (2026-12-11); the plans that build it, in order: map-outdoor, map-tools, map-indoor,
first-person-movement, map-links, map-movers, map-check (`tools/plan.py find map`).

## Files

Our own line format: one keyword per line, one entity per line, `#` comments, metres; parsed at the boundary
into typed structs with line-numbered errors. No JSON, no TOML. A map is a directory in `content/maps/<name>/`.

```
region riverdale
wake riverdale                            # where the party wakes after it went down
hostile until old_fort                    # a rest here eats 2 food until the quest is done
heights heights.png scale 0.05 base -10   # metres per grey step, height of grey 0
surfaces surfaces.png
surface 0 grass
water 0.0
edge north highmoor 2                     # neighbour region, travel days
decor tree_oak 120.5 88.0 yaw 30
monster rat_giant 140 90 count 4 radius 6
door 200 64 screen smithy_riverdale
door 310 40 map old_mine entrance south
```

## Header

**Header** (plan map-common). Both kinds start with the same lines, read by one parser (`readHeaderLine`,
`src/world/map_lines.h`), each once: `region NAME` / `indoor NAME`; `title WORDS...` (the name shown: travel prompt, loading
screen, arrival, map screen; plan kernave-city); `faction ID` (plan reputation); `tax N` (percent on
every lesson's price, 0 to 100; [Lesson prices](skills.md#lesson-prices)); `music FILE` (plan map-music); `ambience ID` (plan nature-ambience); `wake MAP`:
where the whole party wakes after it went down, at that map's start (a region's `start`, an indoor map's first
entrance); without one, at this map's own start. An indoor map without a `faction`, `tax`, `music`, `ambience` or `wake` line
takes the one of the region its first `exit` leads to; `none` as the value says none and stops that (a house with no
birdsong). The checker wants a `wake` map that is there; the faction must be a factions.tsv id, and a region with one has a `tax`; the `music`
track a file in `media/sounds/music/`; the ambience `nature` for a region, a file in `media/sounds/nature/` for an indoor
map (`checkAmbience`). A region's alone:
`hostile [until QUEST]` (plan food-as-days): a rest there eats 2 food, from the quest's end 1; without `until` always.
An unknown quest is a map error; an indoor map takes no such line (a rest there eats 3). In the game every map has a `MapCommon` (`src/game/world_scene.h`: its name, header, decor boxes and looks),
`common(world)`.

## Outdoor regions

A heightmap (16-bit grey PNG) and a surface map (indexed PNG, one surface kind per cell, its
legend in the map file) on a grid of 2 m cells, 256 x 256 per region (512 m square); one water height per region; the
placed things (models, monsters, NPCs, doors, triggers) as text. The surface kind drives the ground texture, the
footstep sound and walkability (deep water). Regions load whole, no streaming.

## Region details

**Region details** (plan map-outdoor). The text is `region.map` in the region's directory. x runs east, z south, y up;
the PNGs' top row is the north edge (z = 0). Height sample (i, j) stands at a cell's north-west corner, (2i, 2j) m;
past the last row and column the edge's height holds. Surface kinds: grass, dirt, sand, road, rock, lakebed (the
ground under water), field, forest, moss (plan village-map: ploughed earth, the forest floor, a bog's moss); each has a texture and a normal map covering 4 m (`tools/textures/terrain.py`), blended from
one cell's centre to the next. `start X Z [yaw DEG]` is where `bin/game --map` puts the party without `--at` (yaw 0
looks north, 90 west). `decor ID` is a row of `content/tables/decor.tsv` (its model in metres), `monster ID` a row of
`monsters.tsv` (its model, texture and size); an unknown id is a load error with its line. A size over 256 cells, a
surface index without its legend line and a placed thing outside the region are load errors. `monster ID X Z ... yaw DEG` (plan
town-horses): one that stands, no `count`, no `wander`: it looks that way (0 north, 90 west), is not pushed off its place
and comes back to it after a flight. A `monster` line (indoors
too), an `item` or a `forage` line may end in `id KEY` (lower-case letters, digits, `_`; once per map and kind): the stable key a save
names its kills and picks by (plan game-state-complete; development.md, Saved data). Without one the key is the row id
and its ordinal among that row's lines (`rat:2`), so a line added before another of the same row moves the later
ones' keys: give the lines an `id` once saves exist and lines get added.
A region's `monster` line may end in `once` (after its `id KEY`): killed, it stays dead ([Reset](time.md#reset)); indoors an error.

`sound KIND X Z [radius METRES] [path X,Z;X,Z...]` (plan nature-ambience): a `river`, `lake` or `bog` heard in full
within the radius of its point, or of the line on through the path. The checker wants water (moss for a bog) within the
radius of each point.

`item ID X Z [yaw DEG] [id KEY] [returns]` (indoors `X Y Z`, no `returns`; plan promotion-quests) lays an item on the ground, drawn as
the decor row its `lies` cell names (`items/quest.tsv`, `misc.tsv`): picked up once, by anyone, with the use key or a click within
2.5 m, into the selected one's grid or the next one's with room; with room nowhere it stays ("No room for the ...").
It lies there whether its quest is given or not. With `returns` (plan map-items) the region's [reset](time.md#reset) lays it there again.

`fruit_tree DECOR ITEM X Z [yaw DEG] id KEY` (plan map-items): a tree the party picks ITEM from in its season ([items.md](items.md#items-to-use)), within
2.5 m of its trunk's edge. It stands for the tree's `decor` line too; DECOR's row names its `fruit`, a model of its own drawn while some are left. The
key is a must: the save counts the fruit by it.

## Indoor maps

Sectors, as Doom and Build: 2D polygons with a floor and a ceiling height (slopes allowed), walls
between them. Sectors may overlap in plan view when their height ranges do not (a gallery over a hall, a bridge over a
chasm); two sectors join through a shared edge where their heights meet; intersecting volumes are an error. The game
builds the mesh at load. Real 3D shapes (railings, statues) are placed MD3 models with a collision box (in the model
table; Movement, Blocking).

## Indoor details

**Indoor details** (plan map-indoor). The text is `indoor.map` in the map's directory; the same axes as a region's.
`sector ID floor H ceil H [floor-tex ID] [ceil-tex ID] [wall-tex ID] [floor-slope DX,DZ] [ceil-slope DX,DZ] poly X,Z
X,Z X,Z ...`: the polygon clockwise seen from above with north up (edge N runs from point N to the next); a height is
the one at the first point, a slope its rise a metre east and south. `textures FLOOR CEIL WALL` gives the textures a
sector does not name; `wall SECTOR EDGE tex ID [scale S] [offset U,V]` one edge's. An edge both sectors have (the same
end points, the other way round) joins them, also two sectors one above the other on the same edge (a hall and its
gallery). `light X Y Z radius R colour R G B [flicker F]`, `ambient L` (0 to 1), `water HEIGHT` (plan bog-cave: black
standing water over every floor below it, one height for the whole map; a floor over 1 m under it, too deep to wade, is an error), `decor ID X Y Z [yaw DEG]` (y: its
base, where rooms overlap the floor under a point is not one), `monster ID X Y Z [count N] [radius R]` (plan bat-cave: as a region's, y a height in the room it stands in),
`entrance ID X Y Z [yaw DEG]` (at least one;
`bin/game --map` starts at the first, `--entrance ID` at another). Load errors: a polygon under 3 points, crossing
itself or wound anticlockwise, a floor not under its ceiling, sector volumes that intersect, a light, decor, monster or
entrance in no sector, unknown ids. A decor row may carry a flame (decor.tsv `fire`: torch, brazier, lamp; `fire_at`: where on
the model): drawn with dungeon-crawl's fire particles and lit with its light wherever the model stands. The texture table is `content/tables/textures.tsv` (id, picture, surface). The party stands
on the highest floor within a step (0.5 m) of its feet with its height of room above (The body); an edge whose far
side has none is a wall to it.

## Looks

A sector names its floor, ceiling and wall textures; a `wall` line overrides one edge. Textures map in
world metres (2 x 2 m by default, a scale and offset per face). Every surface texture has a normal map (`<name>_n.png`,
as dungeon-crawl's surfaces), indoors and on the terrain, generated by Python texture tools; a texture table names
each one's surface kind. Lights: `light` entities and light-carrying decor models, an ambient level per map; the 16
nearest are drawn (`MAX_LIGHTS`), the checker warns where more meet. Baked lightmaps maybe later.

## Moving parts

A mover moves a sector's floor or ceiling between two heights (a door lifts its ceiling, a lift its
floor, a secret wall is a door with a wall texture), triggered by use, a switch, stepping on a sector or a key item.
Traps and finding secret doors: [Traps and secret doors](#traps-and-secret-doors).

## Mover details

**Mover details** (plan map-movers). `mover SECTOR floor|ceil FROM TO speed S trigger use|step|switch [key ITEM]
[stay|return SECONDS]`: the surface (its height at the sector's first point) starts at FROM; a trigger sends it to TO
at S m/s, the next one back (a trigger on the way turns it); `return` brings it back by itself after SECONDS at TO,
`stay` (the default) leaves it. The sector line gives the shape the checks read; both ends are checked too (floor
not over ceiling, no volume intersecting). A shut door is a ceiling mover from its floor; a secret wall is one whose
faces keep the wall texture; the wall pieces facing a door hang from it (their texture moves up with it). `use`: the
use key at one of its faces (the walls of the sectors it joins, from their side; the door rules of Links) or standing
in it; `step`: the party stepping onto its floor; `switch`: only switches. `switch SECTOR wall EDGE moves SECTOR...`
is used as a door on that wall and triggers the named movers (any trigger kind). `key ITEM`: some member must carry
the item (grid or doll), else "Locked: it takes the ITEM"; the key is not used up. The party rides the floor it stands
on; a surface that would squeeze it (a door closing on it, a lift lifting it into the ceiling) turns back. The movers
keep where they stand when the party leaves the map: back on it, a door opened is still open, a lift where it was left
(plan game-state-complete; one on its way moves on from there).

## Chests

**Chests** (plan dungeon-chests, 2026-12-24; the agent's choices, open to change; after MM; the screen: plan chest-screen, the user, 2026-12-28). `chest ID X Z level N [yaw DEG]
[gold DICE] [items N] [key ITEM] [trap KIND DIFFICULTY] [from QUEST] [holds ITEM...]` (indoors `X Y Z`; `holds` last; `from`, plan bandit-lair: there once the quest is done), its front to the south at yaw 0.
Opened with the use key or a click, from 2 m and in sight: its content is rolled the first time: gold (LEVEL d20 x 5 without its own dice),
N items (1) of the treasure level N (1 to 6, or the one below, as a corpse's; always so many) and those it `holds`. `key`: some
member must carry it. Then [its inside shows](screens.md#an-open-chest) and the party takes what it wants; an emptied one only says so. Hired help takes its share
as the gold is taken. What is left stays, gold too, quest items too, and can be fetched later. The save keeps what is opened, what was left and
what the party identified in it; nothing on the map screen. A chest is for finds: nothing can be put into one. Everything in a chest should fit its grid of
14 x 9 cells (a unit test over the shipped ones; what does not fit waits and shows once there is room). Placed: the bat cave's nook (level 1); the bog cave's dry nook (2) and peat
bank (3, a healing potion); the fire proving grounds' east nook (3, a potion of fire resistance) and the hall of the
bowls (2). The checker: on a dry floor or ground, in reach.

## Traps and secret doors

**Traps and secret doors** (plan traps-secret-doors, 2026-12-26; the agent's choices, open to change). A thing has a
difficulty, 1 to 20; a skill's power is its level x 1, 2, 3 by rank, a grandmaster's enough for anything (as Identify
item). Enough or not: no roll. **Perception** is the party's best conscious member's and works by itself, in sight, from
4 m (a chest) or 5 m; **disarm traps** is the selected character's.
* The traps ([traps.tsv](../../content/tables/traps.tsv)): poisoned needle (2d6 poison and poisoned, who opens only), flame
  and frost (3d6), falling stones (2d8+2), foul air (2d6 body and weak), these the whole party. Resistances count; who
  could perceive it alone takes half; it never does worse than unconscious. The worst roll is at most a third of a
  party's health at the dungeon's level.
* A chest's `trap KIND DIFFICULTY`: perceived, the hint names it and Space disarms it (the next Space opens), or sets it
  off with too little power, the chest still shut; Shift + Space opens without trying. Not perceived: nothing tells of it,
  it goes off and the chest opens.
* A floor's `trap ID SECTOR KIND DIFFICULTY` (indoors, a sector at most 1.6 m wide, dry, no mover; no needle): a step on it
  sets it off, once. Perceived: a plate shows (`trap_plate`), Space within 2 m disarms it or sets it off. Monsters never
  set one off. Make it so the party can walk round it.
* A secret door: `mover SECTOR ceil ... trigger use secret DIFFICULTY`, 1.6 m wide, 2.1 m high, no key, no `return`. Shut,
  the wall's texture runs on over it. Perceived: a thin crack round it (`secret_line`) and a hint. Space opens it seen or
  not; it never shuts again. The minimap and the map screen leave out what lies behind it while it is shut.
* Far Sight on the minimap, across its whole square at any zoom, perceived or not: from master armed traps light blue, at
  grandmaster shut secret doors white ([magic.md](magic.md#as-built)).
* The save keeps what is seen and spent. The checker: a trap's sector and kind, what a secret door hides is reachable, and
  no monster, lying item, mark or exit (what a quest may need) only behind one.
* Placed: the bat cave's chest (needle 2); the bog cave's nook (needle 4), peat bank (foul air 8), narrow way (stones 6),
  a small peat room off the root chamber's east side (door 6, a chest of level 3); the fire proving grounds' east nook
  (flame 8), way east (flame 5), a keeper's cell west of the hall of the first fire (door 8, a chest of level 3).

## Spell marks

**Spell marks** (plan fire-proving-grounds; for the other elements' proving grounds too). `mark ID DECOR X Y Z spell SPELL
becomes DECOR|none [yaw DEG] [moves SECTOR...] [hint WORDS...] [says WORDS...]` (the last three, each to the next, at the
line's end): a decor that a spell's missile changes for good (dry roots a Fire Bolt burns away, a cold bowl it lights).
Only a bolt or a spark of its own spell strikes it; another's stops there and the message line says it changes nothing.
A cast at no target flies at the closest monster in view, else at the closest mark of its spell; a click or a scroll's
drop aims at the mark under it. `moves` doors open once every mark that names them is struck, and stay open. `hint` shows
once the party looks at the mark, in line and within 5 m, `says` when struck. A standing mark blocks its decor's box, monsters neither see nor come through it. Struck
marks and their doors are saved. So that nobody is ever shut in, load errors: a moved door that could close (not a rising
ceiling with trigger `switch`, a key, `return`, a switch's too), a spell no scroll casts. The checker strikes every mark a
place reached has in line within 20 m; one it never does is an error, the spells needed are a note (`-v`).

## The body

The party is one cylinder, radius 0.4 m, height 1.8 m, eyes at 1.6 m; it steps up 0.5 m, walks slopes
up to 40 degrees, jumps about 1 m up and 3 m across, takes fall damage from 6 m. One tuning header in the GL-free
library holds these (`src/world/body.h`); the movement and the checker both read it.

## Checks

`bin/mapcheck`: no warnings on any shipped map. Errors: an unreachable door, entrance, spawn, forage spot or treasure; a
link without its way back; an arrival on unwalkable ground; intersecting sector volumes;
a walker's path that a fence shuts with no gap, a walker or a monster placed in a wall (plan creatures-fences).
A path that needs a jump is reported, not failed; a one-way drop needs another way back or an `intended` mark. A bare
unreachable area is fine.

## Check details

**Check details** (plan map-check; the agent's choices, open to change). `bin/mapcheck [-v] MAPDIR...` moves the body
with the movement itself (`moveBody`, body.h, the decor's boxes; monsters move, they block no way): from every arrival
(a region's start, the fronts of its map doors, every 8 m along an edge with a neighbour; an indoor map's entrances) it
walks a grid's step (indoors 0.5 m, outdoors a 2 m cell) eight ways from every place reached, and jumps where a walk is
stopped or drops. Movers start at FROM; one is free once its trigger is in reach (a `use` face or standing in it, a
`step` on its floor, a switch naming it): a door then stands open, a lift at either end (the party rides it). A key
counts as carried, so a key behind its own door is not found: no shipped map locks a door with one, the check comes with
the first that does. Errors: a door, exit, switch, mover's trigger, chest, lying item or monster (within 3 m) out of reach; an arrival
with no walkable ground within 2 m; a door, chest, item, monster, walker, forage spot or start past the walk limit
(8 m inside the edge, plan region-borders); a link to a map that is not there, an entrance it lacks, or with no way back (a
region door and the map's exit to it, two indoor maps' doors, two regions' opposite edges); a place reached with no
way back to a way out (an exit, a map door, an edge with a neighbour, the region's start), once per such area, at the
one-way drop, slope, jump or arrival into it. Warning: more lights than the game draws (16) reaching one place. Notes
(`-v`): the places reached, those only a jump reaches, the sectors never stood in. Errors and warnings fail `make
check`. No map needs an `intended` mark yet; it comes with the first one-way drop meant so.

## Tools

No graphical editor yet: agents write the text, the user reviews pictures. A top-down render of any map
(outdoor: shaded heights, contours, surfaces, labelled marks; indoor: sectors by floor height, walls, doors, a height
filter). `tools/map/region_gen.py` makes a region's first draft from a seed; from then on its PNGs are the source,
edited with `tools/map/terrain.py` (raise, flatten, smooth, paint), never generated again. Its decor: `tools/map/decor.py`
scatters trees and bushes by surface and area and places a set of decor (a farmstead) at a spot, each run in a marked
block of region.map that a rerun replaces (plan decor-tool); hand-placed lines stay. `tools/map/dungeon_gen.py` makes an
indoor map's first draft from a short text of rooms and the ways between them (passage, slope, stairs, door, secret door, crawl;
plan dungeon-draft): run once too, then `indoor.map` is the source; the monsters, chests and decor are the author's. `bin/game --map PATH --at X Z`
(with `--shot`) shows a place at ground level.
