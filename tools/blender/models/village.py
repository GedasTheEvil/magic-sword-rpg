"""Procedural village buildings and man-made decor (plan village-buildings): the old Baltic wooden village of
Laumkiemis and its hill fort. Buildings MM's way: solid exteriors, the door opens a building screen, no interiors.
Static decor, as field.py: real metres, origin on the ground at the middle of the footprint (the pier: its shore end;
the well sweep: the well).

    MCP:  p = ".../tools/blender/models/village.py"; g = {"__file__": p, "__name__": "village"}
          exec(open(p).read(), g); g["build"](bake=False)      # then g["export"](objs)
    CLI:  blender -b --python tools/blender/models/village.py -- [--export] [--bake] [--only smithy,pier] [--review OUT_DIR]

Blender space: Z up, metres; the engine draws decor at file scale. Every building faces -Y here, +z in the game's
frame (the exporter's (x, z, -y)): its door sits at x = 0 on the front face of its decor.tsv box (the map's `door`
line goes there, turned by the decor's yaw). The rest of the decor.tsv box column: "Z" is the game's, -Y here.

The building parts (log_walls, gable_roof, opening frames):

* Log walls: horizontal round logs, the courses of the side walls half a log above the front and back walls', their
  ends crossing at the corners and sticking out (saddle-notched corners). Openings are cut from the logs and framed
  by boards; doors are plank leaves, windows a dark pane, a pale frame and open shutters. The side walls carry on up
  as the gables, each log shorter, under the roof. Sill stones under the corners and along the walls.
* Gable roofs: two slabs, thatch (thick, bumpy, a round ridge) or shingles (thin, a ridge log), the eaves and the
  gable ends overhanging. The wind boards (vejalentes) along the gable edges cross above the ridge and end in carved
  horse heads (zirgeliai).

What each is, its box in decor.tsv (game frame: X across, Z out of the front, metres):

* log_house: a dwelling, 6 x 4.5 m, thatched, a door and two windows in front. Box 6.5 x 5 x 2.4.
* log_house_small: a smaller dwelling, 4.6 x 3.8 m, thatched, one window. Box 5.1 x 4.3 x 2.2.
* log_house_shingle: a dwelling, 7 x 5 m, shingled, two windows and one on each side. Box 7.5 x 5.5 x 2.5.
* log_house_elder: the elder's house, 9 x 6 m, shingled, a gabled porch (prieangis) on two posts in front of its
  door, its plank floor a step up (its own box, 0.3 m: the party steps onto it). Boxes: the house, the porch floor.
* smithy: 6 x 5 m, its front open (no front wall: the party walks in under the roof); a stone forge against the back
  wall with its fire (brazier, on the embers), bellows, an anvil on a stump, a water tub. Boxes: the three walls, the
  forge, the anvil.
* tavern: the karcema, a long house 12 x 6.5 m, shingled, a wide double door, four windows in front.
* granary: the kleti, 5 x 3.6 m, raised on stones, a gallery along its front under the long front eave (a plank floor
  on the stones, carved posts). Box: the body and the gallery.
* barn: 10 x 7 m, walls of upright planks on a post frame, plank gables, a steep thatch, a wide double plank door.
* well_sweep: the svirtis: a log crib round the well, a forked post 2.2 m to the west (-x) carrying a long pole, a
  stone tied to its short end, the bucket on a rod over the well. Boxes: the crib, the post.
* altar: the aukuras, a round mound of stacked stones, 1.8 m across and 1 m high, a flat stone on top with charred
  logs and embers, its fire (brazier) on them. Box 1.8 m wide, 1.6 m high: not jumped onto.
* pier: planks on posts, 1.6 m wide, 8 m long out of its front (+z in the game; origin at the shore end), the deck
  0.35 m above the origin, the posts reaching 2 m below it into the lake. Box: the deck, a step high.
* palisade: a straight stretch 6 m long (along x) of pointed stakes 3 m high, two rails behind (+Y, inside).
* palisade_gate: the gate: two log towers (2.4 m square, 4 m to the eaves, shingled) 3.6 m apart, a beam over the way,
  the plank gate leaves standing open inwards. The towers' logs go on 1.1 m below the base, for uneven ground (plan
  gate-tower-gaps). 8.8 m wide (the log ends): a palisade's end meets each side. Boxes: the towers, the
  leaves.
* haystack: a stack of hay round a pole, ~2.8 m across, 3.2 m high. Box: the one round its model.

The village props (plan village-props):

(The two windmills are placed as two models each, the mill and its turning sails: run ../turn_sails.py after an export.)
* windmill: the Baltic mill, a smock mill as in Lithuania (design.md, Buildings of the peoples): an octagonal
  fieldstone base 7.4 m across and 1.9 m high, its door at the back; on it a tapered octagonal tower clad in shingles
  (3.3 m to the corners at the foot, 1.9 m at the top, 9.6 m up), small windows; a curb and a boat-shaped shingled
  cap, four lattice sails in an X on the front (+z in the game), the hub 10.4 m up. Box: the base, high enough not
  to be jumped onto.
* windmill_post: the post mill (stulpinis malunas) of Slavic or Germanic villages: a plank body 3.4 x 4 m on a thick
  post over a trestle (two crossed sill beams on stones, four quarter bars), its floor 3.9 m up, a shingled gable roof (ridge front to back), four lattice
  sails in an X on the front (+z in the game: the breast), their hub 7.4 m up, the tips 11.8 m; at the back the door,
  a landing, the ladder down and the tail pole. Boxes: the trestle up to the body, the ladder and the tail.
* stable: a long low log house 10 x 4.5 m, 2.6 m to the eaves, thatched, a wide double door, its right leaf open on a dark
  stall with straw (plan peoples-outbuildings; the other peoples' stables: outbuildings.py), a hay rack against the front wall left of
  it, a hitching rail 2 m out on the right. Boxes: the house, the rack, the rail.
* flower_bed, flower_bed_long: a round bed 1.5 m across edged with stones, a long one 2.4 x 0.8 m in a wattle;
  peonies, marigolds, lilies and rue. Boxes: the bed, 0.6 m high (jumped over, not walked through).
* cart, cart_hay: a two-wheeled farm cart, ladder sides, its shafts forward (+z) resting on the ground (the cart tips
  forward on its axle); cart_hay loaded with hay. Boxes: the bed and wheels, the shafts low.
* cart_burnt (plan saturn-signs): the broken cart burnt black, salt in its bed.
* cart_broken, bell_broken (plan promotion-quests): the cart with a wheel off, down on that side; a cracked bronze church
  bell on its side, 0.8 m across the mouth.
* coach, coach_bow (plan town-horses): the coaches' covered wagon, 3.4 m long, its level shafts 4.15 m out of its middle
  on props; the horse (`horse_harnessed`) stands 3.15 m out of the front. coach_bow with the Slavic shaft bow and its
  bells. Boxes: the wagon alone, the horse must get out of the shafts.
* barrel, barrel_stack: a stave beer barrel with four iron hoops, 0.9 m high, standing; three on their sides on two
  chocks, two below and one on top. Box: the one round its model.

The magic guilds (plan magic-guilds; each a shop for its members, design.md Magic guilds):

* guild_fire: the Guild of Fire, a log house 5.5 m across and 8 m deep, its gable to the front (built with the ridge
  along x and the door in the left wall, then turned a quarter: turn_part), on a fieldstone plinth 0.55 m high,
  shingled; a red sun disc on the front gable, two carved posts by the door with red flame finials, stone steps up
  to the door, a smoke louvre on the ridge. Its fire altar is the `altar` decor placed in front of it. Box 6.1 x 8.6 x 2.8.
* guild_air: the Guild of Air, a two-storey log tower 4.6 m square, 5.2 m to the eaves, a plank gallery round its
  upper storey on posts, a square shingled spire over it to 9.6 m, a pole on top with a weather vane (vetrunge:
  a carved board, blue and red), a blue eight-pointed star over the door, chimes of bone and iron hanging from the
  gallery's rail. Box 5.2 x 5.2 x 4.

The duke's castle (plan duke-castle; on Kernavė's highest hill fort, tools/map/sets/duke_castle.tsv rings it with
palisade stretches):

* castle_gate: the gate tower over the ramp: two log piers 1.5 x 4 m either side of a 3 m way, an upper storey of logs
  6 x 4 m across both from 3.4 m up (three slits in front, one each side, a door at the back), shingled, its ridge
  along the palisade; the plank leaves standing open inwards against the piers. 7.7 m wide (the log ends): the
  palisade meets each side. Boxes: the piers, the leaves.
* castle_tower: a corner tower, logs 3.6 m square and 6.4 m high, slits up its walls, a door at the back (the yard),
  a square shingled roof to a point and a pole. Box 3.9 x 3.9 x 6.
* duke_hall: the duke's hall, a long log house 16 x 8 m, 3.2 m to the eaves, shingled, a wide double door under a
  porch (the elder's, wider: `porch`), eight windows round it, two smoke louvres on the ridge, the duke's sign over
  the door (a red shield, two white spears crossed: our own). Boxes: the house, the porch floor, its posts.

The guilds of water, earth, body, spirit and mind (plan guild-houses), each with its school's sign on its front, the
spellbook's (`school_sign`), in the school's colour; the magic guilds' other five:

* guild_water: a shingled log house 7 x 5 m, its eaves to the front, blue boards carved in waves along them; a gabled
  roof on two posts over the door, blue cloths hanging by it, dyed cloths drying on a rail (right), a roofed fieldstone
  well with a windlass (left). Boxes: the house, the well, the drying rail, the door roof's posts.
* guild_earth: a house dug into the ground: a turf roof 9 m across down to the grass, running out into a hill at the
  back, a fieldstone gable with the door between two great stones under a slab; the way to it between two banks held by
  boulders, a standing stone at the end of each; juniper and boulders on the roof, a ring of stones round its smoke
  hole. Boxes: the house (higher than its eaves: not climbed), the hill behind, the banks with their stones.
* guild_body: a thatched log house 7.4 x 4.8 m, its deep front eave on posts, bunches of herbs drying under it in two
  rows, a gablet in the thatch over the way in, two herb beds between the posts, a stone mortar by the door. Boxes: the
  house, the beds with their posts, the mortar.
* guild_spirit: a log house 5 m across and 7 m deep, its gable to the front, under a roof as steep as a spire (66 degrees,
  9.5 m to the crossed horns), white carved boards, a gold sun and a moon on the gable; four carved, roofed poles
  (`roofed_pole`: stogastulpiai, an ancestor's face, suns) along the way to the door. Boxes: the house, the poles.
* guild_mind: a closed yard 9 x 10 m: a plank wall on a fieldstone foot, capped with shingles, shut plank gates under a
  small roof (the map's `door` goes there), behind it a low dark log house, a tree, a pool, a bench. Box: all of it.

The plank door in the rock (plan cave-doors; still, it never opens): a leaf of five rough planks, 1.2 x 2.1 m, strap
hinges and a ring, in a frame of round logs (`plank_door`). The origin is at its foot, the front to -Y as the
buildings':

* cave_door: outdoors, in a hillside: boulders either side and over the lintel, a body of rock 2.9 m deep behind it
  that the slope buries (made for a slope of about 45 degrees). The leaf's face at y = 0. Box 3.4 x 3 x 3.1.
* cellar_door: the door and its frame alone, for a flat wall indoors: the wall at y = 0, the door in front of it, its
  hinges on the other side (the cave door seen from behind). Box 1.8 x 0.3 x 2.5.

The other peoples' houses (plan peoples-houses; design.md, Buildings of the peoples), their gables to the front:

* timber_frame_house: the Germanic house (Fachwerk), two storeys 6.2 m across and 7.6 m deep on a fieldstone plinth, dark
  beams (posts, rails, braces, crosses) with lime-white infill, the upper storey jutting out 0.38 m over the front and
  the back on its joists, a steep roof of red clay tiles to 9.4 m, a stone chimney. Box: the ground floor.
* izba: the Slavic log house, 6.2 m across and 7.4 m deep, honey-coloured logs, a board roof, a pale carved surround
  (nalichnik) and blue shutters at each window, scalloped boards up the gables with a "towel" hanging from their
  joint, one horse's head at the front end of the ridge log; a porch on turned posts, its floor two steps up (0.6 m).
  Boxes: the house, the porch floor, the step, its posts.
* wooden_church: the Christian church, 15 m long: a bell tower 3.5 m square at the front (the pointed door in it, sound
  holes, a flared shingled spire, a cross 16.8 m up), the nave 6.8 m wide, a narrower chancel at the back; tarred
  upright planks with battens, pointed windows, shingles. Boxes: the tower, the nave, the chancel.

The temple of the old gods (plan church-temple; by Kernave's oak, and later in Pagirys' grove):

* oak_temple: a square hall of oak logs, 7 x 7 m, 2.8 m to the eaves, under two shingled roofs, one over the other: the
  lower one hipped, a smaller log storey with smoke slits through it (the eternal fire's), a steep hipped roof on that to
  8.6 m, a gold sun on a pole on top; a gabled porch on two posts over the wide door, a gold sun in its gable, carved
  roofed poles (`roofed_pole`) either side. Boxes: the hall, the porch's posts, the poles.

* grove_temple (plan grove-temple): the village's own, in Pagirys' grove, small and round where the town's is square: an
  eight-sided room of upright oak trunks, 5.4 m across, in a ring of eight carved oak columns on a fieldstone floor, one
  eight-sided shingle roof over both, on it a smoke lantern (decor.tsv's `fire` smoke) with its own cap and a gold sun,
  7.6 m up. Over the door a gable with horse heads, a gold oak on red in it; bunches of herbs between the columns, faces cut
  into the four front ones. Boxes: the room (3, the door in the first), the floor (3), the columns.

The bajoras' hall of Medvegalis (plan pagan-chief), older and rougher than the duke's:

* chief_hall: a log hall 12 x 7 m, 2.9 m to the eaves, under a steep thatch with horse heads, a wide double door under a
  porch, three round painted shields hung each side of it, two carved roofed poles (`roofed_pole`) before it. Boxes: the
  house, the porch floor (a step), its posts, the poles.

The Baltic bathhouse (plan pirtis; the user's pictures of a smoke bath, a `dumine pirtis`):

* pirtis: a low long hut, a steam room of dark smoked logs 4.4 x 3.8 m (left), a front room of upright boards with a low
  plank door of honey-coloured boards (right), one thatch over both, no chimney (decor.tsv's `fire` smoke seeps out along
  the ridge). One small low window with a carved frame. Under the eave a pole with its bath whisks (`vanta`: birch, oak,
  twig handles up), flax and oats (`seed_bunch`), a linen towel; another pole on the left gable. Field stones heaped along
  the logs, firewood by the door, a stave tub. Boxes: the hut, the stones, the firewood, the tub.

The Slavic bathhouse (plan banya), told from the pirtis by its bright logs, its carved white boards and its chimney:

* banya: a small log house 4.4 m square, honey-coloured, its gable to the front, a board roof running out over an open
  porch 1.6 m deep: turned posts, a blue gable board with a white sun, scalloped white boards with a "towel", a horse's
  head on the ridge log. A tarred plank door (left), a small carved window (right) over a bench with two pails, green
  bath whisks (`vanta`) on the porch's beam. A whitewashed stove chimney behind the ridge (decor.tsv's `fire` chimney
  smoke). Firewood along the right wall, a water barrel at the porch's corner. Boxes: the house, the porch floor, its
  posts, the bench, the firewood, the barrel.

The guards' things in the hill fort (plan fort-guards), the front to -Y:

* guard_tent: a ridge tent of undyed linen for two, 2.6 m across, 3.4 m deep, 2 m high, on two crossed pairs of poles and
  a ridge pole; its front flaps folded back over a dark inside (no way in), pegs and ropes at the sides. Box: the cloth.
* archery_target: a straw butt 1.1 m across, bound with rope, painted with a red ring and spot on linen, on a three-legged
  stand; four arrows in it. The front (the face shot at) to -Y. Box 1.2 x 0.9 x 1.7.
* training_tent (plan training-tent): the old warrior's, a big one in guard_tent's style: 6 m across, 5 m deep, 3 m high, low
  walls under a slack roof, a dagged hem and a red woven band along the edges, its one front flap tied back to the side over
  a dark inside, a shield and two wooden swords by it, a red pennon on the ridge pole. Box: the cloth; the ropes and pegs outside it.
* practice_post (plan training-tent): an oak post bound with straw rope, a cross arm, hacked by wooden swords. Box: the post.

Closed, opaque meshes (but for faces other parts hide: `raised`, `sides_only`); textures RGB, albedo x ambient occlusion, no metal (trees.py). Wood grain, plank seams and
shingle rows are procedural, in object space, by the axis the part runs along (the `_x`, `_y`, `_z` materials).
No normal maps: the engine draws models without them (only the terrain and the indoor walls have them).

Files: media/models/decor/<name>.md3, media/textures/decor/<name>.png (1024; the small ones 512, TEX_SIZE).
"""

import importlib
import math
import os
import random
import sys

import bpy
from mathutils import Matrix
from mathutils import Vector as V
from mathutils import noise

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402
import field  # noqa: E402
import trees  # noqa: E402

importlib.reload(common)
importlib.reload(trees)
importlib.reload(field)
from common import REPO, Builder, cone, ellipsoid, orient, transform, tube  # noqa: E402
from trees import colour_ramp, fresh, lumpy, multiply, noise_ramp, normal_z, revolve  # noqa: E402

COLL = "village_new"
MODELS = ["log_house", "log_house_small", "log_house_shingle", "log_house_elder", "smithy", "tavern", "granary",
          "barn", "well_sweep", "altar", "pier", "palisade", "palisade_gate", "haystack", "windmill", "windmill_post", "stable", "flower_bed",
          "flower_bed_long", "cart", "cart_hay", "cart_broken", "cart_burnt", "coach", "coach_bow", "bell_broken", "barrel", "barrel_stack", "guild_fire", "guild_air", "castle_gate", "castle_tower",
          "duke_hall", "cave_door", "cellar_door", "timber_frame_house", "izba", "wooden_church", "guild_water", "guild_earth", "guild_body",
          "guild_spirit", "guild_mind", "oak_temple", "guard_tent", "archery_target", "chief_hall", "pirtis", "banya",
          "grove_temple", "training_tent", "practice_post"]
TEX_SIZE = {"well_sweep": 512, "altar": 512, "pier": 512, "palisade": 512, "haystack": 512, "flower_bed": 512, "flower_bed_long": 512,
            "cart": 512, "cart_hay": 512, "cart_broken": 512, "cart_burnt": 512, "bell_broken": 512, "barrel": 512, "barrel_stack": 512,
            "cellar_door": 512, "guard_tent": 512, "archery_target": 512, "practice_post": 512,
            "pirtis": 2048, "banya": 2048, "grove_temple": 2048}  # default 1024
# Thin parts that would get less than a texel across (glazing bars, hinges): their tag's scale in the unwrap.
BOOST = {name: {"bar": 1.6, "iron": 1.6} for name in ("timber_frame_house", "izba", "wooden_church")}
BOOST.update({name: {"pestle": 3.0, "mortar": 1.5, "bloom": 3.0, "leaf": 2.0, "stem": 3.0, "stems": 2.0, "tie": 3.0, "cord": 3.0, "rope": 3.0, "sign": 1.6, "face": 2.5, "sun": 2.0,
                     "iron": 1.6} for name in ("guild_water", "guild_body", "guild_spirit", "guild_mind", "oak_temple")})
BOOST["chief_hall"] = {"face": 2.5, "sun": 2.0, "shield": 1.6}
BOOST["grove_temple"] = {"face": 2.0, "sun": 1.6, "sign": 1.6, "tie": 2.0, "cord": 2.5, "bloom": 2.0, "bead": 1.6}
BOOST["pirtis"] = {"vanta": 1.5, "twig": 2.0, "tie": 1.6, "cord": 2.5, "stalk": 3.0, "seed": 1.6, "cut": 1.3, "rail": 1.6, "hoop": 1.6, "handle": 1.6}
BOOST["banya"] = {**BOOST["pirtis"], "bar": 1.6, "firewood": 0.8}
BOOST["training_tent"] = {"band": 1.6, "face": 1.6, "rope": 2.0, "peg": 1.6, "sword": 2.0}
SHARP = {"timber_frame_house": 40, "wooden_church": 40}  # degrees an edge turns to shade hard; default 60 (round logs)
SPACING = 16.0  # spread along X in the scene (bake/review only; export is at the origin)
SINK = 0.2  # posts and stones below the ground
LOG_R = 0.13  # a wall log's radius
EXT = 0.25  # the log ends past the corners

COL = {
    "wood": (0.30, 0.25, 0.19),
    "wood_dark": (0.12, 0.10, 0.08),
    "wood_pale": (0.47, 0.42, 0.35),
    "plank": (0.36, 0.30, 0.22),
    "plank_dark": (0.15, 0.12, 0.09),
    "plank_pale": (0.52, 0.46, 0.37),
    "shingle": (0.40, 0.38, 0.35),
    "shingle_pale": (0.52, 0.50, 0.46),
    "shingle_dark": (0.10, 0.09, 0.08),
    "thatch": (0.45, 0.38, 0.25),
    "thatch_dark": (0.22, 0.18, 0.12),
    "thatch_pale": (0.60, 0.53, 0.38),
    "thatch_moss": (0.22, 0.26, 0.11),
    "hay": (0.62, 0.54, 0.30),
    "hay_dark": (0.36, 0.30, 0.15),
    "hay_pale": (0.75, 0.68, 0.42),
    "trim": (0.66, 0.68, 0.66),
    "pane": (0.05, 0.06, 0.07),
    "iron": (0.12, 0.12, 0.13),
    "leather": (0.28, 0.17, 0.10),
    "ember": (0.05, 0.04, 0.04),
    "ember_glow": (0.55, 0.16, 0.04),
    "water": (0.03, 0.05, 0.06),
    "soil": (0.10, 0.07, 0.045),
    "shingle_old": (0.17, 0.13, 0.10),
    "shingle_brown": (0.27, 0.22, 0.17),
    "stone_grey": (0.30, 0.29, 0.27),
    "stone_pale": (0.45, 0.42, 0.38),
    "stone_red": (0.42, 0.20, 0.13),
    "stone_ochre": (0.50, 0.32, 0.17),
    "leaf": (0.10, 0.22, 0.06),
    "rue": (0.14, 0.21, 0.13),
    "marigold": (0.85, 0.36, 0.03),
    "peony": (0.75, 0.18, 0.32),
    "lily": (0.88, 0.85, 0.76),
    "paint_red": (0.46, 0.10, 0.05),
    "paint_blue": (0.13, 0.22, 0.42),
    "bone": (0.74, 0.69, 0.58),
    "timber": (0.085, 0.055, 0.035),
    "timber_dark": (0.035, 0.022, 0.015),
    "timber_pale": (0.15, 0.10, 0.065),
    "lime": (0.66, 0.61, 0.50),
    "tile": (0.36, 0.115, 0.055),
    "tile_pale": (0.46, 0.17, 0.08),
    "tile_dark": (0.10, 0.035, 0.02),
    "honey": (0.40, 0.23, 0.10),
    "honey_dark": (0.16, 0.085, 0.035),
    "honey_pale": (0.56, 0.36, 0.18),
    "carved": (0.74, 0.70, 0.60),
    "board": (0.23, 0.17, 0.12),
    "board_dark": (0.09, 0.065, 0.045),
    "board_pale": (0.34, 0.27, 0.20),
    "cloth_blue": (0.055, 0.19, 0.50),
    "cloth_deep": (0.03, 0.09, 0.27),
    "linen": (0.72, 0.70, 0.62),
    "turf": (0.13, 0.19, 0.055),
    "turf_dark": (0.05, 0.075, 0.025),
    "turf_pale": (0.27, 0.30, 0.10),
    "earth": (0.17, 0.115, 0.07),
    "herb_green": (0.20, 0.27, 0.09),
    "herb_grey": (0.36, 0.40, 0.30),
    "herb_brown": (0.33, 0.25, 0.12),
    "yarrow": (0.80, 0.78, 0.68),
    "wort": (0.80, 0.56, 0.06),
    "heather": (0.44, 0.20, 0.42),
    "gold": (0.72, 0.50, 0.14),
    "bronze": (0.25, 0.165, 0.065),
    "verdigris": (0.13, 0.24, 0.17),
    "paint_violet": (0.20, 0.09, 0.33),
    "tarred": (0.135, 0.080, 0.045),
    "tarred_dark": (0.05, 0.030, 0.018),
    "tarred_pale": (0.21, 0.135, 0.08),
    "charred": (0.05, 0.045, 0.04),  # plan saturn-signs: the burnt cart
    "charred_dark": (0.012, 0.011, 0.01),
    "charred_pale": (0.14, 0.125, 0.11),
    "smoked": (0.185, 0.135, 0.095),
    "smoked_dark": (0.07, 0.05, 0.035),
    "smoked_pale": (0.30, 0.235, 0.175),
    "carved_old": (0.27, 0.20, 0.14),
    "cut_wood": (0.55, 0.38, 0.21),
    "vanta_birch": (0.40, 0.25, 0.13),
    "vanta_oak": (0.30, 0.16, 0.09),
    "vanta_pale": (0.52, 0.40, 0.25),
    "vanta_green": (0.27, 0.28, 0.13),
    "vanta_dark": (0.10, 0.06, 0.035),
    "flax": (0.50, 0.29, 0.09),
    "cobble_red": (0.36, 0.20, 0.145),
    "cobble_grey": (0.27, 0.26, 0.25),
    "cobble_pale": (0.46, 0.40, 0.34),
}


# ---------------------------------------------------------------- materials


def wood_material(axis, col="wood"):
    """Weathered grey-brown wood, the grain along `axis` (the noise stretched across it); `col`: another wood's colours."""
    mat, nt = fresh("village_%s_%s" % (col, axis))
    coord = nt.nodes.new("ShaderNodeTexCoord")
    stretch = tuple(0.8 if a == axis else 10.0 for a in "xyz")
    grain = noise_ramp(nt, coord, 2.5, 6.0, (0.4, 0.0), (0.62, 1.0), stretch=stretch, rough=0.65)
    out = colour_ramp(nt, grain.outputs["Color"], [(0.0, COL[col + "_dark"]), (0.45, COL[col]), (1.0, COL[col + "_pale"])])
    blotch = noise_ramp(nt, coord, 1.1, 3.0, (0.35, 0.78), (0.65, 1.12))
    out = multiply(nt, out, [blotch.outputs["Color"]])
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    common.relief(nt, (common.along(nt, grain.outputs["Color"], axis), 0.01))  # a log's sawn end stays flat
    common.detail(mat, "wood", axis=axis)
    return mat


def planks_material(axis, col="plank", name=None):
    """Boards side by side, their seams at steps of `axis` (x: boards on a wall along x, or a deck's along y), the grain
    up the boards; each board a little lighter or darker; `col`: other boards' colours; `name`: when a wood has the colour's."""
    mat, nt = fresh("village_%s_%s" % (name or (col if col != "plank" else "planks"), axis))
    new, link = nt.nodes.new, nt.links.new
    coord = new("ShaderNodeTexCoord")
    wave = new("ShaderNodeTexWave")
    wave.wave_type = "BANDS"
    wave.bands_direction = axis.upper()
    wave.wave_profile = "SAW"
    wave.inputs["Scale"].default_value = 1.6  # boards ~0.2 m wide
    wave.inputs["Distortion"].default_value = 0.0
    link(coord.outputs["Object"], wave.inputs["Vector"])
    seam = colour_ramp(nt, wave.outputs["Fac"], [(0.0, (0.3,) * 3), (0.04, (1.0,) * 3), (0.96, (1.0,) * 3), (1.0, (0.45,) * 3)])
    stretch = (8.0, 8.0, 0.6) if axis != "z" else (8.0, 0.6, 8.0)
    grain = noise_ramp(nt, coord, 2.5, 6.0, (0.4, 0.0), (0.62, 1.0), stretch=stretch, rough=0.65)
    out = colour_ramp(nt, grain.outputs["Color"], [(0.0, COL[col + "_dark"]), (0.45, COL[col]), (1.0, COL[col + "_pale"])])
    board = noise_ramp(nt, coord, 1.0, 1.0, (0.3, 0.82), (0.7, 1.15), stretch=tuple(6.0 if a == axis else 0.05 for a in "xyz"))
    out = multiply(nt, out, [seam, board.outputs["Color"]])
    link(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    common.relief(nt, (seam, 0.012), (grain.outputs["Color"], 0.004))
    common.detail(mat, "plank", axis=axis, cell=2 * math.pi / 20 / 1.6, joint=(0.3,) * 3, body=(1.0,) * 3)
    return mat


def shingle_material(axis, col="shingle"):
    """Silver-grey aspen shingles in rows along `axis` (the ridge's), each row offset by half a shingle; `col`: others' colours."""
    mat, nt = fresh("village_%s_%s" % (col, axis))
    new, link = nt.nodes.new, nt.links.new
    coord = new("ShaderNodeTexCoord")
    mp = new("ShaderNodeMapping")
    if axis == "y":
        mp.inputs["Rotation"].default_value = (0, 0, math.pi / 2)
    link(coord.outputs["Object"], mp.inputs["Vector"])
    brick = new("ShaderNodeTexBrick")
    brick.offset = 0.5
    brick.inputs["Scale"].default_value = 1.0
    brick.inputs["Mortar Size"].default_value = 0.012
    brick.inputs["Brick Width"].default_value = 0.16
    brick.inputs["Row Height"].default_value = 0.2
    brick.inputs["Bias"].default_value = 0.0
    brick.inputs["Color1"].default_value = (*COL[col], 1)
    brick.inputs["Color2"].default_value = (*COL[col + "_pale"], 1)
    brick.inputs["Mortar"].default_value = (*COL[col + "_dark"], 1)
    link(mp.outputs["Vector"], brick.inputs["Vector"])
    grain = noise_ramp(nt, coord, 3.0, 5.0, (0.35, 0.75), (0.65, 1.1), stretch=(6, 6, 6), rough=0.6)
    moss = noise_ramp(nt, coord, 0.7, 3.0, (0.5, 1.0), (0.7, 0.75))
    out = multiply(nt, brick.outputs["Color"], [grain.outputs["Color"], moss.outputs["Color"]])
    link(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    common.relief(nt, (common.joints(nt, brick, 0.02), 0.012), (grain.outputs["Color"], 0.006))
    common.detail(mat, "shingle", cell=(0.16, 0.2), joint=COL[col + "_dark"], body=[(a + b) / 2 for a, b in zip(COL[col], COL[col + "_pale"])], rows=axis)
    return mat


def straw_material(name, col):
    """Thatch or hay: straw streaks down the slope (fine across x), darker blotches, moss on a roof's top."""
    mat, nt = fresh("village_" + name)
    coord = nt.nodes.new("ShaderNodeTexCoord")
    streak = noise_ramp(nt, coord, 2.0, 5.0, (0.32, 0.0), (0.68, 1.0), stretch=(16, 2.0, 2.0), rough=0.7)
    out = colour_ramp(nt, streak.outputs["Color"], [(0.0, COL[col + "_dark"]), (0.5, COL[col]), (1.0, COL[col + "_pale"])])
    blotch = noise_ramp(nt, coord, 0.9, 3.0, (0.35, 0.7), (0.65, 1.08))
    out = multiply(nt, out, [blotch.outputs["Color"]])
    if col == "thatch":
        moss = noise_ramp(nt, coord, 0.6, 3.0, (0.55, 0.0), (0.65, 1.0))
        mix = nt.nodes.new("ShaderNodeMix")
        mix.data_type = "RGBA"
        top = colour_ramp(nt, normal_z(nt), [(0.7, (0.0,) * 3), (0.85, (1.0,) * 3)])
        amount = multiply(nt, moss.outputs["Color"], [top])
        sep = nt.nodes.new("ShaderNodeSeparateColor")
        nt.links.new(amount, sep.inputs[0])
        nt.links.new(sep.outputs[0], mix.inputs["Factor"])
        nt.links.new(out, mix.inputs["A"])
        mix.inputs["B"].default_value = (*COL["thatch_moss"], 1)
        out = mix.outputs["Result"]
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    common.relief(nt, (streak.outputs["Color"], 0.02))
    common.detail(mat, "straw")
    return mat


def fieldstone_material():
    """Fieldstones in mortar: Voronoi cells of grey, reddish and ochre granite, pale mortar between them."""
    mat, nt = fresh("village_fieldstone")
    new, link = nt.nodes.new, nt.links.new
    coord = new("ShaderNodeTexCoord")
    cells = new("ShaderNodeTexVoronoi")
    cells.inputs["Scale"].default_value = 2.4
    cells.inputs["Randomness"].default_value = 0.9
    link(coord.outputs["Object"], cells.inputs["Vector"])
    edge = new("ShaderNodeTexVoronoi")
    edge.name = "edge"  # common.bake_edges
    edge.feature = "DISTANCE_TO_EDGE"
    edge.inputs["Scale"].default_value = 2.4
    edge.inputs["Randomness"].default_value = 0.9
    link(coord.outputs["Object"], edge.inputs["Vector"])
    sep = new("ShaderNodeSeparateColor")
    link(cells.outputs["Color"], sep.inputs[0])
    stone = colour_ramp(nt, sep.outputs[0], [(0.0, COL["stone_grey"]), (0.35, COL["stone_pale"]), (0.6, COL["stone_red"]),
                                             (0.85, COL["stone_ochre"]), (1.0, COL["stone_grey"])])
    mortar = colour_ramp(nt, edge.outputs["Distance"], [(0.0, (0.25,) * 3), (0.06, (1.0,) * 3)])
    grain = noise_ramp(nt, coord, 14.0, 4.0, (0.3, 0.8), (0.7, 1.1))
    out = multiply(nt, stone, [mortar, grain.outputs["Color"]])
    link(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    round_ = colour_ramp(nt, edge.outputs["Distance"], [(0.0, (0.0,) * 3), (0.05, (0.55,) * 3), (0.12, (0.85,) * 3), (0.3, (1.0,) * 3)])
    common.relief(nt, (round_, 0.05), (grain.outputs["Color"], 0.008))
    common.detail(mat, "stone")
    return mat


def shingle_wall_material():
    """Shingles on a wall in rows along its "pattern" uv (u across the face, v up it, metres): the smock mill's tower."""
    mat, nt = fresh("village_shingle_wall")
    new, link = nt.nodes.new, nt.links.new
    uv = new("ShaderNodeUVMap")
    uv.uv_map = "pattern"
    brick = new("ShaderNodeTexBrick")
    brick.offset = 0.5
    brick.inputs["Scale"].default_value = 1.0
    brick.inputs["Mortar Size"].default_value = 0.01
    brick.inputs["Brick Width"].default_value = 0.14
    brick.inputs["Row Height"].default_value = 0.16
    brick.inputs["Bias"].default_value = 0.0
    brick.inputs["Color1"].default_value = (*COL["shingle_old"], 1)
    brick.inputs["Color2"].default_value = (*COL["shingle_brown"], 1)
    brick.inputs["Mortar"].default_value = (*COL["shingle_dark"], 1)
    link(uv.outputs["UV"], brick.inputs["Vector"])
    coord = new("ShaderNodeTexCoord")
    grain = noise_ramp(nt, coord, 3.0, 5.0, (0.35, 0.72), (0.65, 1.1), stretch=(6, 6, 2), rough=0.6)
    stain = noise_ramp(nt, coord, 0.5, 3.0, (0.35, 0.8), (0.7, 1.05))
    out = multiply(nt, brick.outputs["Color"], [grain.outputs["Color"], stain.outputs["Color"]])
    link(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    common.relief(nt, (common.joints(nt, brick, 0.02), 0.012), (grain.outputs["Color"], 0.006))
    common.detail(mat, "shingle", cell=(0.14, 0.16), joint=COL["shingle_dark"], body=[(a + b) / 2 for a, b in zip(COL["shingle_old"], COL["shingle_brown"])])
    return mat


def roof_tile_material(col="tile", name="roof_tile"):
    """Red clay tiles on a roof slab, in rows along its "pattern" uv (u along the ridge, v down the slope, metres); `col`: others' colours."""
    mat, nt = fresh("village_" + name)
    new, link = nt.nodes.new, nt.links.new
    uv = new("ShaderNodeUVMap")
    uv.uv_map = "pattern"
    brick = new("ShaderNodeTexBrick")
    brick.offset = 0.5
    brick.inputs["Scale"].default_value = 1.0
    brick.inputs["Mortar Size"].default_value = 0.014
    brick.inputs["Brick Width"].default_value = 0.22
    brick.inputs["Row Height"].default_value = 0.24
    brick.inputs["Bias"].default_value = 0.0
    brick.inputs["Color1"].default_value = (*COL[col], 1)
    brick.inputs["Color2"].default_value = (*COL[col + "_pale"], 1)
    brick.inputs["Mortar"].default_value = (*COL[col + "_dark"], 1)
    link(uv.outputs["UV"], brick.inputs["Vector"])
    coord = new("ShaderNodeTexCoord")
    grain = noise_ramp(nt, coord, 4.0, 5.0, (0.35, 0.75), (0.65, 1.12), rough=0.6)
    stain = noise_ramp(nt, coord, 0.6, 3.0, (0.35, 0.72), (0.7, 1.08))
    out = multiply(nt, brick.outputs["Color"], [grain.outputs["Color"], stain.outputs["Color"]])
    link(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    common.relief(nt, (common.row_steps(nt, uv.outputs["UV"], 0.24), 0.03), (common.joints(nt, brick, 0.03), 0.012))
    common.detail(mat, "tile", cell=(0.22, 0.24), joint=COL[col + "_dark"], body=[(a + b) / 2 for a, b in zip(COL[col], COL[col + "_pale"])])
    return mat


def roof_board_material(col="board", name="roof_board"):
    """Boards running down a roof slab, their seams along its "pattern" uv (u along the ridge, metres); `col`: others' colours."""
    mat, nt = fresh("village_" + name)
    new, link = nt.nodes.new, nt.links.new
    uv = new("ShaderNodeUVMap")
    uv.uv_map = "pattern"
    wave = new("ShaderNodeTexWave")
    wave.wave_type = "BANDS"
    wave.bands_direction = "X"
    wave.wave_profile = "SAW"
    wave.inputs["Scale"].default_value = 1.2  # boards ~0.26 m wide
    wave.inputs["Distortion"].default_value = 0.0
    link(uv.outputs["UV"], wave.inputs["Vector"])
    seam = colour_ramp(nt, wave.outputs["Fac"], [(0.0, (0.12,) * 3), (0.1, (1.0,) * 3), (0.9, (1.0,) * 3), (1.0, (0.3,) * 3)])

    def streaks(scale, sx, sy, lo, hi):
        mp = new("ShaderNodeMapping")
        mp.inputs["Scale"].default_value = (sx, sy, 1.0)
        link(uv.outputs["UV"], mp.inputs["Vector"])
        tex = new("ShaderNodeTexNoise")
        tex.inputs["Scale"].default_value = scale
        tex.inputs["Detail"].default_value = 5.0
        link(mp.outputs["Vector"], tex.inputs["Vector"])
        return colour_ramp(nt, tex.outputs["Fac"], [lo, hi])

    grain = streaks(2.5, 10.0, 0.35, (0.25, (0.15,) * 3), (0.75, (0.85,) * 3))
    out = colour_ramp(nt, grain, [(0.0, COL[col + "_dark"]), (0.45, COL[col]), (1.0, COL[col + "_pale"])])
    board = streaks(1.0, 5.0, 0.05, (0.35, (0.65,) * 3), (0.65, (1.3,) * 3))
    out = multiply(nt, out, [seam, board])
    link(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    common.relief(nt, (seam, 0.02), (grain, 0.012))
    common.detail(mat, "plank", cell=2 * math.pi / 20 / 1.2, joint=(0.12,) * 3, body=(1.0,) * 3)
    return mat


def turf_material():
    """Turf: grass in tufts, paler where it dries, bare earth where the sod stands steep."""
    mat, nt = fresh("village_turf")
    coord = nt.nodes.new("ShaderNodeTexCoord")
    blades = noise_ramp(nt, coord, 7.0, 6.0, (0.33, 0.0), (0.67, 1.0), stretch=(1.6, 1.6, 0.8), rough=0.75)
    grass = colour_ramp(nt, blades.outputs["Color"], [(0.0, COL["turf_dark"]), (0.5, COL["turf"]), (1.0, COL["turf_pale"])])
    dry = noise_ramp(nt, coord, 0.8, 3.0, (0.35, 0.72), (0.65, 1.15))
    grass = multiply(nt, grass, [dry.outputs["Color"]])
    mix = nt.nodes.new("ShaderNodeMix")
    mix.data_type = "RGBA"
    sep = nt.nodes.new("ShaderNodeSeparateColor")
    nt.links.new(colour_ramp(nt, normal_z(nt), [(0.5, (0.0,) * 3), (0.62, (1.0,) * 3)]), sep.inputs[0])
    nt.links.new(sep.outputs[0], mix.inputs["Factor"])
    mix.inputs["A"].default_value = (*COL["earth"], 1)
    nt.links.new(grass, mix.inputs["B"])
    nt.links.new(mix.outputs["Result"], nt.nodes["Principled BSDF"].inputs["Base Color"])
    common.relief(nt, (blades.outputs["Color"], 0.02))
    common.detail(mat, "turf")
    return mat


# The detail of a flat material by a word in its name (common.detail), the first that fits; None: smooth, it needs none.
FLAT_DETAIL = (("turf", ("leaf", "rue", "herb", "yarrow", "wort", "heather", "marigold", "peony", "lily", "soil")), (None, ("pane", "glass", "water", "gold", "ember")), ("iron", ("iron", "lead", "mark", "black")),
               ("paint", ("carved", "paint", "trim", "sign", "board", "linen")), ("wood", ("oak",)), ("clay", ("ridge_tile", "moulded", "glazed")),
               ("cloth", ("cloth",)))


def flat_detail(name):
    return next((layer for layer, words in FLAT_DETAIL if any(word in name for word in words)), "plaster")


def flat_material(name, col, speckle=0.15, glow=None):
    """One colour with a faint noise; `glow`: a second colour in patches (the embers)."""
    mat, nt = fresh("village_" + name)
    coord = nt.nodes.new("ShaderNodeTexCoord")
    if glow:
        patch = noise_ramp(nt, coord, 6.0, 4.0, (0.5, 0.0), (0.68, 1.0))
        out = colour_ramp(nt, patch.outputs["Color"], [(0.0, COL[col]), (1.0, COL[glow])])
    else:
        spot = noise_ramp(nt, coord, 5.0, 4.0, (0.3, 1 - speckle), (0.7, 1 + speckle))
        rgb = nt.nodes.new("ShaderNodeRGB")
        rgb.outputs[0].default_value = (*COL[col], 1)
        out = multiply(nt, rgb.outputs[0], [spot.outputs["Color"]])
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    if not glow and flat_detail(name):
        common.detail(mat, flat_detail(name))
    return mat


def bronze_material():
    """An old bell's bronze: brown metal, verdigris in blotches and where the rain runs down."""
    mat, nt = fresh("village_bronze")
    coord = nt.nodes.new("ShaderNodeTexCoord")
    green = noise_ramp(nt, coord, 3.5, 6.0, (0.45, 0.0), (0.7, 1.0), stretch=(1.6, 1.6, 0.7), rough=0.7)
    out = colour_ramp(nt, green.outputs["Color"], [(0.0, COL["bronze"]), (0.5, tuple(c * 0.8 for c in COL["bronze"])), (1.0, COL["verdigris"])])
    grain = noise_ramp(nt, coord, 18.0, 4.0, (0.35, 0.75), (0.65, 1.15))
    out = multiply(nt, out, [grain.outputs["Color"]])
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def materials():
    M = {"wood_" + a: wood_material(a) for a in "xyz"}
    M.update({"planks_" + a: planks_material(a) for a in "xyz"})
    M.update({"shingle_" + a: shingle_material(a) for a in "xy"})
    M.update({
        "thatch": straw_material("thatch", "thatch"),
        "hay": straw_material("hay", "hay"),
        "rock": field.rock_material(),
        "trim": flat_material("trim", "trim", 0.1),
        "pane": flat_material("pane", "pane", 0.3),
        "iron": flat_material("iron", "iron", 0.25),
        "bronze": bronze_material(),
        "leather": flat_material("leather", "leather", 0.25),
        "ember": flat_material("ember", "ember", glow="ember_glow"),
        "water": flat_material("water", "water", 0.2),
        "soil": flat_material("soil", "soil", 0.3),
        "fieldstone": fieldstone_material(),
        "shingle_wall": shingle_wall_material(),
        "leaf": flat_material("leaf", "leaf", 0.3),
        "rue": flat_material("rue", "rue", 0.25),
        "marigold": flat_material("marigold", "marigold", 0.15),
        "peony": flat_material("peony", "peony", 0.15),
        "lily": flat_material("lily", "lily", 0.1),
        "paint_red": flat_material("paint_red", "paint_red", 0.2),
        "paint_blue": flat_material("paint_blue", "paint_blue", 0.2),
        "bone": flat_material("bone", "bone", 0.15),
    })
    # The other peoples' (plan peoples-houses).
    for col in ("timber", "honey", "tarred"):
        M.update({col + "_" + a: wood_material(a, col) for a in "xyz"})
    M.update({"tarred_planks_" + a: planks_material(a, "tarred", "tarred_planks") for a in "xy"})
    M.update({
        "lime": flat_material("lime", "lime", 0.14),
        "roof_tile": roof_tile_material(),
        "ridge_tile": flat_material("ridge_tile", "tile", 0.25),
        "roof_board": roof_board_material(),
        "carved": flat_material("carved", "carved", 0.1),
    })
    # The guilds of water, earth, body, spirit and mind (plan guild-houses).
    M["turf"] = turf_material()
    M.update({col: flat_material(col, col, 0.15) for col in ("cloth_blue", "cloth_deep", "linen", "herb_green", "herb_grey", "herb_brown", "yarrow",
                                                             "wort", "heather", "gold", "paint_violet")})
    # The pirtis (plan pirtis): logs dark from smoke, dried leaves, field stones.
    M.update({"smoked_" + a: wood_material(a, "smoked") for a in "xyz"})
    M.update({"charred_" + a: wood_material(a, "charred") for a in "xyz"})
    M.update({"smoked_planks_" + a: planks_material(a, "smoked", "smoked_planks") for a in "xy"})
    M["honey_planks_x"] = planks_material("x", "honey", "honey_planks")
    M["wood_dark"] = flat_material("oak_twig", "timber_pale", 0.3)
    M.update({col: flat_material(col, col, 0.35) for col in ("vanta_birch", "vanta_oak", "vanta_pale", "vanta_green", "vanta_dark", "flax", "carved_old", "cut_wood")})
    for col in ("cobble_red", "cobble_grey", "cobble_pale"):
        M[col] = flat_material(col, col, 0.3)
        common.detail(M[col], "rock")
    for col, layer in (("cut_wood", "wood"), ("vanta_birch", "turf"), ("vanta_oak", "turf"), ("vanta_pale", "turf"), ("vanta_green", "turf"),
                       ("vanta_dark", "turf")):
        common.detail(M[col], layer)
    names = [m.name for m in M.values()]
    twice = {n for n in names if names.count(n) > 1}  # the second would have overwritten the first (plan building-black-faces)
    assert not twice, "materials of one name: %s" % twice
    return M


# ---------------------------------------------------------------- geometry helpers


def _face(faces, fuv, verts, f, uvs, expected):
    o = orient(verts, f, expected)
    faces.append(o)
    fuv.append(uvs if o is f else uvs[::-1])


def slab(c, ex, ey, ez, nu=1, nv=1, bump=None):
    """A box round c, its half-extents the vectors ex, ey, ez (any directions); its +ez face split into nu x nv quads
    and lifted along ez by bump(u, v) metres (u, v from -1 to 1)."""
    c, ex, ey, ez = V(c), V(ex), V(ey), V(ez)
    up = ez.normalized()
    verts, faces, fuv = [], [], []

    def grid(sign, lift):
        base = len(verts)
        for i in range(nu + 1):
            u = -1 + 2 * i / nu
            for j in range(nv + 1):
                v = -1 + 2 * j / nv
                p = c + ex * u + ey * v + ez * sign
                if lift and bump:
                    p = p + up * bump(u, v)
                verts.append(p)
        return base

    top, bot = grid(1, True), grid(-1, False)
    at = lambda base, i, j: base + i * (nv + 1) + j  # noqa: E731
    lu, lv = 2 * ex.length, 2 * ey.length
    for i in range(nu):
        for j in range(nv):
            q = [(i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)]
            uvs = [(a / nu * lu, b / nv * lv) for a, b in q]
            _face(faces, fuv, verts, [at(top, a, b) for a, b in q], uvs, up)
            _face(faces, fuv, verts, [at(bot, a, b) for a, b in q], uvs, -up)
    ring = [(i, 0) for i in range(nu)] + [(nu, j) for j in range(nv)] + [(i, nv) for i in range(nu, 0, -1)] + \
        [(0, j) for j in range(nv, 0, -1)]
    for k, (a, b) in enumerate(ring):
        a2, b2 = ring[(k + 1) % len(ring)]
        f = [at(top, a, b), at(top, a2, b2), at(bot, a2, b2), at(bot, a, b)]
        mid = (verts[f[2]] + verts[f[3]]) / 2 - c
        out = mid - up * mid.dot(up)
        _face(faces, fuv, verts, f, [(0, 0), (1, 0), (1, 1), (0, 1)], out)
    return verts, faces, fuv


def box(c, size):
    """An axis-aligned box: its middle and its full sizes."""
    return slab(c, (size[0] / 2, 0, 0), (0, size[1] / 2, 0), (0, 0, size[2] / 2))


def log(p0, p1, r, n=8):
    """A round log from p0 to p1, its ends cut flat."""
    d = (V(p1) - V(p0)).normalized()
    ref = V((0, 0, 1)) if abs(d.z) < 0.9 else V((1, 0, 0))
    return tube([(p0, r, r), (p1, r, r)], sub=1, n=n, ref=ref)


def extrude(points, o, eu, ev, thick):
    """A flat piece: the polygon `points` (u, v) on the plane o + eu u + ev v, `thick` across it (centred)."""
    o, eu, ev = V(o), V(eu), V(ev)
    en = eu.cross(ev).normalized()
    n = len(points)
    area = sum(points[k][0] * points[(k + 1) % n][1] - points[(k + 1) % n][0] * points[k][1] for k in range(n))
    if area < 0:
        points = points[::-1]
    verts = [o + eu * u + ev * v + en * (s * thick / 2) for s in (1, -1) for u, v in points]
    faces, fuv = [list(range(n)), list(range(2 * n - 1, n - 1, -1))], [list(points), list(points[::-1])]
    for k in range(n):
        k2 = (k + 1) % n
        e = verts[k2] - verts[k]
        _face(faces, fuv, verts, [k, k2, k2 + n, k + n], [(0, 0), (1, 0), (1, 1), (0, 1)], e.cross(en))
    return verts, faces, fuv


def turn_z(geo, deg, offset=(0, 0, 0)):
    """geo turned round Z by deg (anticlockwise from above), then moved."""
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))
    off = V(offset)
    return transform(geo, lambda p: V((p.x * c - p.y * s, p.x * s + p.y * c, p.z)) + off)


def stone(b, M, centre, radii, seed, amp=0.1):
    geo = ellipsoid(centre, radii, n=10, rings=6)
    b.add(lumpy(geo, centre, amp, 1.8, seed, flat=0.9), M["rock"], "root", "rock")


# ---------------------------------------------------------------- building parts

# A wall by its name: (the point at `along` metres along it, `out` metres outwards, z up; its along and outward axes).
def wall_point(wall, W, D, along, out, z):
    if wall == "front":
        return V((along, -D / 2 - out, z))
    if wall == "back":
        return V((-along, D / 2 + out, z))
    if wall == "left":
        return V((-W / 2 - out, -along, z))
    return V((W / 2 + out, along, z))


def wall_axes(wall):
    """(along, outward, the wood axis of logs along it)."""
    return {"front": (V((1, 0, 0)), V((0, -1, 0)), "x"), "back": (V((-1, 0, 0)), V((0, 1, 0)), "x"),
            "left": (V((0, -1, 0)), V((-1, 0, 0)), "y"), "right": (V((0, 1, 0)), V((1, 0, 0)), "y")}[wall]


def log_walls(b, M, W, D, h, z0=0.15, walls=("front", "back", "left", "right"), holes=None, gable=None, seed=1,
              r=LOG_R, ext=EXT):
    """Log walls round a W x D floor (the log centres on its edges) from z0 up to h; holes = {wall: [(a0, a1, z0,
    z1)]} cut from the logs (a along the wall from its middle); gable = (pitch, roof underside at the side walls' line)
    carries the side walls up as gables. Returns the top of the highest course of the front and back walls."""
    rnd = random.Random(seed)
    holes = holes or {}
    step = 2 * r * 0.9
    top = z0
    for wall in walls:
        along, _, axis = wall_axes(wall)
        half = (W if axis == "x" else D) / 2 + ext
        zc = z0 + r + (step / 2 if axis == "y" else 0.0)
        while zc + r <= h + 1e-6:
            cuts = sorted((a0, a1) for a0, a1, hz0, hz1 in holes.get(wall, ()) if zc + r * 0.5 > hz0 and zc - r * 0.5 < hz1)
            cur = -half
            for a0, a1 in cuts + [(half, half)]:
                if a0 > cur + 0.05:
                    rr = r * rnd.uniform(0.92, 1.06)
                    b.add(log(wall_point(wall, W, D, cur, 0, zc), wall_point(wall, W, D, a0, 0, zc), rr), M["wood_" + axis], "root", "log")
                cur = max(cur, a1)
            if axis == "x":
                top = max(top, zc + r)
            zc += step
    if gable:
        pitch, under = gable
        for wall in walls:
            if wall_axes(wall)[2] != "y":
                continue
            zc = z0 + r + step / 2
            while zc + r <= h + 1e-6:
                zc += step
            while True:
                half = D / 2 + r - (zc + r - under) / math.tan(pitch)
                if half < 0.15:
                    break
                b.add(log(wall_point(wall, W, D, -half, 0, zc), wall_point(wall, W, D, half, 0, zc), r * rnd.uniform(0.92, 1.04)),
                      M["wood_y"], "root", "log")
                zc += step
    return top


def sill_stones(b, M, W, D, seed, z=0.05, size=0.22):
    """Stones under the bottom logs: at the corners and every ~2 m along the walls."""
    rnd = random.Random(seed)
    k = 0
    for xs, ys, n in ((W, D, max(1, round(W / 2))), (D, W, max(1, round(D / 2)))):
        for i in range(n + 1):
            a = -xs / 2 + xs * i / n
            for side in (-1, 1):
                p = (a, side * ys / 2) if xs == W else (side * ys / 2, a)
                k += 1
                s = size * rnd.uniform(0.85, 1.2)
                stone(b, M, (p[0], p[1], z), (s * 1.3, s * 1.2, s), seed * 31 + k)


def door(b, M, wall, W, D, a0, a1, z0, z1, r=LOG_R, leaves=1, ajar=False):
    """A plank door filling the opening (a0..a1, z0..z1) of a log wall, framed by boards. ajar: its last leaf stands wide
    open, flat on the wall beside it; what shows behind is the caller's."""
    along, out, axis = wall_axes(wall)
    pk = M["planks_" + axis]
    wood = M["wood_z"]
    mid = (a0 + a1) / 2
    width = (a1 - a0) / leaves
    for k in range(leaves):
        turned = ajar and k == leaves - 1
        a, off = a0 + width * (k + (1.5 if turned else 0.5)) + (0.12 if turned else 0.0), r + 0.09 if turned else 0.0
        c = wall_point(wall, W, D, a, off - 0.02, (z0 + z1) / 2)
        b.add(slab(c, along * (width / 2 - 0.01), out * 0.03, V((0, 0, (z1 - z0) / 2))), pk, "root", "door")
        # A brace across the leaf, outside.
        for zz in (z0 + 0.3, z1 - 0.3):
            cb = wall_point(wall, W, D, a, off + 0.03, zz)
            b.add(slab(cb, along * (width / 2 - 0.05), out * 0.025, V((0, 0, 0.06))), M["wood_" + axis], "root", "door")
    frame(b, M, wall, W, D, a0, a1, z0, z1, r, wood, sill=False)
    return mid


def frame(b, M, wall, W, D, a0, a1, z0, z1, r, wood, sill=True, trim=None):
    """Boards round an opening: jambs, a lintel, a sill; through the wall's depth."""
    along, out, axis = wall_axes(wall)
    depth = r + 0.05
    m = trim or wood
    for a in (a0 - 0.05, a1 + 0.05):
        c = wall_point(wall, W, D, a, 0, (z0 + z1) / 2 + 0.03)
        b.add(slab(c, along * 0.05, out * depth, V((0, 0, (z1 - z0) / 2 + 0.09))), m, "root", "frame")
    c = wall_point(wall, W, D, (a0 + a1) / 2, 0, z1 + 0.06)
    b.add(slab(c, along * ((a1 - a0) / 2 + 0.12), out * depth, V((0, 0, 0.06))), trim or M["wood_" + axis], "root", "frame")
    if sill:
        c = wall_point(wall, W, D, (a0 + a1) / 2, 0.04, z0 - 0.04)
        b.add(slab(c, along * ((a1 - a0) / 2 + 0.12), out * (depth + 0.04), V((0, 0, 0.04))), trim or M["wood_" + axis], "root", "frame")


def window(b, M, wall, W, D, a, z0, w=0.6, hgt=0.6, r=LOG_R):
    """A small window at `a` along a log wall: a dark pane, a pale frame with a cross bar, open plank shutters."""
    along, out, axis = wall_axes(wall)
    a0, a1, z1 = a - w / 2, a + w / 2, z0 + hgt
    c = wall_point(wall, W, D, a, -0.02, (z0 + z1) / 2)
    b.add(slab(c, along * (w / 2), out * 0.03, V((0, 0, hgt / 2))), M["pane"], "root", "pane")
    frame(b, M, wall, W, D, a0, a1, z0, z1, r, M["wood_z"], trim=M["trim"])
    for cc, ea, ez in ((wall_point(wall, W, D, a, 0.02, (z0 + z1) / 2), along * 0.025, V((0, 0, hgt / 2))),
                       (wall_point(wall, W, D, a, 0.02, (z0 + z1) / 2), along * (w / 2), V((0, 0, 0.025)))):
        b.add(slab(cc, ea, out * 0.02, ez), M["trim"], "root", "frame")
    for side in (-1, 1):
        c = wall_point(wall, W, D, a + side * (w / 2 + 0.1 + w / 4), r + 0.04, (z0 + z1) / 2)
        b.add(slab(c, along * (w / 4), out * 0.02, V((0, 0, hgt / 2 + 0.04))), M["planks_" + axis], "root", "shutter")
    return a0, a1, z0, z1


HORSE = [(0.0, -0.13), (0.3, -0.13), (0.31, -0.26), (0.34, -0.4), (0.4, -0.5), (0.47, -0.48), (0.5, -0.36),
         (0.52, -0.18), (0.56, -0.04), (0.66, 0.1), (0.54, 0.1), (0.46, 0.14), (0.3, 0.13), (0.0, 0.13)]
# A horse head carved at a wind board's end: (along it, across it) metres, the neck going on from the board, the head
# bowed outwards (-across: away from the roof), an ear up.


def gable_roof(b, M, length, half_d, z_eave, pitch, kind, ov_front=0.5, ov_back=0.5, ends=(-1, 1), heads=True, mat_axis="x",
               place=None):
    """A gable roof, its ridge along x over y = 0, `length` long; its underside at z_eave above the lines y = +-half_d,
    rising at `pitch` (radians) to the ridge, the eaves overhanging by ov_front (-y) and ov_back (+y). kind: thatch or
    shingle. Wind boards (and horse heads) at the gable ends x = +-length/2 in `ends`. place(geo) moves the parts
    (a roof turned round Z). Returns the ridge's top z."""
    place = place or (lambda g: g)
    t = 0.4 if kind == "thatch" else 0.1
    tp, cp, sp = math.tan(pitch), math.cos(pitch), math.sin(pitch)
    z_r = z_eave + half_d * tp
    mat = M["thatch"] if kind == "thatch" else M["shingle_" + mat_axis]
    for side, ov in ((-1, ov_front), (1, ov_back)):
        s = V((0, side * cp, -sp))  # down the slope
        n = V((0, side * sp, cp))  # outwards
        start = -t * sp  # past the ridge, under the other slab
        ls = (half_d + ov) / cp - start
        c = V((0, 0, z_r)) + s * (start + ls / 2) + n * (t / 2)
        nu, nv = (max(2, round(length / 0.5)), max(2, round(ls / 0.5))) if kind == "thatch" else (1, 1)
        seed = V((side * 5.3, 1.7, 0.0))

        def bump(u, v, seed=seed, ls=ls):
            p = V((u * length * 0.6, v * ls * 0.6, 0)) + seed
            edge = 1 - min(1.0, (1 - abs(u)) * length * 2, (1 - v) * ls * 2)  # thinner at the edges, the eave's lip
            return 0.07 * noise.noise(p) + 0.03 * noise.noise(p * 3.1) - 0.06 * max(0.0, edge)

        b.add(place(slab(c, V((length / 2, 0, 0)), s * (ls / 2), n * (t / 2), nu, nv, bump if kind == "thatch" else None)),
              mat, "root", "roof")
    top = z_r + t / cp
    if kind == "thatch":
        b.add(place(tube([((-length / 2 - 0.05, 0, top - 0.12), 0.24, 0.2), ((length / 2 + 0.05, 0, top - 0.12), 0.24, 0.2)],
                         sub=1, n=10, ref=V((0, 0, 1)))), M["thatch"], "root", "roof")
        top += 0.08
    else:
        b.add(place(log((-length / 2 - 0.1, 0, top - 0.02), (length / 2 + 0.1, 0, top - 0.02), 0.1)), M["wood_" + mat_axis], "root", "roof")
        top += 0.08
    if not heads:
        return top
    wb_w = t + 0.18  # wind board width (across the slope)
    for end in ends:
        x = end * (length / 2 + 0.03)
        for side, ov in ((-1, ov_front), (1, ov_back)):
            s = V((0, side * cp, -sp))
            n = V((0, side * sp, cp))
            ls = (half_d + ov) / cp
            up = V((0, 0, z_r)) + n * (t / 2 + 0.04)  # the board's middle line at the ridge
            past = 0.42  # past the ridge, crossing the other board
            xx = x + side * 0.025
            c = up + s * ((ls - past) / 2) + V((xx, 0, 0))
            b.add(place(slab(c, s * ((ls + past) / 2), n * (wb_w / 2), V((0.022, 0, 0)))), M["wood_" + ("y" if mat_axis == "x" else "x")],
                  "root", "board")
            tip = up - s * past + V((xx, 0, 0))
            k = wb_w / 0.26
            pts = [(a * k, v * k) for a, v in HORSE]
            b.add(place(extrude(pts, tip, -s, n, 0.044)), M["wood_z"], "root", "horse")
    return top


def log_house(b, M, W, D, h, pitch, kind, doors=((0.0, 0.9, 1.75),), windows=(), seed=1, ov=(0.6, 0.6, 0.5),
              z0=0.15, heads=True, ajar=False):
    """A log house: walls W x D up to h, a gable roof (ridge along x), doors (a, width, height) and windows
    ((wall, a, z0)) in its walls; ajar: a wide door's right leaf open. Returns (wall top, ridge top)."""
    holes = {}
    for a, w, hg in doors:
        holes.setdefault("front", []).append((a - w / 2, a + w / 2, z0 - 0.1, z0 + hg))
    for wall, a, wz in windows:
        holes.setdefault(wall, []).append((a - 0.3, a + 0.3, wz, wz + 0.6))
    top = log_walls(b, M, W, D, h, z0=z0, holes=holes, gable=(pitch, h), seed=seed)
    for a, w, hg in doors:
        door(b, M, "front", W, D, a - w / 2, a + w / 2, z0, z0 + hg, leaves=2 if w > 1.3 else 1, ajar=ajar)
    for wall, a, wz in windows:
        window(b, M, wall, W, D, a, wz)
    sill_stones(b, M, W, D, seed)
    ridge = gable_roof(b, M, W + 2 * EXT + 2 * ov[2], D / 2 + LOG_R, top, pitch, kind, ov[0], ov[1], heads=heads)
    return top, ridge


# ---------------------------------------------------------------- the models


def build_log_house(b, M):
    log_house(b, M, 6.0, 4.5, 2.4, math.radians(45), "thatch", windows=(("front", -1.8, 1.0), ("front", 1.8, 1.0),
                                                                          ("left", 0.0, 1.0)), seed=1)


def build_log_house_small(b, M):
    log_house(b, M, 4.6, 3.8, 2.2, math.radians(47), "thatch", doors=((0.0, 0.85, 1.7),), windows=(("front", 1.4, 0.95),),
              seed=2)


def build_log_house_shingle(b, M):
    log_house(b, M, 7.0, 5.0, 2.5, math.radians(42), "shingle", doors=((0.0, 0.9, 1.75),),
              windows=(("front", -2.0, 1.0), ("front", 2.0, 1.0), ("left", 0.0, 1.0), ("right", 0.0, 1.0)), seed=3)


def build_log_house_elder(b, M):
    W, D = 9.0, 6.0
    log_house(b, M, W, D, 2.7, math.radians(42), "shingle", doors=((0.0, 1.0, 1.85),),
              windows=(("front", -2.6, 1.05), ("front", 2.6, 1.05), ("left", -1.0, 1.05), ("left", 1.2, 1.05),
                       ("right", 0.0, 1.05), ("back", -2.0, 1.05), ("back", 2.0, 1.05)), seed=4, ov=(0.7, 0.7, 0.5))
    porch(b, M, D, 2.6, 2.0, 2.25)


def porch(b, M, D, pw, pd, post_h):
    """The porch (prieangis) in front of a house D deep: a plank floor a step up (0.3 m), pw wide and pd out, two posts
    at its front, a low rail along its sides, its own gable roof turned to face out."""
    y0, y1 = -D / 2 - LOG_R, -D / 2 - LOG_R - pd
    b.add(box((0, (y0 + y1) / 2, 0.3 - 0.15 - SINK / 2), (pw + 0.2, pd, 0.3 + SINK)), M["planks_y"], "root", "deck")
    for x in (-pw / 2, pw / 2):
        b.add(log((x, y1 + 0.12, 0.3), (x, y1 + 0.12, post_h + 0.1), 0.09), M["wood_z"], "root", "post")
        b.add(log((x, y0 - 0.1, 0.3), (x, y0 - 0.1, post_h + 0.1), 0.09), M["wood_z"], "root", "post")
        b.add(log((x, y0, post_h + 0.05), (x, y1 - 0.1, post_h + 0.05), 0.08), M["wood_y"], "root", "beam")
    b.add(log((-pw / 2 - 0.1, y1 + 0.12, post_h + 0.05), (pw / 2 + 0.1, y1 + 0.12, post_h + 0.05), 0.08), M["wood_x"], "root", "beam")
    for x in (-pw / 2, pw / 2):
        b.add(log((x, y0, 0.95), (x, y1 + 0.12, 0.95), 0.05), M["wood_y"], "root", "rail")
    # Its roof: built along x, turned to run along y out of the front wall.
    length = pd + 0.9

    def place(geo):
        return turn_z(geo, 90, (0, y0 - length / 2 + 0.45, 0))

    gable_roof(b, M, length, pw / 2 + 0.1, post_h + 0.13, math.radians(45), "shingle", 0.35, 0.35, ends=(-1,), mat_axis="y",
               place=place)


def build_smithy(b, M):
    W, D, h = 6.0, 5.0, 2.5
    pitch = math.radians(40)
    top = log_walls(b, M, W, D, h, walls=("back", "left", "right"), gable=(pitch, h), seed=5)
    # The front: a beam on two posts carries the roof.
    for x in (-W / 2 + 0.05, W / 2 - 0.05):
        b.add(log((x, -D / 2, -SINK), (x, -D / 2, top), 0.12), M["wood_z"], "root", "post")
    b.add(log((-W / 2 - EXT, -D / 2, top - 0.12), (W / 2 + EXT, -D / 2, top - 0.12), 0.13), M["wood_x"], "root", "beam")
    sill_stones(b, M, W, D, 5)
    gable_roof(b, M, W + 2 * EXT + 1.0, D / 2 + LOG_R, top, pitch, "shingle", 0.9, 0.5)
    # The forge: a stone hearth against the back wall, embers on it, a few stones round its rim.
    fx, fy = -1.2, D / 2 - 0.85
    b.add(slab((fx, fy, 0.4 - SINK / 2), (0.7, 0, 0), (0, 0.55, 0), (0, 0, 0.4 + SINK / 2)), M["rock"], "root", "forge")
    for k in range(9):
        a = 2 * math.pi * k / 9
        stone(b, M, (fx + 0.6 * math.cos(a), fy + 0.45 * math.sin(a), 0.82), (0.14, 0.12, 0.09), 60 + k, amp=0.15)
    b.add(slab((fx, fy, 0.82), (0.5, 0, 0), (0, 0.36, 0), (0, 0, 0.04), 4, 4,
               lambda u, v: 0.05 * max(0.0, noise.noise(V((u * 3, v * 3, 2.0))))), M["ember"], "root", "embers")
    # The bellows: two boards and the leather between, by the hearth's side.
    bx = fx - 1.15
    for zz in (0.55, 0.85):
        b.add(slab((bx, fy, zz), (0.28, 0, 0), (0, 0.42, 0), (0, 0, 0.02)), M["planks_y"], "root", "bellows")
    b.add(slab((bx, fy + 0.05, 0.7), (0.25, 0, 0), (0, 0.35, 0), (0, 0, 0.13)), M["leather"], "root", "bellows")
    for x in (bx - 0.2, bx + 0.2):
        b.add(log((x, fy - 0.3, -SINK), (x, fy - 0.3, 0.55), 0.04), M["wood_z"], "root", "bellows")
        b.add(log((x, fy + 0.3, -SINK), (x, fy + 0.3, 0.55), 0.04), M["wood_z"], "root", "bellows")
    # The anvil on a stump, a water tub by it.
    ax, ay = 0.8, 0.2
    b.add(tube([((ax, ay, -SINK), 0.3, 0.3), ((ax, ay, 0.5), 0.27, 0.27)], sub=1, n=10, ref=V((1, 0, 0))), M["wood_z"], "root", "stump")
    b.add(box((ax, ay, 0.58), (0.36, 0.2, 0.16)), M["iron"], "root", "anvil")
    b.add(box((ax, ay, 0.71), (0.5, 0.24, 0.1)), M["iron"], "root", "anvil")
    b.add(tube([((ax + 0.25, ay, 0.71), 0.08, 0.05), ((ax + 0.52, ay, 0.73), 0.01, 0.01)], sub=1, n=8, ref=V((0, 0, 1))),
          M["iron"], "root", "anvil")
    tx, ty = 2.0, 0.9
    b.add(tube([((tx, ty, -SINK), 0.36, 0.36), ((tx, ty, 0.55), 0.38, 0.38)], sub=1, n=12, ref=V((1, 0, 0)), caps=(True, False)),
          M["planks_x"], "root", "tub")
    b.add(tube([((tx, ty, 0.5), 0.35, 0.35), ((tx, ty, 0.5), 0.35, 0.35)], sub=1, n=12, ref=V((1, 0, 0))), M["water"], "root", "tub")
    b.add(ellipsoid((tx, ty, 0.48), (0.35, 0.35, 0.02), n=12, rings=3), M["water"], "root", "tub")


def build_tavern(b, M):
    log_house(b, M, 12.0, 6.5, 2.7, math.radians(40), "shingle", doors=((0.0, 1.7, 1.9),),
              windows=(("front", -4.0, 1.05), ("front", -2.2, 1.05), ("front", 2.2, 1.05), ("front", 4.0, 1.05),
                       ("back", -3.0, 1.05), ("back", 3.0, 1.05), ("left", 0.0, 1.05), ("right", 1.0, 1.05)),
              seed=6, ov=(0.8, 0.7, 0.5))
    # A bench either side of the door.
    for x in (-1.5, 1.5):
        y = -6.5 / 2 - LOG_R - 0.3
        b.add(box((x, y, 0.45), (1.1, 0.3, 0.06)), M["planks_y"], "root", "bench")
        for dx in (-0.45, 0.45):
            b.add(box((x + dx, y, 0.2 - SINK / 2), (0.08, 0.24, 0.45 + SINK)), M["wood_z"], "root", "bench")


def build_granary(b, M):
    W, D, z0, h = 5.0, 3.6, 0.5, 2.8
    pitch = math.radians(35)
    # The stones it stands on.
    rnd = random.Random(7)
    for x in (-W / 2, 0.0, W / 2):
        for y in (-D / 2, D / 2):
            stone(b, M, (x, y, 0.12), (0.35, 0.3, 0.38 * rnd.uniform(0.95, 1.05)), 70 + int(x * 3 + y * 7))
    door_w, door_h = 0.9, 1.55
    holes = {"front": [(-door_w / 2, door_w / 2, z0 - 0.1, z0 + door_h)]}
    top = log_walls(b, M, W, D, h, z0=z0, holes=holes, gable=(pitch, h), seed=7)
    door(b, M, "front", W, D, -door_w / 2, door_w / 2, z0, z0 + door_h)
    # The gallery: a plank floor on stones in front, carved posts under the long eave, a low rail.
    gd = 1.4
    y0, y1 = -D / 2 - LOG_R, -D / 2 - LOG_R - gd
    b.add(box((0, (y0 + y1) / 2, z0 - 0.06), (W + 2 * EXT, gd, 0.12)), M["planks_y"], "root", "deck")
    for x in (-W / 2, -W / 6, W / 6, W / 2):
        stone(b, M, (x, y1 + 0.15, 0.12), (0.22, 0.2, 0.35), 80 + int(x * 10))
        zt = top - (y0 - (y1 + 0.15)) * math.tan(pitch) - 0.05
        b.add(tube([((x, y1 + 0.15, z0), 0.09, 0.09), ((x, y1 + 0.15, (z0 + zt) / 2), 0.065, 0.065), ((x, y1 + 0.15, zt - 0.2), 0.09, 0.09),
                    ((x, y1 + 0.15, zt), 0.07, 0.07)], sub=3, n=8, ref=V((1, 0, 0))), M["wood_z"], "root", "post")
    b.add(log((-W / 2 - EXT, y1 + 0.15, z0 + 0.75), (W / 2 + EXT, y1 + 0.15, z0 + 0.75), 0.05), M["wood_x"], "root", "rail")
    zt = top - (y0 - (y1 + 0.15)) * math.tan(pitch)
    b.add(log((-W / 2 - EXT - 0.3, y1 + 0.15, zt - 0.05), (W / 2 + EXT + 0.3, y1 + 0.15, zt - 0.05), 0.09), M["wood_x"], "root", "beam")
    gable_roof(b, M, W + 2 * EXT + 1.0, D / 2 + LOG_R, top, pitch, "shingle", gd + 0.5, 0.5)


def build_barn(b, M):
    W, D, h = 10.0, 7.0, 3.2
    pitch = math.radians(48)
    t = 0.06
    # The frame: corner and middle posts, sill and top beams.
    for x in (-W / 2, -W / 4, 0.0, W / 4, W / 2):
        for y in (-D / 2, D / 2):
            if x == 0.0 and y < 0:
                continue  # the door
            b.add(box((x, y, (h - SINK) / 2), (0.2, 0.2, h + SINK)), M["wood_z"], "root", "post")
    for y in (-D / 2, 0.0, D / 2):
        for x in (-W / 2, W / 2):
            b.add(box((x, y, (h - SINK) / 2), (0.2, 0.2, h + SINK)), M["wood_z"], "root", "post")
    for y in (-D / 2, D / 2):
        b.add(log((-W / 2 - 0.2, y, h - 0.1), (W / 2 + 0.2, y, h - 0.1), 0.13), M["wood_x"], "root", "beam")
    for x in (-W / 2, W / 2):
        b.add(log((x, -D / 2 - 0.2, h - 0.1), (x, D / 2 + 0.2, h - 0.1), 0.13), M["wood_y"], "root", "beam")
        b.add(log((x, -D / 2 - 0.1, 0.12), (x, D / 2 + 0.1, 0.12), 0.12), M["wood_y"], "root", "sill")
    # The plank walls; the front split round the door.
    dw, dh = 3.2, 2.8
    for y in (-D / 2 - 0.13, D / 2 + 0.13):
        spans = [(-W / 2, W / 2)] if y > 0 else [(-W / 2, -dw / 2), (dw / 2, W / 2)]
        for a0, a1 in spans:
            b.add(box(((a0 + a1) / 2, y, (h - 0.05 - SINK) / 2), (a1 - a0 + 0.2, t, h - 0.05 + SINK)), M["planks_x"], "root", "wall")
        b.add(log((-W / 2 - 0.2, y, 0.12), (W / 2 + 0.2, y, 0.12), 0.12), M["wood_x"], "root", "sill")
    b.add(box((0, -D / 2 - 0.13, (h + dh) / 2), (dw + 0.2, t, h - dh)), M["planks_x"], "root", "wall")
    for x in (-W / 2 - 0.13, W / 2 + 0.13):
        b.add(box((x, 0, (h - 0.05 - SINK) / 2), (t, D + 0.2, h - 0.05 + SINK)), M["planks_y"], "root", "wall")
        # The plank gable: a triangle under the roof.
        rise = (D / 2 + 0.2) * math.tan(pitch)
        pts = [(-(D / 2 + 0.2), 0.0), (D / 2 + 0.2, 0.0), (0.0, rise)]
        b.add(extrude(pts, (x, 0, h), (0, 1, 0), (0, 0, 1), t), M["planks_y"], "root", "gable")
    # The doors: two plank leaves, a Z of boards on each, the frame round them.
    for k in (-1, 1):
        cx = k * dw / 4
        b.add(box((cx, -D / 2 - 0.12, dh / 2), (dw / 2 - 0.02, t, dh)), M["planks_x"], "root", "door")
        for zz in (0.35, dh - 0.35):
            b.add(box((cx, -D / 2 - 0.17, zz), (dw / 2 - 0.1, 0.04, 0.14)), M["wood_x"], "root", "door")
        ang = math.atan2(dh - 0.7, dw / 2 - 0.2)
        b.add(slab((cx, -D / 2 - 0.17, dh / 2), V((math.cos(ang), 0, math.sin(ang) * k)) * ((dh - 0.7) / math.sin(ang) / 2),
                   V((0, 0.02, 0)), V((-math.sin(ang) * k, 0, math.cos(ang))) * 0.07), M["wood_x"], "root", "door")
    for x in (-dw / 2 - 0.08, dw / 2 + 0.08):
        b.add(box((x, -D / 2 - 0.13, dh / 2), (0.16, 0.24, dh + 0.1)), M["wood_z"], "root", "frame")
    b.add(box((0, -D / 2 - 0.13, dh + 0.08), (dw + 0.4, 0.24, 0.16)), M["wood_x"], "root", "frame")
    gable_roof(b, M, W + 1.2, D / 2 + 0.2, h + 0.02, pitch, "thatch", 0.7, 0.7)


def build_well_sweep(b, M):
    rnd = random.Random(9)
    # The crib: a square of logs, the ends crossing.
    s, r = 0.55, 0.09
    for k in range(4):
        z = r + k * 2 * r * 0.9
        for d in (-s, s):
            b.add(log((-s - 0.15, d, z), (s + 0.15, d, z), r * rnd.uniform(0.95, 1.05)), M["wood_x"], "root", "crib")
            b.add(log((d, -s - 0.15, z + r * 0.9), (d, s + 0.15, z + r * 0.9), r * rnd.uniform(0.95, 1.05)), M["wood_y"], "root", "crib")
    b.add(box((0, 0, 0.25), (2 * s - 0.1, 2 * s - 0.1, 0.1)), M["water"], "root", "water")
    # The post with its fork, the sweep pole pivoting in it.
    px = -2.2
    b.add(tube([((px, 0, -SINK), 0.17, 0.17), ((px, 0, 2.6), 0.13, 0.13)], sub=1, n=8, ref=V((1, 0, 0))), M["wood_z"], "root", "post")
    for d in (-1, 1):
        b.add(tube([((px, 0, 2.55), 0.08, 0.08), ((px, d * 0.14, 3.0), 0.06, 0.06), ((px, d * 0.17, 3.25), 0.05, 0.05)], sub=2, n=6,
                   ref=V((1, 0, 0))), M["wood_z"], "root", "fork")
    pivot = V((px, 0, 3.1))
    end = V((0, 0, 4.6))
    tail = pivot + (pivot - end) * 0.55
    b.add(tube([(tail, 0.08, 0.08), (pivot, 0.07, 0.07), (end, 0.045, 0.045)], sub=2, n=7, ref=V((0, 1, 0))), M["wood_x"], "root", "pole")
    b.add(log((px, -0.2, 3.1), (px, 0.2, 3.1), 0.03), M["wood_y"], "root", "pin")
    stone(b, M, (tail.x + 0.1, 0, tail.z - 0.18), (0.22, 0.2, 0.2), 90)
    # The rod hanging from the pole's end, the bucket on it.
    b.add(log(end, (0, 0, 1.25), 0.025, n=6), M["wood_z"], "root", "rod")
    b.add(tube([((0, 0, 0.92), 0.13, 0.13), ((0, 0, 1.2), 0.16, 0.16)], sub=1, n=10, ref=V((1, 0, 0))), M["planks_x"], "root", "bucket")
    b.add(tube([((0, 0, 1.2), 0.16, 0.16), ((0, 0, 1.3), 0.01, 0.01)], sub=1, n=10, ref=V((1, 0, 0)), caps=(False, False)),
          M["iron"], "root", "bucket")


def build_altar(b, M):
    rnd = random.Random(10)
    # Stacked stones: three tiers, each ring smaller.
    k = 0
    for tier, (rad, z, n, sz) in enumerate(((0.75, 0.15, 10, 0.3), (0.55, 0.48, 8, 0.27), (0.3, 0.78, 5, 0.22))):
        for i in range(n):
            a = 2 * math.pi * (i + 0.5 * tier) / n
            k += 1
            s = sz * rnd.uniform(0.85, 1.15)
            stone(b, M, (rad * math.cos(a), rad * math.sin(a), z), (s * 1.2, s, s * 0.85), 100 + k, amp=0.14)
    stone(b, M, (0, 0, 0.55), (0.6, 0.6, 0.45), 120, amp=0.08)
    stone(b, M, (0, 0, 0.92), (0.48, 0.45, 0.1), 121, amp=0.05)
    # Charred logs in a cross, embers between.
    for a in (20, 110, 65):
        d = V((math.cos(math.radians(a)), math.sin(math.radians(a)), 0)) * 0.32
        b.add(log(V((0, 0, 1.06)) - d, V((0, 0, 1.06)) + d, 0.055, n=7), M["ember"], "root", "log")
    b.add(ellipsoid((0, 0, 1.0), (0.3, 0.3, 0.06), n=10, rings=4), M["ember"], "root", "embers")


def build_pier(b, M):
    L, w, deck = 8.0, 1.6, 0.35
    rnd = random.Random(11)
    # Posts in pairs every 2 m, from the deck down into the lake bed.
    for i in range(5):
        y = -0.3 - i * (L - 0.6) / 4
        for x in (-w / 2 + 0.08, w / 2 - 0.08):
            b.add(log((x, y, -2.0), (x + rnd.uniform(-0.03, 0.03), y, deck + 0.12), 0.1 * rnd.uniform(0.9, 1.1), n=8), M["wood_z"], "root",
                  "post")
        b.add(log((-w / 2 - 0.05, y, deck - 0.16), (w / 2 + 0.05, y, deck - 0.16), 0.08), M["wood_x"], "root", "beam")
    for x in (-w / 2 + 0.2, w / 2 - 0.2):
        b.add(log((x, 0.1, deck - 0.09), (x, -L, deck - 0.09), 0.07), M["wood_y"], "root", "beam")
    # The deck: planks across, each a little apart and uneven.
    n = int(L / 0.24)
    for i in range(n):
        y = -0.1 - i * L / n
        b.add(box((rnd.uniform(-0.04, 0.04), y, deck - 0.025 + rnd.uniform(-0.01, 0.01)),
                  (w * rnd.uniform(0.96, 1.04), L / n - 0.02, 0.05)), M["planks_y"], "root", "deck")


def build_palisade(b, M):
    rnd = random.Random(12)
    n, L = 24, 6.0
    for i in range(n):
        x = -L / 2 + (i + 0.5) * L / n
        r = 0.125 * rnd.uniform(0.9, 1.08)
        top = 3.0 + rnd.uniform(-0.15, 0.15)
        y = rnd.uniform(-0.02, 0.02)
        b.add(tube([((x, y, -0.3), r, r), ((x, y, top - 0.35), r * 0.97, r * 0.97), ((x, y, top), 0.02, 0.02)], sub=1, n=8,
                   ref=V((1, 0, 0))), M["wood_z"], "root", "stake")
    for z in (0.9, 2.2):
        b.add(log((-L / 2, 0.2, z), (L / 2, 0.2, z), 0.08), M["wood_x"], "root", "rail")


GATE_Z0 = 0.1  # the lowest course over the base
GATE_ROOTS = 5  # courses below it: 1.17 m


def build_palisade_gate(b, M):
    gap, tw, th = 3.6, 2.4, 4.0
    for k, side in enumerate((-1, 1)):
        cx = side * (gap / 2 + tw / 2)

        before = len(b.verts)
        holes = {"front": [(-0.12, 0.12, 2.6, 3.1)]}
        top = log_walls(b, M, tw, tw, th, z0=GATE_Z0, holes=holes, seed=13 + k, ext=0.2)
        # The same courses go on under the base: a gate stands on a rampart's edge, its outer corners over lower ground.
        # Apart from the walls above, whose logs stay as they were.
        log_walls(b, M, tw, tw, GATE_Z0 + 0.2, z0=GATE_Z0 - GATE_ROOTS * 2 * LOG_R * 0.9, seed=113 + k, ext=0.2)
        frame(b, M, "front", tw, tw, -0.12, 0.12, 2.6, 3.1, LOG_R, M["wood_z"])
        b.verts[before:] = [p + V((cx, 0, 0)) for p in b.verts[before:]]
        # A short gable roof, its ridge along y (front to back), the horse heads over the front and the back.
        gable_roof(b, M, tw + 0.9, tw / 2 + LOG_R, top, math.radians(45), "shingle", 0.4, 0.4, ends=(-1, 1), mat_axis="y",
                   place=lambda g, cx=cx: turn_z(g, 90, (cx, 0, 0)))
    # The beam over the way, a plank walk on it.
    zb = th - 0.6
    b.add(log((-gap / 2 - 0.3, -0.5, zb), (gap / 2 + 0.3, -0.5, zb), 0.16), M["wood_x"], "root", "beam")
    b.add(log((-gap / 2 - 0.3, 0.5, zb), (gap / 2 + 0.3, 0.5, zb), 0.16), M["wood_x"], "root", "beam")
    b.add(box((0, 0, zb + 0.2), (gap + 0.4, 1.4, 0.08)), M["planks_y"], "root", "walk")
    # Pointed stakes along the walk's front: a parapet.
    for i in range(14):
        x = -gap / 2 + (i + 0.5) * gap / 14
        b.add(tube([((x, -0.75, zb - 0.3), 0.1, 0.1), ((x, -0.75, zb + 1.0), 0.1, 0.1), ((x, -0.75, zb + 1.25), 0.02, 0.02)], sub=1, n=7,
                   ref=V((1, 0, 0))), M["wood_z"], "root", "stake")
    # The gate leaves, swung open inwards (+y) against the towers.
    lw, lh = gap / 2 - 0.05, 3.0
    for side in (-1, 1):
        x = side * (gap / 2 - 0.1)
        b.add(box((x, lw / 2 + 0.05, lh / 2 + 0.05), (0.08, lw, lh)), M["planks_y"], "root", "leaf")
        for zz in (0.5, lh - 0.4):
            b.add(box((x - side * 0.06, lw / 2 + 0.05, zz), (0.04, lw - 0.1, 0.14)), M["wood_y"], "root", "leaf")


def build_haystack(b, M):
    prof = [(0.0, 3.3), (0.25, 3.15), (0.7, 2.5), (1.1, 1.7), (1.4, 0.9), (1.55, 0.35), (1.45, 0.0), (1.4, -SINK), (0.0, -SINK)]
    geo = revolve(prof, 18)  # clockwise: the top down the outside, back up the middle
    b.add(lumpy(geo, (0, 0, 1.2), 0.1, 1.8, 14, flat=1.0), M["hay"], "root", "hay")
    b.add(tube([((0, 0, -SINK), 0.06, 0.06), ((0.02, 0, 3.7), 0.04, 0.04)], sub=1, n=6, ref=V((1, 0, 0))), M["wood_z"], "root", "pole")


# ---------------------------------------------------------------- the village props (plan village-props)


def sails(b, M, c, R, r0, wide, bars=3):
    """Four lattice sails in an X in the plane y = c.y round the hub c: a stock R long each, the lattice from r0 out
    on its anticlockwise side, `wide` across, `bars` long bars and sail bars every ~0.42 m."""
    for k in range(4):
        a = math.radians(45 + 90 * k)
        u, w = V((math.cos(a), 0, math.sin(a))), V((-math.sin(a), 0, math.cos(a)))
        b.add(slab(c + u * (R / 2 - 0.1), u * (R / 2 + 0.1), V((0, 0.08, 0)), w * 0.08), M["wood_x"], "root", "stock")
        for i in range(1, bars + 1):
            b.add(slab(c + u * ((r0 + R) / 2) + w * (wide * i / bars), u * ((R - r0) / 2), V((0, 0.03, 0)), w * 0.03), M["wood_x"], "root",
                  "sail")
        n = int((R - r0) / 0.42) + 1
        for i in range(n):
            t = r0 + i * (R - r0) / (n - 1)
            b.add(slab(c + u * t + w * (wide / 2) + V((0, 0.04, 0)), w * (wide / 2 + 0.03), V((0, 0.025, 0)), u * 0.025), M["wood_x"], "root",
                  "sail")


def octagon(rings, sides=8):
    """A closed octagonal frustum through rings [(circumradius, z)] (from the bottom up), its flat faces facing +-x and
    +-y; the side faces' uvs in metres (u across the face, v up its slope), so a "pattern" material lies flat on it.
    sides=4: a square one (the Guild of Air's spire)."""
    verts, faces, fuv = [], [], []
    half = 180 / sides
    angles = [math.radians(half + 2 * half * k) for k in range(sides)]
    for r, z in rings:
        verts.extend(V((r * math.cos(a), r * math.sin(a), z)) for a in angles)
    v0 = 0.0
    for i in range(len(rings) - 1):
        (ra, za), (rb, zb) = rings[i], rings[i + 1]
        wa, wb = 2 * ra * math.sin(math.radians(half)), 2 * rb * math.sin(math.radians(half))
        slope = math.hypot((ra - rb) * math.cos(math.radians(half)), zb - za)
        for k in range(sides):
            k2 = (k + 1) % sides
            f = [i * sides + k, i * sides + k2, (i + 1) * sides + k2, (i + 1) * sides + k]
            uvs = [(wa / 2, v0), (-wa / 2, v0), (-wb / 2, v0 + slope), (wb / 2, v0 + slope)]
            mid = (angles[k] + angles[k2]) / 2
            _face(faces, fuv, verts, f, uvs, V((math.cos(mid), math.sin(mid), 0)))
        v0 += slope
    last = (len(rings) - 1) * sides
    for base, up in ((0, -1), (last, 1)):
        _face(faces, fuv, verts, [base + k for k in range(sides)], [(math.cos(a), math.sin(a)) for a in angles], V((0, 0, up)))
    return verts, faces, fuv


def octagon_face(rings, k, z, out=0.0):
    """On the flat face k (0: +x, then anticlockwise) of the frustum `rings` at height z: (the point `out` metres
    outside it, its outward normal, its horizontal along-axis)."""
    for (ra, za), (rb, zb) in zip(rings, rings[1:]):
        if za <= z <= zb:
            break
    ap = lambda r: r * math.cos(math.radians(22.5))  # noqa: E731
    t = (z - za) / (zb - za)
    a = math.radians(45 * k)
    radial = V((math.cos(a), math.sin(a), 0))
    n = (radial * (zb - za) + V((0, 0, ap(ra) - ap(rb)))).normalized()
    p = radial * (ap(ra) + (ap(rb) - ap(ra)) * t) + V((0, 0, z))
    return p + n * out, n, V((-math.sin(a), math.cos(a), 0))


def build_windmill(b, M):
    zb, zt = 1.9, 9.6
    base = [(3.7, -SINK), (3.7, zb - 0.1), (3.55, zb)]
    tower = [(3.55, zb - 0.02), (3.3, zb + 0.45), (1.9, zt)]
    b.add(octagon(base), M["fieldstone"], "root", "base")
    b.add(octagon(tower), M["shingle_wall"], "root", "tower")
    # The base's door at the back (+y), plank leaves in a board frame; a flat stone step before it.
    ap = 3.7 * math.cos(math.radians(22.5))
    b.add(box((0, ap + 0.03, 0.9), (1.0, 0.06, 1.8)), M["planks_x"], "root", "door")
    for x in (-0.57, 0.57):
        b.add(box((x, ap + 0.05, 0.95), (0.14, 0.08, 1.95)), M["wood_z"], "root", "frame")
    b.add(box((0, ap + 0.05, 1.9), (1.28, 0.1, 0.14)), M["wood_x"], "root", "frame")
    stone(b, M, (0, ap + 0.55, 0.0), (0.7, 0.4, 0.12), 320, amp=0.06)
    # Small windows up the tower, a dark pane in a pale frame laid on the sloping face.
    for k, z in ((0, 3.6), (2, 5.2), (4, 4.0), (6, 6.4), (1, 7.4), (5, 7.0), (3, 8.4)):
        p, n, along = octagon_face(tower, k, z, 0.02)
        up = n.cross(along).normalized()
        b.add(slab(p, along * 0.17, up * 0.22, n * 0.02), M["pane"], "root", "pane")
        for s in (-1, 1):
            b.add(slab(p + along * (s * 0.2) + n * 0.01, along * 0.035, up * 0.26, n * 0.03), M["trim"], "root", "frame")
            b.add(slab(p + up * (s * 0.25) + n * 0.01, along * 0.24, up * 0.035, n * 0.03), M["trim"], "root", "frame")
    # The curb on the tower's top, the cap on it: a plank body and a shingled gable roof, its ridge front to back.
    b.add(octagon([(2.05, zt - 0.05), (2.05, zt + 0.22)]), M["wood_z"], "root", "curb")
    cw, cl, zc = 3.8, 4.2, zt + 0.22
    b.add(box((0, 0, zc + 0.2), (cw, cl, 0.4)), M["planks_x"], "root", "cap")
    pitch = math.radians(36)
    gable_roof(b, M, cl + 0.5, cw / 2, zc + 0.4, pitch, "shingle", 0.25, 0.25, heads=False, mat_axis="y", place=lambda g: turn_z(g, 90))
    rise = cw / 2 * math.tan(pitch)
    for y in (-cl / 2, cl / 2):
        b.add(extrude([(-cw / 2, 0.0), (cw / 2, 0.0), (0.0, rise)], (0, y, zc + 0.4), (1, 0, 0), (0, 0, 1), 0.08), M["planks_x"], "root",
              "gable")
    # The windshaft out of the cap's front, the hub, the sails.
    hub = V((0, -cl / 2 - 0.55, zc + 0.8))
    b.add(log((0, -cl / 2 + 0.8, hub.z + 0.1), tuple(hub), 0.18, n=10), M["wood_y"], "root", "shaft")
    b.add(tube([(hub + V((0, 0.15, 0)), 0.3, 0.3), (hub + V((0, -0.25, 0)), 0.25, 0.25)], sub=1, n=10, ref=V((0, 0, 1))), M["wood_y"],
          "root", "hub")
    sails(b, M, hub + V((0, -0.12, 0)), 7.8, 1.4, 1.8, bars=4)


def build_windmill_post(b, M):
    W, D, z0, z1 = 3.4, 4.0, 3.9, 8.3
    # The trestle: two crossed sill beams on stones, four quarter bars up to the post.
    for k, axis in enumerate("xy"):
        z = 0.32 + 0.24 * k
        e = V((2.4, 0, 0)) if axis == "x" else V((0, 2.4, 0))
        b.add(log(V((0, 0, z)) - e, V((0, 0, z)) + e, 0.15), M["wood_" + axis], "root", "sill")
        for s in (-1, 1):
            stone(b, M, tuple(e * (s * 0.92) + V((0, 0, 0.1))), (0.36, 0.34, 0.34), 300 + 2 * k + (s > 0), amp=0.12)
    for d in (V((1, 0, 0)), V((-1, 0, 0)), V((0, 1, 0)), V((0, -1, 0))):
        b.add(log(d * 2.0 + V((0, 0, 0.5)), d * 0.22 + V((0, 0, 2.7)), 0.1), M["wood_z"], "root", "bar")
    b.add(tube([((0, 0, 0.3), 0.29, 0.29), ((0, 0, z0 - 0.4), 0.24, 0.24)], sub=1, n=8, ref=V((1, 0, 0))), M["wood_z"], "root", "post")
    # The crown tree on the post, the two sheers on it carrying the body (and the landing at the back).
    b.add(log((-W / 2 - 0.1, 0, z0 - 0.27), (W / 2 + 0.1, 0, z0 - 0.27), 0.15), M["wood_x"], "root", "beam")
    for x in (-1.0, 1.0):
        b.add(log((x, -D / 2, z0 - 0.1), (x, D / 2 + 0.65, z0 - 0.1), 0.1), M["wood_y"], "root", "beam")
    # The body: plank walls round a frame, a floor.
    h = z1 - z0
    b.add(box((0, 0, z0 + 0.05), (W, D, 0.1)), M["planks_y"], "root", "floor")
    for y in (-D / 2, D / 2):
        b.add(box((0, y, z0 + h / 2), (W + 0.08, 0.08, h)), M["planks_x"], "root", "wall")
    for x in (-W / 2, W / 2):
        b.add(box((x, 0, z0 + h / 2), (0.08, D, h)), M["planks_y"], "root", "wall")
    for x in (-W / 2, W / 2):
        for y in (-D / 2, D / 2):
            b.add(box((x, y, z0 + h / 2), (0.16, 0.16, h + 0.04)), M["wood_z"], "root", "post")
    for z in (z0 + 0.08, z0 + h / 2, z1 - 0.06):
        for y in (-D / 2, D / 2):
            b.add(box((0, y * 1.03, z), (W, 0.06, 0.12)), M["wood_x"], "root", "girt")
        for x in (-W / 2, W / 2):
            b.add(box((x * 1.03, 0, z), (0.06, D, 0.12)), M["wood_y"], "root", "girt")
    # A small window on the right side.
    b.add(box((W / 2 + 0.06, 0.6, z0 + 2.7), (0.03, 0.5, 0.5)), M["pane"], "root", "pane")
    for dz in (-0.29, 0.29):
        b.add(box((W / 2 + 0.08, 0.6, z0 + 2.7 + dz), (0.05, 0.66, 0.08)), M["trim"], "root", "frame")
        b.add(box((W / 2 + 0.08, 0.6 + dz, z0 + 2.7), (0.05, 0.08, 0.66)), M["trim"], "root", "frame")
    # The roof, its ridge front to back, the gables boarded.
    pitch = math.radians(42)
    gable_roof(b, M, D + 0.7, W / 2 + 0.04, z1, pitch, "shingle", 0.3, 0.3, heads=False, mat_axis="y", place=lambda g: turn_z(g, 90))
    rise = (W / 2 + 0.04) * math.tan(pitch)
    for y in (-D / 2, D / 2):
        b.add(extrude([(-W / 2 - 0.04, 0.0), (W / 2 + 0.04, 0.0), (0.0, rise)], (0, y, z1), (1, 0, 0), (0, 0, 1), 0.08), M["planks_x"],
              "root", "gable")
    # The windshaft out of the breast, the hub, four lattice sails in an X.
    hub = V((0, -D / 2 - 0.55, z1 - 0.9))
    b.add(log((0, -D / 2 + 0.6, hub.z + 0.08), tuple(hub), 0.16, n=10), M["wood_y"], "root", "shaft")
    b.add(tube([(hub + V((0, 0.15, 0)), 0.26, 0.26), (hub + V((0, -0.22, 0)), 0.22, 0.22)], sub=1, n=10, ref=V((0, 0, 1))), M["wood_y"],
          "root", "hub")
    sails(b, M, hub + V((0, -0.1, 0)), 6.2, 1.3, 1.5)
    # The back: the door, a landing, the ladder down to the ground, the tail pole to turn the mill by.
    b.add(box((0, D / 2 + 0.06, z0 + 1.0), (0.9, 0.04, 1.8)), M["planks_x"], "root", "door")
    for x in (-0.5, 0.5):
        b.add(box((x, D / 2 + 0.08, z0 + 1.0), (0.1, 0.06, 1.95)), M["wood_z"], "root", "frame")
    b.add(box((0, D / 2 + 0.08, z0 + 1.95), (1.1, 0.06, 0.1)), M["wood_x"], "root", "frame")
    b.add(box((0, D / 2 + 0.35, z0 - 0.02), (1.3, 0.6, 0.06)), M["planks_x"], "root", "landing")
    top, foot = V((0, D / 2 + 0.6, z0 - 0.05)), V((0, D / 2 + 3.2, -0.1))
    for x in (-0.42, 0.42):
        b.add(log(top + V((x, 0, 0)), foot + V((x, 0, 0)), 0.05, n=6), M["wood_y"], "root", "ladder")
    n = int(z0 / 0.3)
    for i in range(1, n):
        p = top.lerp(foot, i / n)
        b.add(box(tuple(p), (0.84, 0.18, 0.04)), M["planks_x"], "root", "ladder")
    tail = V((0, D / 2 + 4.4, 0.5))
    b.add(log((0, D / 2 - 1.0, z0 - 0.15), tuple(tail), 0.11), M["wood_y"], "root", "tail")
    stone(b, M, (0, tail.y + 0.1, 0.12), (0.3, 0.28, 0.25), 310)


def build_stable(b, M):
    W, D = 10.0, 4.5
    log_house(b, M, W, D, 2.6, math.radians(45), "thatch", doors=((0.0, 2.4, 2.1),),
              windows=(("front", -4.0, 1.3), ("front", 4.0, 1.3), ("back", -2.5, 1.3), ("back", 2.5, 1.3)), seed=21, ajar=True)
    wall = -D / 2 - LOG_R
    # Behind the open leaf a dark stall: board walls, straw, a bar across it, hay in the corner.
    x0, x1, y0, y1, z0, z1 = -0.04, 1.2, wall + 0.12, D / 2 - LOG_R - 0.15, 0.15, 2.25
    up = V((0, 0, 1))
    for corners, mat, out in (([(x0, y1, z0), (x1, y1, z0), (x1, y1, z1), (x0, y1, z1)], "smoked_planks_x", (0, -1, 0)),
                              ([(x0, y0, z0), (x0, y1, z0), (x0, y1, z1), (x0, y0, z1)], "smoked_planks_y", (1, 0, 0)),
                              ([(x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (x1, y0, z1)], "smoked_planks_y", (-1, 0, 0)),
                              ([(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)], "smoked_planks_x", (0, 0, -1))):
        verts, faces, fuv = [V(c) for c in corners], [], []
        size = (verts[1] - verts[0]).length, (verts[3] - verts[0]).length
        _face(faces, fuv, verts, [0, 1, 2, 3], [(0, 0), (size[0], 0), size, (0, size[1])], V(out))
        b.add((verts, faces, fuv), M[mat], "root", "inside")
    b.add(slab(((x0 + x1) / 2, (y0 + y1) / 2, z0), ((x1 - x0) / 2, 0, 0), (0, (y1 - y0) / 2, 0), up * 0.05, 3, 6,
               lambda u, v: 0.05 * noise.noise(V((u * 1.7, v * 4.1, 3.3)))), M["hay"], "root", "straw")
    c = V((0.75, y1 - 0.5, 0.2))
    b.add(lumpy(ellipsoid(c, (0.45, 0.5, 0.7), n=10, rings=5), c, 0.12, 2.5, 23), M["hay"], "root", "hay")
    b.add(log((x0, y0 + 0.75, 1.05), (x1, y0 + 0.75, 1.05), 0.05, n=6), M["wood_x"], "root", "bar_across")
    # The hay rack: a plank trough on legs against the wall, slats leaning out above it, hay in it.
    rx = -2.6
    b.add(box((rx, wall - 0.3, 0.62), (1.8, 0.5, 0.3)), M["planks_x"], "root", "rack")
    for x in (rx - 0.85, rx + 0.85):
        b.add(box((x, wall - 0.5, (0.5 - SINK) / 2), (0.08, 0.08, 0.5 + SINK)), M["wood_z"], "root", "rack")
    for i in range(12):
        x = rx - 0.82 + i * 1.64 / 11
        b.add(log((x, wall - 0.1, 0.78), (x, wall - 0.62, 1.6), 0.018, n=5), M["wood_z"], "root", "rack")
    b.add(log((rx - 0.9, wall - 0.62, 1.6), (rx + 0.9, wall - 0.62, 1.6), 0.04), M["wood_x"], "root", "rack")
    b.add(log((rx - 0.9, wall - 0.1, 0.78), (rx + 0.9, wall - 0.1, 0.78), 0.04), M["wood_x"], "root", "rack")
    hay = ellipsoid((rx, wall - 0.33, 1.05), (0.85, 0.3, 0.38), n=12, rings=5)
    b.add(lumpy(hay, (rx, wall - 0.33, 1.05), 0.12, 3.0, 22), M["hay"], "root", "hay")
    # The hitching rail: two posts and a pole, 2 m out from the wall.
    y = wall - 2.0
    for x in (1.8, 4.6):
        b.add(log((x, y, -SINK), (x, y, 1.08), 0.08, n=8), M["wood_z"], "root", "rail")
    b.add(log((1.6, y, 0.98), (4.8, y, 0.98), 0.055), M["wood_x"], "root", "rail")


def flower(b, M, kind, x, y, z, rnd):
    """A clump of one kind of flower standing on (x, y, z)."""
    seed = rnd.randint(0, 999)
    if kind == "peony":
        c = (x, y, z + 0.17)
        b.add(lumpy(ellipsoid(c, (0.2, 0.2, 0.18), n=10, rings=5), c, 0.2, 6.0, seed), M["leaf"], "root", "leaf")
        for k in range(3):
            a = 2 * math.pi * (k / 3 + rnd.random() * 0.2)
            b.add(ellipsoid((x + 0.11 * math.cos(a), y + 0.11 * math.sin(a), z + 0.36 + rnd.uniform(-0.03, 0.03)), (0.075, 0.075, 0.06), n=8,
                            rings=4), M["peony"], "root", "bloom")
    elif kind == "marigold":
        c = (x, y, z + 0.08)
        b.add(lumpy(ellipsoid(c, (0.12, 0.12, 0.1), n=8, rings=4), c, 0.2, 8.0, seed), M["leaf"], "root", "leaf")
        for k in range(5):
            a = 2 * math.pi * (k / 5 + rnd.random() * 0.15)
            b.add(ellipsoid((x + 0.08 * math.cos(a), y + 0.08 * math.sin(a), z + 0.19 + rnd.uniform(-0.02, 0.03)), (0.038, 0.038, 0.022), n=8,
                            rings=3), M["marigold"], "root", "bloom")
    elif kind == "lily":
        for k in range(3):
            a = 2 * math.pi * (k / 3 + rnd.random() * 0.2)
            out = V((math.cos(a), math.sin(a), 0))
            top = V((x, y, z)) + out * 0.07 + V((0, 0, 0.62 + rnd.uniform(-0.06, 0.06)))
            b.add(log((x + out.x * 0.02, y + out.y * 0.02, z), tuple(top), 0.012, n=4), M["leaf"], "root", "stem")
            for zz in (0.2, 0.38):
                b.add(ellipsoid(tuple(V((x, y, z + zz)) + out * 0.08), (0.02, 0.08, 0.012), n=6, rings=3, axis=V((0, 0, 1)), ref=out),
                      M["leaf"], "root", "leaf")
            for j in range(2):
                d = (out * 0.8 + V((0, 0, 0.5)) + V((-out.y, out.x, 0)) * (j - 0.5)).normalized()
                b.add(cone(top + d * 0.13, -d, 0.13, 0.05, n=6), M["lily"], "root", "bloom")
    else:  # rue: a bushy blue-green tuft of small lumps
        for k in range(6):
            a = 2 * math.pi * (k / 6 + rnd.random() * 0.1)
            d = 0.0 if k == 0 else 0.08
            c = (x + d * math.cos(a), y + d * math.sin(a), z + (0.2 if k == 0 else 0.1))
            b.add(lumpy(ellipsoid(c, (0.07, 0.07, 0.09), n=8, rings=4), c, 0.35, 25.0, seed + k), M["rue"], "root", "leaf")


KINDS = ["peony", "marigold", "lily", "rue"]


def build_flower_bed(b, M):
    rnd = random.Random(40)
    R = 0.75
    for k in range(17):
        a = 2 * math.pi * k / 17
        s = rnd.uniform(0.85, 1.15)
        stone(b, M, (R * math.cos(a), R * math.sin(a), 0.03), (0.11 * s, 0.09 * s, 0.08 * s), 400 + k, amp=0.15)
    b.add(ellipsoid((0, 0, 0.0), (R - 0.04, R - 0.04, 0.15), n=14, rings=5), M["soil"], "root", "soil")
    flower(b, M, "peony", 0, 0, 0.12, rnd)
    for k in range(6):
        a = 2 * math.pi * (k + 0.3) / 6
        flower(b, M, ("marigold", "lily", "rue")[k % 3], 0.45 * math.cos(a), 0.45 * math.sin(a), 0.08, rnd)


def build_flower_bed_long(b, M):
    rnd = random.Random(41)
    L, w = 2.4, 0.8
    # The wattle: stakes round the bed, rods woven along each side.
    pts = [(x, s * w / 2) for x in [-L / 2 + i * L / 8 for i in range(9)] for s in (-1, 1)]
    pts += [(s * L / 2, 0.0) for s in (-1, 1)]
    for x, y in pts:
        b.add(log((x, y, -SINK), (x, y, 0.27), 0.02, n=5), M["wood_z"], "root", "stake")
    for z in (0.07, 0.14, 0.21):
        for y in (-w / 2, w / 2):
            b.add(log((-L / 2 - 0.03, y, z), (L / 2 + 0.03, y, z), 0.016, n=5), M["wood_x"], "root", "wattle")
        for x in (-L / 2, L / 2):
            b.add(log((x, -w / 2 - 0.03, z), (x, w / 2 + 0.03, z), 0.016, n=5), M["wood_y"], "root", "wattle")
    h = 0.17
    b.add(slab((0, 0, (h - SINK) / 2), (L / 2 - 0.02, 0, 0), (0, w / 2 - 0.02, 0), (0, 0, (h + SINK) / 2), 8, 3,
               lambda u, v: 0.03 * noise.noise(V((u * 4, v * 2, 5.0))) - 0.03 * max(abs(u) ** 8, abs(v) ** 4)), M["soil"], "root", "soil")
    n = 7
    for i in range(n):
        x = -L / 2 + 0.22 + i * (L - 0.44) / (n - 1)
        flower(b, M, ("marigold", "lily", "peony", "rue")[i % 4], x, 0.12 * (1 if i % 2 else -1), h, rnd)


def wheel(b, M, x, y, zc, rim):
    """A wheel standing at (x, y), its axle's height zc: a rim, an iron tyre, a hub, ten spokes."""
    for rr, rx, ry, mat in ((rim, 0.05, 0.035, M["wood_x"]), (rim + 0.057, 0.012, 0.04, M["iron"])):
        ring = [((x, y + rr * math.cos(t), zc + rr * math.sin(t)), rx, ry) for t in (2 * math.pi * i / 20 for i in range(20))]
        b.add(tube(ring, sub=1, n=6, ref=V((1, 0, 0)), closed=True, caps=(False, False)), mat, "root", "wheel")
    b.add(tube([((x - 0.13, y, zc), 0.07, 0.07), ((x - 0.08, y, zc), 0.1, 0.1), ((x + 0.08, y, zc), 0.1, 0.1), ((x + 0.13, y, zc), 0.07, 0.07)],
               sub=1, n=10, ref=V((0, 0, 1))), M["wood_x"], "root", "hub")
    for i in range(10):
        t = 2 * math.pi * (i + 0.5) / 10
        c, sn = math.cos(t), math.sin(t)
        b.add(log((x, y + 0.08 * c, zc + 0.08 * sn), (x, y + (rim - 0.03) * c, zc + (rim - 0.03) * sn), 0.022, n=5), M["wood_z"], "root", "spoke")


def cart(b, M, hay, broken=False):
    before = len(b.verts)
    zc, rim, track = 0.62, 0.52, 0.78
    for s in (-1,) if broken else (-1, 1):
        wheel(b, M, s * track, 0, zc, rim)
    b.add(log((-track - 0.15, 0, zc), (track + 0.15, 0, zc), 0.05), M["wood_x"], "root", "axle")
    # The bed: two beams going on forward as the shafts, a plank floor, ladder sides, end boards.
    zf, y0, y1 = zc + 0.2, -1.0, 1.25
    for s in (-1, 1):
        b.add(log((s * 0.45, y1, zf - 0.08), (s * 0.45, y0, zf - 0.08), 0.06), M["wood_y"], "root", "beam")
        end = V((s * 0.45, y0, zf - 0.08)).lerp(V((s * 0.33, -3.1, zf - 0.08)), 0.42 if broken and s > 0 else 1.0)
        b.add(log((s * 0.45, y0, zf - 0.08), tuple(end), 0.05), M["wood_y"], "root", "shaft")
        for z, r in ((zf + 0.04, 0.03), (zf + 0.47, 0.035)):
            b.add(log((s * 0.56, y1, z), (s * 0.56, y0, z), r), M["wood_y"], "root", "side")
        for i in range(8):
            y = y0 + 0.05 + i * (y1 - y0 - 0.1) / 7
            b.add(log((s * 0.56, y, zf), (s * 0.56, y, zf + 0.5), 0.022, n=5), M["wood_z"], "root", "side")
    b.add(box((0, (y0 + y1) / 2, zf), (1.1, y1 - y0, 0.05)), M["planks_y"], "root", "floor")
    for y in (y0, y1):
        b.add(box((0, y, zf + 0.16), (1.1, 0.04, 0.3)), M["planks_x"], "root", "board")
    if hay:
        c = (0, (y0 + y1) / 2, zf + 0.45)
        b.add(lumpy(ellipsoid(c, (0.72, 1.3, 0.55), n=16, rings=8), c, 0.2, 3.5, 23), M["hay"], "root", "hay")
    # Tipped forward on the axle until the shafts' ends rest on the ground.
    tip = V((-3.1 - 0.0, (zf - 0.08) - zc))
    tilt = math.atan2(tip.y, -tip.x) + math.asin((zc - 0.05) / tip.length)
    rot, pivot = Matrix.Rotation(tilt, 3, "X"), V((0, 0, zc))
    b.verts[before:] = [pivot + rot @ (p - pivot) for p in b.verts[before:]]


def coach(b, M, bow):
    """A covered wagon: four wheels, plank sides leaning out, a linen cover sagging between five hoops, the driver's seat
    before it, a box behind; the shafts level, each on a prop near its end, so they stay when the horse has bolted (it
    stands 3.15 m out of the front, plan town-horses). bow: the Slavic shaft bow with its bells between the shafts' ends."""
    track, floor, y0, y1 = 0.78, 0.92, -1.45, 1.5
    for y, rim in ((-0.95, 0.42), (1.0, 0.5)):
        for s in (-1, 1):
            wheel(b, M, s * track, y, rim + 0.07, rim)
        b.add(log((-track - 0.15, y, rim + 0.07), (track + 0.15, y, rim + 0.07), 0.05), M["wood_x"], "root", "axle")
        b.add(box((0, y, (rim + 0.12 + floor - 0.09) / 2), (0.95, 0.13, floor - 0.09 - rim - 0.12)), M["wood_x"], "root", "bolster")
    b.add(log((0, -1.0, 0.6), (0, 1.05, 0.62), 0.045), M["wood_y"], "root", "beam")
    for s in (-1, 1):
        b.add(log((s * 0.42, y0, floor - 0.08), (s * 0.42, y1, floor - 0.08), 0.055), M["wood_y"], "root", "beam")
    b.add(box((0, (y0 + y1) / 2, floor), (1.12, y1 - y0, 0.05)), M["planks_y"], "root", "floor")
    # The sides: three boards each, leaning out, with stakes; the end boards.
    wide = lambda z: 0.56 + (z - floor) * 0.2  # noqa: E731
    top = floor + 0.5
    for s in (-1, 1):
        for k in range(3):
            z = floor + 0.1 + 0.165 * k
            out = V((s * 0.2, 0, 1)).normalized()
            b.add(slab((s * wide(z), (y0 + y1) / 2 + 0.01 * (k - 1), z), out * 0.076, (0, (y1 - y0) / 2 + 0.03, 0), V((s * out.z, 0, -s * out.x)) * 0.017), M["planks_y"], "root", "side")
        for y in (y0 + 0.12, -0.45, 0.5, y1 - 0.12):
            b.add(log((s * (wide(floor - 0.1) + 0.035), y, floor - 0.1), (s * (wide(top + 0.03) + 0.035), y, top + 0.03), 0.026, n=6), M["wood_z"], "root", "stake")
    for y, h in ((y0, 0.34), (y1, 0.5)):
        b.add(slab((0, y, floor + h / 2), (0.6, 0, 0), (0, 0, h / 2), (0, 0.018, 0)), M["planks_x"], "root", "board")
    # The cover on its hoops: up from the sides, nearly round; between two hoops it sags, its ends drawn in a little.
    c0, c1, rise, half = y0 + 0.2, y1 + 0.12, 1.02, wide(top) + 0.045
    arch = lambda t, r=0.0: (-(half + r) * math.copysign(abs(math.cos(t)) ** 0.8, math.cos(t)), top - 0.14 + (rise + r) * math.sin(t) ** 0.85)  # noqa: E731
    hoops = 5

    def cover(u, v):
        t = math.pi * min(1.0, max(0.0, u))
        x, z = arch(t)
        k = v * (hoops - 1)
        sag = 0.045 * abs(math.sin(math.pi * k)) ** 0.7 * math.sin(t) ** 0.5
        end = 0.05 * max(0.0, abs(2 * v - 1) - 0.82) / 0.18
        f = 1 - sag - end * math.sin(t)
        return V((x * f, c0 + (c1 - c0) * v + 0.02 * math.sin(9 * t) * (abs(2 * v - 1) > 0.95), top - 0.14 + (z - top + 0.14) * f))

    b.add(sheet(cover, 16, 16, thick=0.02), M["linen"], "root", "cover")
    for k in range(hoops):
        y = c0 + (c1 - c0) * k / (hoops - 1)
        y = min(max(y, c0 + 0.05), c1 - 0.05)
        ring = [((arch(math.pi * i / 14, -0.045)[0], y, arch(math.pi * i / 14, -0.045)[1]), 0.016, 0.02) for i in range(15)]
        b.add(tube(ring, sub=1, n=6, ref=V((0, 1, 0))), M["wood_x"], "root", "hoop")
    for s in (-1, 1):  # the cords that tie it down
        for y in (-0.8, 0.05, 0.9):
            b.add(log((s * (half + 0.012), y, top - 0.02), (s * (wide(floor + 0.06) + 0.03), y + 0.06, floor + 0.06), 0.007, n=4), M["leather"], "root", "cord")
    # Within: two benches along the sides, a sack and a bundle; the driver's seat; the box behind on its brackets.
    for s in (-1, 1):
        b.add(box((s * 0.36, 0.2, floor + 0.36), (0.3, 2.1, 0.04)), M["planks_y"], "root", "bench")
    for c, r, mat, seed in (((0.1, 1.05, floor + 0.2), (0.26, 0.22, 0.24), "herb_brown", 3), ((-0.12, 0.65, floor + 0.15), (0.2, 0.3, 0.18), "hay", 5)):
        b.add(lumpy(ellipsoid(c, r, n=10, rings=6), c, 0.15, 3.0, seed), M[mat], "root", "sack")
    b.add(box((0, y0 + 0.06, floor + 0.44), (1.2, 0.34, 0.045)), M["planks_x"], "root", "seat")
    for s in (-1, 1):
        b.add(box((s * 0.52, y0 + 0.06, floor + 0.22), (0.05, 0.28, 0.4)), M["wood_z"], "root", "seat")
    b.add(slab((0, y0 - 0.2, floor - 0.02), (0.55, 0, 0), (0, 0.18, 0.09), (0, -0.012, 0.024)), M["planks_x"], "root", "footboard")
    b.add(box((0, y1 + 0.26, floor + 0.13), (0.95, 0.42, 0.36)), M["planks_x"], "root", "chest")
    b.add(slab((0, y1 + 0.27, floor + 0.335), (0.505, 0, 0), (0, 0.235, 0), (0, 0, 0.02)), M["planks_x"], "root", "lid")
    for s in (-1, 1):
        b.add(box((s * 0.32, y1 + 0.265, floor + 0.14), (0.045, 0.438, 0.375)), M["iron"], "root", "band")
        b.add(log((s * 0.42, y1 - 0.1, floor - 0.08), (s * 0.42, y1 + 0.46, floor - 0.08), 0.03), M["wood_y"], "root", "bracket")
    # The shafts: from the front axle, up to the horse's flank, level; their ends drawn in a little.
    zs, end = 0.86, -4.15
    for s in (-1, 1):
        way = [(s * 0.46, -0.95, 0.56), (s * 0.47, -1.5, 0.66), (s * 0.465, -2.05, 0.82), (s * 0.455, -2.6, zs), (s * 0.45, -3.5, zs), (s * 0.41, end, zs + 0.02)]
        b.add(tube([(p, r, r) for p, r in zip(way, (0.045, 0.045, 0.042, 0.038, 0.036, 0.028))], sub=3, n=8, ref=V((0, 0, 1))), M["wood_y"], "root", "shaft")
        b.add(log((s * 0.475, -4.0, -0.03), (s * 0.425, -3.95, zs - 0.02), 0.02, n=6), M["wood_z"], "root", "prop")
        b.add(log((s * 0.40, -3.95, zs - 0.05), (s * 0.50, -3.95, zs - 0.045), 0.016, n=5), M["wood_x"], "root", "prop")
    b.add(log((-0.5, -1.35, 0.63), (0.5, -1.35, 0.63), 0.04), M["wood_x"], "root", "crossbar")
    if not bow:
        return
    y, foot, high = -3.8, zs + 0.0, 2.12
    arc = []
    for i in range(17):
        t = math.pi * i / 16
        arc.append(((-0.475 * math.copysign(abs(math.cos(t)) ** 0.62, math.cos(t)), y, foot + (high - foot) * math.sin(t) ** 0.72), 0.028, 0.045 + 0.012 * math.sin(t)))
    b.add(tube(arc, sub=2, n=8, ref=V((0, 1, 0))), M["paint_red"], "root", "bow")
    for i in (4, 6, 10, 12):  # carved bands
        p, q = V(arc[i][0]), V(arc[i + 1][0])
        b.add(tube([(p, 0.033, 0.06), (p.lerp(q, 0.35), 0.033, 0.06)], sub=1, n=8, ref=V((0, 1, 0))), M["carved"], "root", "band")
    for s in (-1, 1):
        ring = [((s * 0.452 + 0.062 * math.cos(t), y + 0.05 * math.cos(t), zs + 0.02 + 0.062 * math.sin(t)), 0.012, 0.03) for t in (2 * math.pi * i / 10 for i in range(10))]
        b.add(tube(ring, sub=1, n=4, ref=V((0, 1, 0)), closed=True, caps=(False, False)), M["leather"], "root", "loop")
    b.add(log((0, y, high - 0.02), (0, y, high - 0.1), 0.008, n=5), M["leather"], "root", "strap")
    b.add(log((-0.13, y, high - 0.1), (0.13, y, high - 0.1), 0.012, n=6), M["iron"], "root", "bar")
    for x, r in ((-0.105, 0.036), (0.0, 0.046), (0.105, 0.036)):
        prof = [(0.0, 0.0), (r * 0.45, -0.005), (r * 0.62, -r * 0.5), (r * 0.75, -r * 1.2), (r, -r * 1.8), (r * 0.85, -r * 1.78), (0.0, -r * 0.9)]
        geo = revolve(prof[::-1], 12)
        b.add(transform(geo, lambda p, x=x: p + V((x, y, high - 0.115))), M["bronze"], "root", "bell")
        b.add(ellipsoid((x, y, high - 0.115 - r * 1.8), (0.011, 0.011, 0.014), n=6, rings=4), M["iron"], "root", "clapper")


def build_coach(b, M):
    coach(b, M, False)


def build_coach_bow(b, M):
    coach(b, M, True)


def build_cart_broken(b, M, salt=False):
    """The cart with its right wheel off: down on that side, one shaft snapped short; the wheel flat on the ground beside
    it, a spoke or two gone (plan promotion-quests: the bell's cart)."""
    cart(b, M, False, broken=True)
    if salt:  # its load, before it tips with the bed
        rnd = random.Random(7)
        for k in range(14):
            at = V((rnd.uniform(-0.35, 0.35), rnd.uniform(-0.8, 1.0), 0.9 + rnd.uniform(0.0, 0.1)))
            b.add(ellipsoid(at, (rnd.uniform(0.08, 0.15), rnd.uniform(0.08, 0.15), rnd.uniform(0.05, 0.08)), n=8, rings=4),
                  M["lime"], "root", "salt")
    low = lambda a: min((Matrix.Rotation(a, 3, "Y") @ (p - V((-0.78, 0, 0)))).z for p in b.verts if p.x > 0)  # noqa: E731
    angle = 0.0
    while low(angle) > 0.0 and angle < 0.9:
        angle += 0.01
    rot, pivot = Matrix.Rotation(angle, 3, "Y"), V((-0.78, 0, 0))
    b.verts[:] = [pivot + rot @ (p - pivot) for p in b.verts]
    c, rim = V((1.75, -1.1, 0.07)), 0.52
    ring = [(tuple(c + V((rim * math.cos(t), rim * math.sin(t), 0.05 * math.sin(t)))), 0.035, 0.05) for t in (2 * math.pi * i / 20 for i in range(20))]
    b.add(tube(ring, sub=1, n=6, ref=V((0, 0, 1)), closed=True, caps=(False, False)), M["wood_x"], "root", "wheel")
    b.add(tube([(tuple(c + V((0, 0, -0.1))), 0.1, 0.1), (tuple(c + V((0, 0, 0.1))), 0.08, 0.08)], sub=1, n=10, ref=V((1, 0, 0))), M["wood_z"], "root", "hub")
    for i in range(10):
        if i in (2, 3, 7):
            continue
        t = 2 * math.pi * (i + 0.5) / 10
        d = V((math.cos(t), math.sin(t), 0.1 * math.sin(t)))
        b.add(log(tuple(c + d * 0.08), tuple(c + d * (rim - 0.03)), 0.022, n=5), M["wood_x"], "root", "spoke")


def build_cart_burnt(b, M):
    """Plan saturn-signs: the salt carter's cart, broken and burnt to charcoal by the road, lumps of salt still in its bed."""
    build_cart_broken(b, dict(M, wood_x=M["charred_x"], wood_y=M["charred_y"], wood_z=M["charred_z"], planks_x=M["charred_x"],
                              planks_y=M["charred_y"], iron=M["iron"]), salt=True)


def build_bell_broken(b, M):
    """A church bell 0.8 m across the mouth, on its side, sunk a little into the ground: a crack from the lip up to the
    shoulder, a piece of the rim gone. Bronze; four loops at its crown, the clapper hanging out of it."""
    n = 40
    outer = [(0.0, 0.7), (0.15, 0.7), (0.2, 0.67), (0.225, 0.6), (0.24, 0.48), (0.262, 0.34), (0.3, 0.2), (0.36, 0.08), (0.4, 0.0)]
    inner = [(0.375, 0.0), (0.32, 0.09), (0.262, 0.21), (0.225, 0.35), (0.2, 0.5), (0.16, 0.62), (0.0, 0.64)]
    verts, faces, fuv = revolve(outer + inner, n)

    def gone(f):
        mid = sum((verts[i] for i in f), V()) / len(f)
        if mid.xy.length < 0.17:
            return False
        a, top = math.degrees(math.atan2(mid.y, mid.x)), 0.5
        width = 4.6 + 5.0 * max(0.0, 1 - mid.z / 0.5)  # the crack, widest at the lip
        return (abs(a - 4.5) < width and mid.z < top) or (4 < a < 48 and mid.z < 0.1)

    kept = [k for k, f in enumerate(faces) if not gone(f)]
    faces, fuv = [faces[k] for k in kept], [fuv[k] for k in kept]
    # On its side, the mouth to the front and a little down, the break upwards.
    rot = Matrix.Rotation(math.radians(98), 3, "X") @ Matrix.Rotation(math.radians(62), 3, "Z")
    raw = [rot @ p for p in verts]
    shift = V((0, 0.35, -min(p.z for p in raw) - 0.06))
    place = lambda geo: transform(geo, lambda p: rot @ p + shift)  # noqa: E731
    b.add(([p + shift for p in raw], faces, fuv), M["bronze"], "root", "bell")
    for z, r, w in ((0.045, 0.383, 0.013), (0.53, 0.236, 0.008), (0.57, 0.231, 0.008)):  # raised bands, open at the break
        arc = [math.radians(a) for a in range(52, 351, 13)]
        b.add(place(tube([((r * math.cos(t), r * math.sin(t), z), w, w) for t in arc], sub=1, n=6, ref=V((0, 0, 1)))), M["bronze"], "root", "band")
    for a in (0, 90, 180, 270):
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        b.add(place(tube([((0.13 * c, 0.13 * s, 0.68), 0.022, 0.022), ((0.12 * c, 0.12 * s, 0.78), 0.022, 0.022), ((0.02 * c, 0.02 * s, 0.81), 0.024, 0.024)],
                         sub=2, n=7, ref=V((-s, c, 0)))), M["bronze"], "root", "crown")
    b.add(place(tube([((0.02, 0, 0.62), 0.014, 0.014), ((0.1, -0.12, 0.2), 0.016, 0.016), ((0.13, -0.19, 0.03), 0.045, 0.045), ((0.14, -0.21, -0.03), 0.025, 0.025)],
                     sub=2, n=8, ref=V((1, 0, 0)))), M["iron"], "root", "clapper")


def build_cart(b, M):
    cart(b, M, False)


def build_cart_hay(b, M):
    cart(b, M, True)


BARREL = [(0.0, 0.87), (0.255, 0.87), (0.275, 0.9), (0.305, 0.72), (0.32, 0.45), (0.305, 0.18), (0.275, 0.0), (0.0, 0.0)]


def barrel(b, M, place):
    """A stave barrel standing on its origin, moved by place(geo); its hoops iron."""
    b.add(place(revolve(BARREL, 18)), M["planks_x"], "root", "barrel")
    side = BARREL[2:-1]
    for z in (0.07, 0.24, 0.66, 0.83):
        (r0, z0), (r1, z1) = next((p, q) for p, q in zip(side, side[1:]) if q[1] <= z <= p[1])
        r = r0 + (r1 - r0) * (z - z0) / (z1 - z0) + 0.007
        ring = [((r * math.cos(t), r * math.sin(t), z), 0.008, 0.028) for t in (2 * math.pi * i / 18 for i in range(18))]
        b.add(place(tube(ring, sub=1, n=4, ref=V((0, 0, 1)), closed=True, caps=(False, False))), M["iron"], "root", "hoop")


def build_barrel(b, M):
    barrel(b, M, lambda g: transform(g, lambda p: p + V((0, 0, -0.02))))


def build_barrel_stack(b, M):
    for y in (-0.3, 0.3):
        b.add(log((-0.75, y, 0.06), (0.75, y, 0.06), 0.07), M["wood_x"], "root", "chock")
    r = 0.325
    low = r + 0.09
    for x, z in ((-r, low), (r, low), (0.0, low + math.sqrt((2 * r) ** 2 - r ** 2))):
        # On its side, its ends to the front and the back.
        barrel(b, M, lambda g, x=x, z=z: transform(g, lambda p: V((p.x + x, -(p.z - 0.45), p.y + z))))


def turn_part(b, M, v0, f0, deg):
    """The parts added to b since vertex v0 and face f0 turned round Z by deg (90 or -90): a quarter turn swaps the
    x and y grain materials of what was turned."""
    c, s_ = math.cos(math.radians(deg)), math.sin(math.radians(deg))
    for i in range(v0, len(b.verts)):
        p = b.verts[i]
        b.verts[i] = V((p.x * c - p.y * s_, p.x * s_ + p.y * c, p.z))
    swap = {}
    for kind in ("wood", "planks", "shingle"):
        if kind + "_x" in M and kind + "_y" in M:
            swap[id(M[kind + "_x"])], swap[id(M[kind + "_y"])] = M[kind + "_y"], M[kind + "_x"]
    for k in range(f0, len(b.faces)):
        mat = b.mats[b.fmat[k]]
        if id(mat) in swap:
            new = swap[id(mat)]
            if new not in b.mats:
                b.mats.append(new)
            b.fmat[k] = b.mats.index(new)


FLAME = [(0.0, 0.0), (0.17, 0.06), (0.24, 0.26), (0.16, 0.5), (0.2, 0.72), (0.08, 0.62), (0.02, 1.15), (-0.08, 0.7),
         (-0.19, 0.86), (-0.15, 0.5), (-0.24, 0.28), (-0.17, 0.06)]  # a flame's outline, (across, up) metres


def build_guild_fire(b, M):
    # Built with its ridge along x and its door in the left wall (-x), then turned so the left wall is the front (-y).
    v0, f0 = len(b.verts), len(b.faces)
    W, D, h, z0 = 8.0, 5.5, 2.6, 0.55
    pitch = math.radians(46)
    holes = {"left": [(-0.5, 0.5, z0 - 0.1, z0 + 1.85)], "front": [(-2.2, -1.6, 1.5, 2.1), (1.6, 2.2, 1.5, 2.1)],
             "back": [(-0.3, 0.3, 1.5, 2.1)], "right": [(-0.3, 0.3, 1.5, 2.1)]}
    top = log_walls(b, M, W, D, h, z0=z0, holes=holes, gable=(pitch, h), seed=11)
    door(b, M, "left", W, D, -0.5, 0.5, z0, z0 + 1.85)
    for wall, a in (("front", -1.9), ("front", 1.9), ("back", 0.0), ("right", 0.0)):
        window(b, M, wall, W, D, a, 1.5)
    # The fieldstone plinth under the logs, and two steps up to the door.
    for c, size in (((0, -D / 2, (z0 - SINK) / 2), (W + 0.4, 0.42, z0 + SINK)), ((0, D / 2, (z0 - SINK) / 2), (W + 0.4, 0.42, z0 + SINK)),
                    ((-W / 2, 0, (z0 - SINK) / 2), (0.42, D, z0 + SINK)), ((W / 2, 0, (z0 - SINK) / 2), (0.42, D, z0 + SINK))):
        b.add(box(c, size), M["fieldstone"], "root", "plinth")
    for k, (out, zt) in enumerate(((0.45, 0.36), (0.85, 0.18))):
        b.add(box((-W / 2 - out, 0, (zt - SINK) / 2), (0.4, 1.4 - 0.2 * k, zt + SINK)), M["fieldstone"], "root", "step")
    # The carved posts by the door, each with a red flame on its head.
    for y in (-0.95, 0.95):
        b.add(log((-W / 2 - 0.35, y, -SINK), (-W / 2 - 0.35, y, 2.75), 0.11, n=8), M["wood_z"], "root", "post")
        for zz in (1.2, 1.8, 2.4):
            b.add(tube([((-W / 2 - 0.35, y, zz - 0.04), 0.13, 0.13), ((-W / 2 - 0.35, y, zz + 0.04), 0.13, 0.13)], sub=1, n=8,
                       ref=V((1, 0, 0))), M["paint_red"], "root", "band")
        b.add(extrude(FLAME, (-W / 2 - 0.35, y, 2.75), (0, 1.2, 0), (0, 0, 1.2), 0.08), M["paint_red"], "root", "flame")
    roof_len = W + 2 * EXT + 1.2
    ridge = gable_roof(b, M, roof_len, D / 2 + LOG_R, top, pitch, "shingle", 0.6, 0.6)
    # The sun on the front gable: a red disc, eight rays round it, on the logs of the left wall.
    gx = -W / 2 - LOG_R - 0.04
    zc = top + 1.25
    rim = [(0.42 * math.cos(math.radians(a)), 0.42 * math.sin(math.radians(a))) for a in range(0, 360, 30)]
    b.add(extrude(rim, (gx, 0, zc), (0, 1, 0), (0, 0, 1), 0.04), M["paint_red"], "root", "sun")
    for k in range(8):
        a = math.radians(22.5 + 45 * k)
        d = V((0, math.cos(a), math.sin(a)))
        b.add(slab(V((gx, 0, zc)) + d * 0.66, d * 0.17, V((0.02, 0, 0)), V((0, -math.sin(a), math.cos(a))) * 0.05), M["paint_red"],
              "root", "ray")
    # The smoke louvre on the ridge: a plank box with its own little gable roof.
    lz = ridge - 0.25
    b.add(box((0.8, 0, lz + 0.25), (1.1, 0.9, 0.5)), M["planks_x"], "root", "louvre")
    for y in (-0.46, 0.46):
        b.add(box((0.8, y, lz + 0.28), (0.7, 0.03, 0.22)), M["pane"], "root", "louvre")
    gable_roof(b, M, 1.5, 0.5, lz + 0.5, math.radians(40), "shingle", 0.15, 0.15, heads=False,
               place=lambda g: turn_z(g, 0, (0.8, 0, 0)))
    turn_part(b, M, v0, f0, 90)


VANE = [(0.0, -0.12), (1.1, -0.12), (1.25, -0.3), (1.45, -0.05), (1.25, 0.12), (1.0, 0.32), (0.75, 0.15), (0.55, 0.4),
        (0.35, 0.18), (0.15, 0.3), (0.0, 0.12)]  # the vetrunge's board, (along, up) metres from the pole


def build_guild_air(b, M):
    W = D = 4.6
    h, deck = 5.2, 2.9
    holes = {"front": [(-0.45, 0.45, 0.05, 1.9), (-0.3, 0.3, 3.5, 4.1)], "back": [(-0.3, 0.3, 1.2, 1.8), (-0.3, 0.3, 3.5, 4.1)],
             "left": [(-0.3, 0.3, 3.5, 4.1)], "right": [(-0.3, 0.3, 1.2, 1.8), (-0.3, 0.3, 3.5, 4.1)]}
    top = log_walls(b, M, W, D, h, holes=holes, seed=12)
    door(b, M, "front", W, D, -0.45, 0.45, 0.15, 1.9)
    for wall, z in (("front", 3.5), ("back", 1.2), ("back", 3.5), ("left", 3.5), ("right", 1.2), ("right", 3.5)):
        window(b, M, wall, W, D, 0.0, z)
    sill_stones(b, M, W, D, 12)
    stone(b, M, (0, -D / 2 - 0.55, 0.0), (0.6, 0.35, 0.12), 330, amp=0.06)
    # The gallery: a plank deck round the upper storey on beams through the walls, posts up to the spire's eaves, a rail.
    g = W / 2 + 0.95
    b.add(box((0, -g + 0.47, deck), (2 * g, 0.95, 0.08)), M["planks_x"], "root", "deck")
    b.add(box((0, g - 0.47, deck), (2 * g, 0.95, 0.08)), M["planks_x"], "root", "deck")
    b.add(box((-g + 0.47, 0, deck), (0.95, 2 * g - 1.9, 0.08)), M["planks_y"], "root", "deck")
    b.add(box((g - 0.47, 0, deck), (0.95, 2 * g - 1.9, 0.08)), M["planks_y"], "root", "deck")
    for a in (-1.6, 0.0, 1.6):
        b.add(log((a, -g, deck - 0.12), (a, g, deck - 0.12), 0.08), M["wood_y"], "root", "beam")
        b.add(log((-g, a, deck - 0.12), (g, a, deck - 0.12), 0.08), M["wood_x"], "root", "beam")
    corners = [(-g, -g), (g, -g), (g, g), (-g, g)]
    for x, y in corners:
        b.add(log((x, y, deck - 0.05), (x, y, top + 0.15), 0.08), M["wood_z"], "root", "post")
    for (x0, y0), (x1, y1) in zip(corners, corners[1:] + corners[:1]):
        axis = "x" if y0 == y1 else "y"
        for zz in (deck + 0.5, deck + 0.95):
            b.add(log((x0, y0, zz), (x1, y1, zz), 0.045), M["wood_" + axis], "root", "rail")
        # Chimes hang from the upper rail between the posts: bone and iron tubes on cords.
        for k in range(5):
            t = (k + 1) / 6
            x, y = x0 + (x1 - x0) * t, y0 + (y1 - y0) * t
            ln = 0.25 + 0.12 * ((k * 7) % 3)
            zt = deck + 0.95
            b.add(log((x, y, zt - 0.04), (x, y, zt - 0.12), 0.006, n=4), M["leather"], "root", "cord")
            b.add(tube([((x, y, zt - 0.12), 0.035, 0.035), ((x, y, zt - 0.12 - ln), 0.035, 0.035)], sub=1, n=6, ref=V((1, 0, 0))),
                  M["bone"] if k % 2 == 0 else M["iron"], "root", "chime")
    # The spire: a square one over the gallery, shingled, up to a pole with the vane.
    r0 = (g + 0.45) * math.sqrt(2)
    zs = top + 0.15
    peak = 9.6
    b.add(octagon([(r0, zs), (r0 * 0.95, zs + 0.15), (0.12, peak)], sides=4), M["shingle_wall"], "root", "spire")
    b.add(log((0, 0, peak - 0.3), (0, 0, peak + 1.6), 0.05, n=6), M["wood_z"], "root", "pole")
    b.add(ellipsoid((0, 0, peak + 1.65), (0.09, 0.09, 0.09), n=8, rings=5), M["paint_red"], "root", "knob")
    b.add(extrude(VANE, (0, 0, peak + 1.0), (1.6, 0, 0), (0, 0, 1.6), 0.05), M["paint_blue"], "root", "vane")
    for k, x in enumerate((0.45, 0.95, 1.45)):
        b.add(slab((x, 0, peak + 1.1), (0.06, 0, 0), (0, 0.035, 0), (0, 0, 0.18 + 0.06 * k)), M["paint_red"], "root", "vane")
    # A blue eight-pointed star (two squares crossed) over the door, on the logs.
    yf = -D / 2 - LOG_R - 0.04
    for turn in (0, 45):
        sq = [(0.42 * math.cos(math.radians(turn + 45 + 90 * k)), 0.42 * math.sin(math.radians(turn + 45 + 90 * k))) for k in range(4)]
        b.add(extrude(sq, (0, yf - 0.01 * (turn > 0), 2.45), (1, 0, 0), (0, 0, 1), 0.03), M["paint_blue"], "root", "star")
    b.add(extrude([(0.13 * math.cos(math.radians(a)), 0.13 * math.sin(math.radians(a))) for a in range(0, 360, 45)],
                  (0, yf - 0.03, 2.45), (1, 0, 0), (0, 0, 1), 0.03), M["bone"], "root", "star")


# ---------------------------------------------------------------- the duke's castle (plan duke-castle)


def build_castle_gate(b, M):
    # Two log piers either side of the way, an upper storey of logs across both on beams, its gable roof's ridge
    # along x (along the palisade), the plank leaves standing open inwards against the piers.
    W, D = 6.0, 4.0
    pw, gap, z_up, h = 1.5, 3.0, 3.4, 6.2
    for k, side in enumerate((-1, 1)):
        before = len(b.verts)
        log_walls(b, M, pw, D, z_up, z0=0.1, seed=40 + k, ext=0.15)
        sill_stones(b, M, pw, D, 40 + k)
        b.verts[before:] = [p + V((side * (gap / 2 + pw / 2), 0, 0)) for p in b.verts[before:]]
    # The beams over the way, the storey's floor on them.
    for y in (-D / 2 + 0.25, 0.0, D / 2 - 0.25):
        b.add(log((-W / 2 - 0.2, y, z_up - 0.12), (W / 2 + 0.2, y, z_up - 0.12), 0.15), M["wood_x"], "root", "beam")
    b.add(box((0, 0, z_up - 0.3), (gap, D, 0.06)), M["planks_y"], "root", "ceiling")
    pitch = math.radians(44)
    holes = {"front": [(a - 0.12, a + 0.12, z_up + 0.9, z_up + 1.5) for a in (-1.8, 0.0, 1.8)],
             "back": [(-0.35, 0.35, z_up + 0.2, z_up + 1.7)], "left": [(-0.12, 0.12, z_up + 0.9, z_up + 1.5)],
             "right": [(-0.12, 0.12, z_up + 0.9, z_up + 1.5)]}
    top = log_walls(b, M, W, D, h, z0=z_up, holes=holes, gable=(pitch, h), seed=42)
    for wall, a in (("front", -1.8), ("front", 0.0), ("front", 1.8), ("left", 0.0), ("right", 0.0)):
        frame(b, M, wall, W, D, a - 0.12, a + 0.12, z_up + 0.9, z_up + 1.5, LOG_R, M["wood_z"])
    door(b, M, "back", W, D, -0.35, 0.35, z_up + 0.2, z_up + 1.7)
    gable_roof(b, M, W + 2 * EXT + 1.0, D / 2 + LOG_R, top, pitch, "shingle", 0.6, 0.6)
    # The leaves, swung open inwards (+y) against the piers' inner faces.
    lw, lh = gap / 2 - 0.05, 3.0
    for side in (-1, 1):
        x = side * (gap / 2 - 0.1)
        b.add(box((x, -D / 2 + 0.1 + lw / 2, lh / 2 + 0.05), (0.08, lw, lh)), M["planks_y"], "root", "leaf")
        for zz in (0.5, lh - 0.4):
            b.add(box((x - side * 0.06, -D / 2 + 0.1 + lw / 2, zz), (0.04, lw - 0.1, 0.14)), M["wood_y"], "root", "leaf")


def build_castle_tower(b, M):
    W = D = 3.6
    h = 6.4
    holes = {wall: [(-0.12, 0.12, 4.4, 5.0)] for wall in ("front", "back", "left", "right")}
    holes["front"].append((-0.12, 0.12, 2.0, 2.6))
    holes["back"].append((-0.4, 0.4, 0.05, 1.85))
    top = log_walls(b, M, W, D, h, holes=holes, seed=44)
    for wall in ("front", "back", "left", "right"):
        frame(b, M, wall, W, D, -0.12, 0.12, 4.4, 5.0, LOG_R, M["wood_z"])
    frame(b, M, "front", W, D, -0.12, 0.12, 2.0, 2.6, LOG_R, M["wood_z"])
    door(b, M, "back", W, D, -0.4, 0.4, 0.15, 1.85)
    sill_stones(b, M, W, D, 44)
    # A square shingled roof to a point, a pole on top.
    r0 = (W / 2 + EXT + 0.45) * math.sqrt(2)
    peak = top + 3.1
    b.add(octagon([(r0, top + 0.05), (r0 * 0.96, top + 0.2), (0.1, peak)], sides=4), M["shingle_wall"], "root", "roof")
    b.add(log((0, 0, peak - 0.3), (0, 0, peak + 1.0), 0.05, n=6), M["wood_z"], "root", "pole")
    b.add(ellipsoid((0, 0, peak + 1.05), (0.08, 0.08, 0.08), n=8, rings=5), M["wood_z"], "root", "knob")


def build_duke_hall(b, M):
    W, D = 16.0, 8.0
    log_house(b, M, W, D, 3.2, math.radians(44), "shingle", doors=((0.0, 1.6, 2.1),),
              windows=(("front", -6.0, 1.2), ("front", -3.3, 1.2), ("front", 3.3, 1.2), ("front", 6.0, 1.2),
                       ("back", -5.0, 1.2), ("back", 0.0, 1.2), ("back", 5.0, 1.2), ("left", -1.8, 1.2), ("left", 1.8, 1.2),
                       ("right", -1.8, 1.2), ("right", 1.8, 1.2)), seed=46, ov=(0.8, 0.8, 0.6))
    porch(b, M, D, 3.4, 2.4, 2.5)
    # Two smoke louvres on the ridge, plank boxes with their own little roofs.
    ridge = 3.2 + (D / 2 + LOG_R) * math.tan(math.radians(44))
    for x in (-4.0, 4.0):
        lz = ridge - 0.2
        b.add(box((x, 0, lz + 0.25), (1.1, 0.9, 0.5)), M["planks_x"], "root", "louvre")
        for y in (-0.46, 0.46):
            b.add(box((x, y, lz + 0.28), (0.7, 0.03, 0.22)), M["pane"], "root", "louvre")
        gable_roof(b, M, 1.5, 0.5, lz + 0.5, math.radians(40), "shingle", 0.15, 0.15, heads=False,
                   place=lambda g, x=x: turn_z(g, 0, (x, 0, 0)))
    # The duke's sign over the door, on the logs (our own): a red shield, two white spears crossed on it.
    yf = -D / 2 - LOG_R - 0.04
    zc = 2.85
    shield = [(-0.42, 0.4), (0.42, 0.4), (0.42, -0.05), (0.0, -0.5), (-0.42, -0.05)]
    b.add(extrude(shield, (0, yf, zc), (1, 0, 0), (0, 0, 1), 0.04), M["paint_red"], "root", "sign")
    for side in (-1, 1):
        a = math.radians(side * 32)
        d = V((math.sin(a), 0, math.cos(a)))
        b.add(slab(V((0, yf - 0.03, zc - 0.02)), d * 0.4, V((0, 0.015, 0)), V((math.cos(a), 0, -math.sin(a))) * 0.03), M["bone"], "root",
              "sign")
        tip = V((0, yf - 0.035, zc - 0.02)) + d * 0.4
        b.add(extrude([(0.0, 0.0), (0.06, -0.02), (0.0, 0.16), (-0.06, -0.02)], tip, (math.cos(a), 0, -math.sin(a)), d, 0.02), M["bone"],
              "root", "sign")


def build_chief_hall(b, M):
    W, D = 12.0, 7.0
    log_house(b, M, W, D, 2.9, math.radians(48), "thatch", doors=((0.0, 1.5, 2.0),),
              windows=(("back", -3.0, 1.2), ("back", 3.0, 1.2), ("left", 0.0, 1.2), ("right", 0.0, 1.2)), seed=101, ov=(0.7, 0.7, 0.6))
    porch(b, M, D, 3.0, 2.2, 2.4)
    # The household's round shields, hung on the front logs: a painted board, a rim, an iron boss.
    yf = -D / 2 - LOG_R - 0.03
    for s in (-1, 1):
        for k, (x, col) in enumerate(((2.5, "paint_red"), (3.75, "linen"), (5.0, "paint_blue"))):
            at = (s * x, yf, 1.4)
            b.add(extrude(disc(0.44, 20), at, (1, 0, 0), (0, 0, 1), 0.05), M["wood_x"], "root", "shield")
            b.add(extrude(disc(0.38, 20), (at[0], yf - 0.02, at[2]), (1, 0, 0), (0, 0, 1), 0.05), M[col], "root", "shield")
            b.add(ellipsoid((at[0], yf - 0.05, at[2]), (0.1, 0.07, 0.1), n=10, rings=6), M["iron"], "root", "shield")
    for s in (-1, 1):
        roofed_pole(b, M, s * 3.1, -D / 2 - 2.9, 3.7, 1010 + s, tiers=2)


def plank_door(b, M, y=0.0, hinge=-1):
    """A leaf of rough planks, its face at y, in a frame of round logs; the hinges on the side `hinge` (-1 or 1)."""
    rnd = random.Random(12)
    n, width = 5, 1.24
    pw = width / n
    for k in range(n):
        x = -width / 2 + pw * (k + 0.5)
        top = 2.1 + rnd.uniform(-0.02, 0.02)
        out = rnd.uniform(0.0, 0.014)
        b.add(box((x, y + 0.03 - out, top / 2), (pw - 0.012, 0.06, top)), M["wood_z"], "root", "door")
    b.add(box((0, y + 0.05, 1.05), (width, 0.02, 2.1)), M["pane"], "root", "gap")  # dark between the planks
    for z in (0.42, 1.68):  # the strap hinges
        b.add(box((hinge * 0.1, y - 0.022, z), (1.02, 0.018, 0.065)), M["iron"], "root", "iron")
        b.add(ellipsoid((-hinge * 0.42, y - 0.022, z), (0.05, 0.012, 0.055), n=8, rings=4), M["iron"], "root", "iron")
        for x in (0.52, 0.27, 0.02, -0.23):
            b.add(ellipsoid((hinge * x, y - 0.032, z), (0.016, 0.012, 0.016), n=6, rings=4), M["iron"], "root", "iron")
    hx, hz = -hinge * 0.46, 1.05  # the ring on its plate
    b.add(box((hx, y - 0.02, hz + 0.07), (0.07, 0.02, 0.13)), M["iron"], "root", "iron")
    ring = [((hx + 0.07 * math.sin(a), y - 0.045, hz + 0.07 * math.cos(a)), 0.011, 0.011)
            for a in (2 * math.pi * k / 12 for k in range(12))]
    b.add(tube(ring, sub=1, n=6, ref=V((0, 1, 0)), closed=True), M["iron"], "root", "iron")
    for s in (-1, 1):
        b.add(log((s * 0.75, y + 0.01, -0.4), (s * 0.73, y + 0.01, 2.2), 0.125, n=10), M["wood_z"], "root", "frame")
    b.add(log((-1.0, y, 2.24), (1.04, y, 2.27), 0.145, n=10), M["wood_x"], "root", "frame")


def crag(b, M, centre, radii, seed, cuts=14):
    """An angular rock: a blob filled out towards its box, then cut flat by planes at random; rough all over."""
    rnd = random.Random(seed)
    c, r = V(centre), V(radii)
    planes = []
    for _ in range(cuts):
        n = V((rnd.gauss(0, 1), rnd.gauss(0, 1), rnd.gauss(0, 1))).normalized()
        planes.append((n, rnd.uniform(0.74, 0.92)))
    verts, faces, fuv = ellipsoid((0, 0, 0), (1, 1, 1), n=16, rings=11)
    out = []
    for v in verts:
        d = V(v)
        d = d / (abs(d.x) ** 3 + abs(d.y) ** 3 + abs(d.z) ** 3) ** (1 / 3)
        for n, t in planes:
            over = d.dot(n) - t
            if over > 0:
                d -= n * over
        p = c + V((d.x * r.x, d.y * r.y, d.z * r.z))
        out.append(p + d * 0.05 * noise.noise(p * 3.1 + V((seed, 0, 0))))
    b.add((out, faces, fuv), M["rock"], "root", "rock")


def build_cave_door(b, M):
    plank_door(b, M)
    # The threshold: a flat stone.
    stone(b, M, (0, -0.12, -0.06), (0.75, 0.3, 0.12), 21, amp=0.05)
    # The rock it is set in: a body behind it, boulders up both sides and over the lintel.
    b.add(box((0, 0.2, 0.95), (1.7, 0.24, 2.7)), M["rock"], "root", "rock")
    for k, (c, r) in enumerate([
            ((0, 1.7, 1.15), (1.75, 1.35, 1.8)),
            ((-1.3, 0.42, 0.5), (0.6, 0.66, 1.05)), ((1.34, 0.42, 0.35), (0.64, 0.7, 0.95)),
            ((-1.22, 0.5, 1.85), (0.54, 0.62, 0.8)), ((1.24, 0.48, 1.75), (0.54, 0.6, 0.85)),
            ((-0.55, 0.52, 2.7), (1.05, 0.72, 0.46)), ((0.85, 0.56, 2.66), (0.85, 0.74, 0.42)),
            ((-1.7, -0.12, 0.02), (0.36, 0.32, 0.3)), ((1.62, -0.22, -0.02), (0.28, 0.32, 0.24))]):
        crag(b, M, c, r, 40 + k)


def build_cellar_door(b, M):
    plank_door(b, M, y=-0.1, hinge=1)
    b.add(box((0, -0.02, 1.05), (1.4, 0.06, 2.3)), M["pane"], "root", "gap")


# ---------------------------------------------------------------- the other peoples' (plan peoples-houses)


def sides_only(geo):
    """geo without its level faces: a wall's or a plinth's top and bottom that other parts hide (their texels are free)."""
    verts, faces, fuv = geo
    keep = [k for k, f in enumerate(faces) if abs((verts[f[1]] - verts[f[0]]).cross(verts[f[2]] - verts[f[1]]).normalized().z) < 0.99]
    return verts, [faces[k] for k in keep], [fuv[k] for k in keep]


def raised(b, c, ex, ey, ez, mat, tag):
    """A flat piece on a wall (a beam, a batten, a bar): its foot round c on the wall's face, half ex by half ey, its front
    ez out of it, the edges chamfered. No back: the wall hides it. build() unwraps it pressed flat (b.raised), front and
    edges as one island: a thin edge's own would be under a texel wide."""
    c, ex, ey, ez = V(c), V(ex), V(ey), V(ez)
    k = 0.6 * ez.length
    ix, iy = ex * max(0.3, 1 - k / ex.length), ey * max(0.3, 1 - k / ey.length)
    corners = ((-1, -1), (1, -1), (1, 1), (-1, 1))
    verts = [c + ex * u + ey * v for u, v in corners] + [c + ez + ix * u + iy * v for u, v in corners]
    lu, lv = 2 * ex.length, 2 * ey.length
    square = [(0, 0), (lu, 0), (lu, lv), (0, lv)]
    faces, fuv = [], []
    _face(faces, fuv, verts, [4, 5, 6, 7], square, ez)
    for a in range(4):
        a2 = (a + 1) % 4
        _face(faces, fuv, verts, [a, a2, a2 + 4, a + 4], [square[a], square[a2], square[a2], square[a]],
              ex * (corners[a][0] + corners[a2][0]) + ey * (corners[a][1] + corners[a2][1]))
    b.raised = getattr(b, "raised", []) + [len(b.verts)]
    b.add((verts, faces, fuv), mat, "root", tag)


def carved(b, points, o, eu, ev, thick, mat, tag="carved"):
    """extrude() for a carved outline of many short edges: build() unwraps them as a rim round the face (b.carved)."""
    b.carved = getattr(b, "carved", []) + [(len(b.verts), len(points))]
    b.add(extrude(points, o, eu, ev, thick), mat, "root", tag)


def press_flat(obj, b):
    """Moves the feet of b's raised pieces into the plane of their fronts, and the back outline of its carved ones round
    the front's; returns the vertices' places before."""
    orig = [v.co.copy() for v in obj.data.vertices]
    for v0 in getattr(b, "raised", []):
        ez = sum(orig[v0 + 4:v0 + 8], V()) / 4 - sum(orig[v0:v0 + 4], V()) / 4
        for k in range(v0, v0 + 4):
            obj.data.vertices[k].co = orig[k] + ez
    for v0, n in getattr(b, "carved", []):
        front = orig[v0:v0 + n]
        en = (front[0] - orig[v0 + n]).normalized()  # the outline runs anticlockwise about it
        for k in range(n):
            e0, e1 = (front[k] - front[k - 1]).normalized(), (front[(k + 1) % n] - front[k]).normalized()
            out = (e0.cross(en) + e1.cross(en)).normalized()
            obj.data.vertices[v0 + n + k].co = front[k] + out * 0.02
    return orig


def gable_wall(b, mat, hw, rise, y, z):
    """The triangle under a roof whose ridge runs front to back, its outer face at y (the front one where y < 0), its
    foot at z; without its inner face."""
    out = -1 if y < 0 else 1
    verts, faces, fuv = extrude([(-hw, 0.0), (hw, 0.0), (0.0, rise)], (0, y - out * 0.05, z), (1, 0, 0), (0, 0, 1), 0.1)
    inner = 1 if out < 0 else 0
    b.add((verts, faces[:inner] + faces[inner + 1:], fuv[:inner] + fuv[inner + 1:]), mat, "root", "gable")


def plinth(b, M, c, size):
    """A fieldstone box without its bottom."""
    verts, faces, fuv = box(c, size)
    b.add((verts, faces[:1] + faces[2:], fuv[:1] + fuv[2:]), M["fieldstone"], "root", "plinth")


def ring_frame(inner, outer, o, eu, ev, thick):
    """A flat frame between two outlines of as many points, (u, v) on the plane o + eu u + ev v, `thick` across it
    (centred), without its back (in the wall): a carved window's or an arch's surround."""
    o, eu, ev = V(o), V(eu), V(ev)
    en = eu.cross(ev).normalized()
    n = len(inner)
    verts = [o + eu * u + ev * v + en * (s * thick / 2) for s in (1, -1) for pts in (inner, outer) for u, v in pts]
    faces, fuv = [], []
    for k in range(n):
        k2 = (k + 1) % n
        _face(faces, fuv, verts, [k, k2, n + k2, n + k], [inner[k], inner[k2], outer[k2], outer[k]], en)
        for base, sign in ((0, -1), (n, 1)):  # the inner and the outer edge
            pts = outer if base else inner
            mid = (V((*pts[k], 0)) + V((*pts[k2], 0))) / 2 - V((sum(p[0] for p in pts) / n, sum(p[1] for p in pts) / n, 0))
            _face(faces, fuv, verts, [base + k, base + k2, base + k2 + 2 * n, base + k + 2 * n],
                  [(0, 0), (1, 0), (1, 1), (0, 1)], (eu * mid.x + ev * mid.y) * sign)
    return verts, faces, fuv


def rect_frame(w, h, width, o, eu, ev, thick):
    """A frame `width` wide round a w x h opening whose middle is o."""
    ring = lambda g: [(-w / 2 - g, -h / 2 - g), (w / 2 + g, -h / 2 - g), (w / 2 + g, h / 2 + g), (-w / 2 - g, h / 2 + g)]  # noqa: E731
    return ring_frame(ring(0.0), ring(width), o, eu, ev, thick)


def arch(w, h, rise, grow=0.0, n=5):
    """A pointed arch's outline (u, v), its foot at v 0: w wide, h high, the point `rise` (over w / 2) above its
    shoulders, two arcs meeting in it; `grow` wider all round but at the foot."""
    hw = w / 2
    r = (hw * hw + rise * rise) / (2 * hw)
    cx, rr = hw - r, r + grow  # the right side's arc: its middle, its radius
    end = math.acos(-cx / rr)
    right = [(hw + grow, 0.0)] + [(cx + rr * math.cos(end * k / n), h - rise + rr * math.sin(end * k / n)) for k in range(n)]
    return [(-u, v) for u, v in right[:1]] + right + [(0.0, h - rise + rr * math.sin(end))] + [(-u, v) for u, v in reversed(right[1:])]


def timber(b, M, wall, W, D, p0, p1, width, proud, mat=None):
    """A beam of a timber frame showing in a wall's face from p0 to p1 ((along, z)), `proud` metres out of it."""
    along, out, axis = wall_axes(wall)
    d = along * (p1[0] - p0[0]) + V((0, 0, p1[1] - p0[1]))
    side = d.cross(out).normalized()
    c = wall_point(wall, W, D, (p0[0] + p1[0]) / 2, 0, (p0[1] + p1[1]) / 2)
    grain = axis if abs(d.z) < 0.2 * d.length else "z"
    raised(b, c, d / 2, side * (width / 2), out * proud, mat or M["timber_" + grain], "timber")


def frame_wall(b, M, wall, W, D, z0, z1, cells, mid, window_z, span=None):
    """The timbers of one storey's wall from z0 to z1: a sill and a top beam, a post between the cells and what each cell
    (a0, a1, kind) holds: "" a rail at `mid`, "/" and "\\" a brace across it, "x" a cross under the rail, "w" a window
    window_z = (z0, z1) high between its rails, "wx" with a cross under it, "door" nothing. span: the part of the wall the
    beams run over (default all of it)."""
    along, out, axis = wall_axes(wall)
    L = W if axis == "x" else D
    s0, s1 = span or (-L / 2, L / 2)
    for z in (z0 + 0.1, z1 - 0.1):
        timber(b, M, wall, W, D, (s0, z), (s1, z), 0.2, 0.055)
    lo, hi = z0 + 0.2, z1 - 0.2
    for k, (a0, a1, kind) in enumerate(cells):
        if k:
            timber(b, M, wall, W, D, (a0, lo), (a0, hi), 0.17, 0.07)
        if kind in ("", "/", "\\", "x"):
            timber(b, M, wall, W, D, (a0, mid), (a1, mid), 0.15, 0.045)
        if kind in ("/", "\\"):
            u0, u1 = (a0, a1) if kind == "/" else (a1, a0)
            timber(b, M, wall, W, D, (u0, lo), (u1, hi), 0.15, 0.03)
        low = mid
        if kind[:1] == "w":
            wz0, wz1 = window_z
            low = wz0 - 0.08
            for z in (low, wz1 + 0.08):
                timber(b, M, wall, W, D, (a0, z), (a1, z), 0.16, 0.05)
            m, hw = (a0 + a1) / 2, (a1 - a0) / 2 - 0.08
            c = wall_point(wall, W, D, m, 0.0, (wz0 + wz1) / 2)
            hz = (wz1 - wz0) / 2
            b.add(slab(c, along * hw, out * 0.012, V((0, 0, hz))), M["pane"], "root", "pane")
            casement(b, M, c, along, out, hw, hz)
        if "x" in kind:
            timber(b, M, wall, W, D, (a0, lo), (a1, low), 0.13, 0.038)
            timber(b, M, wall, W, D, (a0, low), (a1, lo), 0.13, 0.024)


def casement(b, M, c, along, out, hw, hz):
    """The pale stiles, mullion and glazing bars of a window hw x hz (half its sizes) round c on a wall's face."""
    for a in (-hw + 0.03, 0.0, hw - 0.03):
        raised(b, c + along * a, V((0, 0, hz)), along * 0.035, out * 0.04, M["trim"], "bar")
    for f in (-0.94, 0.0, 0.94):
        raised(b, c + V((0, 0, hz * f)), along * hw, V((0, 0, 0.028)), out * 0.03, M["trim"], "bar")


def build_timber_frame_house(b, M):
    W, D, jetty = 6.2, 7.6, 0.38
    zp, z1, z2 = 0.35, 2.8, 5.1  # the plinth's top, the upper floor, the eaves
    pitch = math.radians(54)
    plinth(b, M, (0, 0, (zp - SINK) / 2), (W + 0.24, D + 0.24, zp + SINK))
    U = D + 2 * jetty  # the upper storey juts out over the front and the back
    for y in (-1, 1):
        b.add(box((0, y * (U / 2 - 0.22), z1 + 0.02), (W, 0.44, 0.04)), M["timber_x"], "root", "floor")  # the jetty from below
    for depth, lo, hi in ((D, zp, z1), (U, z1, z2)):
        b.add(sides_only(box((0, 0, (lo + hi) / 2), (W, depth, hi - lo))), M["lime"], "root", "wall")
        for x in (-1, 1):
            for y in (-1, 1):
                b.add(box((x * (W / 2 - 0.03), y * (depth / 2 - 0.03), (lo + hi) / 2), (0.24, 0.24, hi - lo)), M["timber_z"], "root",
                      "post")
    e = W / 2
    low, up = (1.35, 2.3), (3.75, 4.6)  # the windows of the two storeys
    frame_wall(b, M, "front", W, D, zp, z1, [(-e, -1.95, "\\"), (-1.95, -0.62, "wx"), (-0.62, 0.62, "door"), (0.62, 1.95, "wx"),
                                             (1.95, e, "/")], 1.5, low)
    frame_wall(b, M, "front", W, U, z1, z2, [(-e, -2.1, "\\"), (-2.1, -1.05, "x"), (-1.05, 0, "wx"), (0, 1.05, "wx"), (1.05, 2.1, "x"),
                                             (2.1, e, "/")], 3.95, up)
    frame_wall(b, M, "back", W, D, zp, z1, [(-e, -1.9, "\\"), (-1.9, -0.6, ""), (-0.6, 0.6, "w"), (0.6, 1.9, ""), (1.9, e, "/")], 1.5, low)
    frame_wall(b, M, "back", W, U, z1, z2, [(-e, -2.1, "\\"), (-2.1, -1.05, "x"), (-1.05, 0, "w"), (0, 1.05, "w"), (1.05, 2.1, "x"),
                                            (2.1, e, "/")], 3.95, up)
    for wall in ("left", "right"):
        h = D / 2
        frame_wall(b, M, wall, W, D, zp, z1, [(-h, -2.5, "\\"), (-2.5, -1.3, "w"), (-1.3, 0, ""), (0, 1.3, ""), (1.3, 2.5, "w"),
                                              (2.5, h, "/")], 1.5, low)
        h = U / 2
        frame_wall(b, M, wall, W, U, z1, z2, [(-h, -2.8, "\\"), (-2.8, -1.5, "x"), (-1.5, -0.4, "w"), (-0.4, 0.4, ""), (0.4, 1.5, "w"),
                                              (1.5, 2.8, "x"), (2.8, h, "/")], 3.95, up)
    # Under the jetty the floor's joists, their ends showing, and a bracket at each corner.
    for y in (-1, 1):
        for k in range(9):
            x = (W / 2 - 0.08) * (k - 4) / 4
            b.add(box((x, y * (U / 2 - 0.35), z1 - 0.09), (0.15, 0.88, 0.17)), M["timber_y"], "root", "joist")
        for x in (-W / 2 + 0.06, W / 2 - 0.06):
            b.add(slab((x, y * (D / 2 + 0.16), z1 - 0.47), (0.07, 0, 0), V((0, y * 0.17, 0.3)), V((0, y * 0.055, -0.031))), M["timber_z"],
                  "root", "bracket")
    # The door: planks on strap hinges, a stone step.
    yf = -D / 2
    b.add(box((0, yf, 1.42), (1.08, 0.08, 1.94)), M["tarred_planks_x"], "root", "door")
    for z in (0.8, 2.0):
        raised(b, (0.06, yf - 0.04, z), (0.45, 0, 0), (0, 0, 0.04), (0, -0.025, 0), M["iron"], "iron")
    b.add(box((-0.38, yf - 0.06, 1.35), (0.05, 0.05, 0.2)), M["iron"], "root", "iron")
    timber(b, M, "front", W, D, (-0.62, 2.47), (0.62, 2.47), 0.16, 0.06)
    b.add(box((0, yf - 0.4, (0.18 - SINK) / 2), (1.5, 0.6, 0.18 + SINK)), M["fieldstone"], "root", "step")
    # Sill boards under the upper front windows.
    for x in (-0.525, 0.525):
        b.add(box((x, -U / 2 - 0.12, up[0] - 0.02), (0.9, 0.2, 0.06)), M["timber_x"], "root", "sill")
    # The gables: plastered, rafters, two collar beams, posts and struts, a window under the ridge.
    rise = e * math.tan(pitch)
    at = lambda z: e - (z - z2) / math.tan(pitch)  # noqa: E731  half the gable's width at height z
    for wall, y in (("front", -U / 2), ("back", U / 2)):
        gable_wall(b, M["lime"], e, rise, y, z2)
        c1, c2 = z2 + 1.55, z2 + 2.85
        for s in (-1, 1):
            n = V((math.sin(pitch), math.cos(pitch))) * 0.1  # the rafter, its upper edge on the gable's
            timber(b, M, wall, W, U, (s * (e - n.x), z2 - n.y), (0.0, z2 + rise - 0.17), 0.2, 0.06)
            timber(b, M, wall, W, U, (s * 0.55, z2), (s * 0.55, c1), 0.16, 0.07)
            timber(b, M, wall, W, U, (s * 0.63, z2 + 0.05), (s * (at(c1) - 0.1), c1), 0.14, 0.03)
            timber(b, M, wall, W, U, (s * 1.62, z2), (s * 1.62, z2 + 1.55), 0.15, 0.045)
        timber(b, M, wall, W, U, (-at(z2 + 0.08), z2 + 0.08), (at(z2 + 0.08), z2 + 0.08), 0.18, 0.052)
        timber(b, M, wall, W, U, (-at(c1) + 0.05, c1), (at(c1) - 0.05, c1), 0.17, 0.05)
        timber(b, M, wall, W, U, (-at(c2) + 0.05, c2), (at(c2) - 0.05, c2), 0.15, 0.05)
        timber(b, M, wall, W, U, (0, c1), (0, z2 + rise - 0.3), 0.16, 0.07)
        c = wall_point(wall, W, U, 0, 0.0, z2 + 0.85)
        along, out, _ = wall_axes(wall)
        b.add(slab(c, along * 0.47, out * 0.012, V((0, 0, 0.5))), M["pane"], "root", "pane")
        casement(b, M, c, along, out, 0.47, 0.5)
        timber(b, M, wall, W, U, (-0.55, z2 + 0.28), (0.55, z2 + 0.28), 0.14, 0.05)
    # The roof of red clay tiles, ridge front to back; dark boards up the gable edges.
    RM = {**M, "shingle_y": M["roof_tile"], "wood_y": M["ridge_tile"]}
    length = U + 0.8
    gable_roof(b, RM, length, e, z2, pitch, "shingle", 0.45, 0.45, heads=False, mat_axis="y", place=lambda g: turn_z(g, 90))
    for y in (-1, 1):
        for s in (-1, 1):
            barge(b, M["timber_z"], s, y * (length / 2 + 0.03), z2 + rise, pitch, (e + 0.45) / math.cos(pitch), 0.14, -0.14)
    # The chimney, a stone cap on it.
    cx, cy, ct = 1.0, 1.6, z2 + rise + 0.75
    b.add(box((cx, cy, ct - 1.4), (0.72, 0.72, 2.8)), M["fieldstone"], "root", "chimney")
    b.add(box((cx, cy, ct + 0.05), (0.9, 0.9, 0.12)), M["rock"], "root", "chimney")
    b.add(box((cx, cy, ct + 0.13), (0.5, 0.5, 0.06)), M["pane"], "root", "chimney")


def barge(b, mat, side, y, z_r, pitch, ls, v1, v0, tooth=0.0, step=0.24, thick=0.05):
    """A board along a gable's edge at y, from the ridge (its underside at z_r) ls metres down the slope to `side` (-1:
    -x), from v0 to v1 across it; the two sides' boards meet in a plumb joint. tooth: its lower edge carved in rounds
    that deep, `step` apart."""
    tp, cp, sp = math.tan(pitch), math.cos(pitch), math.sin(pitch)
    pts = [(-v1 * tp, v1), (-v0 * tp, v0)]
    if tooth:
        n = round((ls + v0 * tp) / step)
        w = (ls + v0 * tp) / n
        for k in range(n):
            u0 = -v0 * tp + w * k
            pts += [(u0 + w * f, v0 - tooth * d) for f, d in ((0.12, 0.55), (0.3, 0.92), (0.5, 1.0), (0.7, 0.92), (0.88, 0.55), (1.0, 0.0))]
    else:
        pts.append((ls, v0))
    pts.append((ls, v1))
    carved(b, pts, (0, y, z_r), (side * cp, 0, -sp), (side * sp, 0, cp), thick, mat, "board")


# Outlines of the carved boards round an izba's window (nalichnik), (across, up) for a window 1 wide: the crown over it
# and the apron under it; the horse at the end of the ridge log (forward, up) metres.
CROWN = [(-0.86, 0.0), (0.86, 0.0), (0.92, 0.16), (0.7, 0.2), (0.62, 0.34), (0.4, 0.38), (0.26, 0.56), (0.0, 0.74), (-0.26, 0.56),
         (-0.4, 0.38), (-0.62, 0.34), (-0.7, 0.2), (-0.92, 0.16)]
APRON = [(0.8, 0.0), (-0.8, 0.0), (-0.78, -0.16), (-0.62, -0.26), (-0.46, -0.16), (-0.3, -0.3), (-0.14, -0.2), (0.0, -0.4), (0.14, -0.2),
         (0.3, -0.3), (0.46, -0.16), (0.62, -0.26), (0.78, -0.16)]
RIDGE_HORSE = [(-0.6, -0.16), (0.38, -0.16), (0.52, 0.04), (0.55, 0.3), (0.62, 0.44), (0.84, 0.34), (0.95, 0.4), (0.94, 0.54),
               (0.72, 0.74), (0.62, 0.94), (0.52, 0.8), (0.3, 0.72), (0.12, 0.42), (-0.12, 0.2), (-0.6, 0.15)]


def carved_window(b, M, wall, W, D, a, z0, w, h, shutters=True):
    """An izba's window: a pane, a pale carved surround (nalichnik: a crown, an apron), blue shutters open beside it."""
    along, out, axis = wall_axes(wall)
    z1, up = z0 + h, V((0, 0, 1))
    c = wall_point(wall, W, D, a, 0.02, (z0 + z1) / 2)
    b.add(slab(c, along * (w / 2), out * 0.03, up * (h / 2)), M["pane"], "root", "pane")
    b.add(rect_frame(w, h, 0.11, wall_point(wall, W, D, a, 0, (z0 + z1) / 2), along, up, 0.36), M["carved"], "root", "frame")
    raised(b, c + out * 0.03, up * (h / 2), along * 0.032, out * 0.03, M["carved"], "bar")
    raised(b, c + out * 0.03 + up * (h * 0.14), along * (w / 2), up * 0.032, out * 0.022, M["carved"], "bar")
    k = w
    carved(b, [(u * k, v * k) for u, v in CROWN], wall_point(wall, W, D, a, 0.18, z1 + 0.09), along, up, 0.07, M["carved"])
    carved(b, [(u * k, v * k) for u, v in APRON], wall_point(wall, W, D, a, 0.17, z0 - 0.06), along, up, 0.06, M["carved"])
    disc = [(0.12 * math.cos(math.radians(t)), 0.12 * math.sin(math.radians(t))) for t in range(0, 360, 36)]
    carved(b, disc, wall_point(wall, W, D, a, 0.22, z1 + 0.09 + 0.3 * k), along, up, 0.03, M["paint_red"])
    if not shutters:
        return
    for s in (-1, 1):
        c = wall_point(wall, W, D, a + s * (w / 2 + 0.13 + w / 4), 0.16, (z0 + z1) / 2)
        b.add(slab(c, along * (w / 4), out * 0.025, up * (h / 2 + 0.04)), M["paint_blue"], "root", "shutter")
        for dz in (-h / 4, h / 4):
            carved(b, [(0, -0.15), (0.06, 0), (0, 0.15), (-0.06, 0)], c + out * 0.03 + up * dz, along, up, 0.02, M["carved"], "shutter")


def build_izba(b, M, L=7.4, wins=None, shutters=("left", "front", "back", "right")):
    """L: its depth; wins: other windows, (wall, along, foot) before the quarter turn (left: the front); shutters: whose have some."""
    # Built with its ridge along x and its door in the left wall (-x), then turned so the left wall is the front (-y).
    v0, f0 = len(b.verts), len(b.faces)
    H = {**M, **{"wood_" + a: M["honey_" + a] for a in "xyz"}}
    F, h, floor = 6.2, 3.3, 0.6  # its front, the walls' height, the raised floor
    pitch = math.radians(43)
    ww, wh = 0.62, 0.85
    wins = wins or [("left", -2.05, 1.55), ("left", 2.05, 1.55), ("front", -2.1, 1.55), ("front", 0.2, 1.55), ("back", -0.2, 1.55),
            ("back", 2.1, 1.55), ("right", 0.0, 1.55)]
    holes = {"left": [(-0.56, 0.56, floor, floor + 1.85)]}  # cut wider than the frames' insides; the gable's logs run whole behind the attic window
    for wall, a, z in wins:
        holes.setdefault(wall, []).append((a - ww / 2 - 0.06, a + ww / 2 + 0.06, z, z + wh))
    top = log_walls(b, H, L, F, h, z0=0.12, holes=holes, gable=(pitch, h), seed=51)
    door(b, {**H, "planks_y": M["tarred_planks_y"]}, "left", L, F, -0.5, 0.5, floor, floor + 1.85)
    b.add(rect_frame(0.97, 1.81, 0.16, wall_point("left", L, F, 0, 0, floor + 0.925), wall_axes("left")[0], V((0, 0, 1)), 0.42), M["carved"],
          "root", "frame")
    for wall, a, z in wins:
        carved_window(b, M, wall, L, F, a, z, ww, wh, shutters=wall in shutters)
    sill_stones(b, M, L, F, 52)
    b.add(sides_only(box((0, 0, 0.3), (L, F, 0.4))), M["pane"], "root", "dark")  # no light through under the floor
    turn_part(b, H, v0, f0, 90)

    up = V((0, 0, 1))
    front = -L / 2
    # The attic window on the gable's logs.
    c = V((0, front - 0.17, 4.35))
    b.add(slab(c, (0.2, 0, 0), up * 0.25, (0, -0.02, 0)), M["pane"], "root", "pane")
    b.add(rect_frame(0.4, 0.5, 0.11, c, (1, 0, 0), up, 0.1), M["carved"], "root")
    carved(b, [(u * 0.4, v * 0.4) for u, v in CROWN], c + V((0, -0.02, 0.35)), (1, 0, 0), up, 0.07, M["carved"])
    carved(b, [(u * 0.4, v * 0.4) for u, v in APRON], c + V((0, -0.02, -0.35)), (1, 0, 0), up, 0.07, M["carved"])
    # The roof of long boards down the slope, carved boards up the gables, the "towel" hanging from their joint, the
    # heavy ridge log with a horse's head out over the front.
    RM = {**H, "shingle_y": M["roof_board"]}
    half = F / 2 + LOG_R
    length = L + 2 * EXT + 1.3
    gable_roof(b, RM, length, half, top, pitch, "shingle", 0.65, 0.65, heads=False, mat_axis="y", place=lambda g: turn_z(g, 90))
    z_r = top + half * math.tan(pitch)
    for y in (-1, 1):
        for s in (-1, 1):
            barge(b, M["carved"], s, y * (length / 2 + 0.03), z_r, pitch, (half + 0.65) / math.cos(pitch), 0.15, -0.12, tooth=0.13, step=0.28)
    towel = [(-0.17, 0.1), (0.17, 0.1), (0.17, -0.5), (0.24, -0.62), (0.17, -0.74), (0.1, -0.78), (0.0, -1.0), (-0.1, -0.78), (-0.17, -0.74),
             (-0.24, -0.62), (-0.17, -0.5)]
    for y in (-1, 1):
        carved(b, towel, (0, y * (length / 2 + 0.08), z_r - 0.05), (1, 0, 0), up, 0.05, M["carved"])
    sun = [(0.13 * math.cos(math.radians(t)), 0.13 * math.sin(math.radians(t))) for t in range(0, 360, 30)]
    for dz, r in ((-0.22, 1.0), (-0.62, 0.8)):
        carved(b, [(u * r, v * r) for u, v in sun], (0, -length / 2 - 0.115, z_r + dz), (1, 0, 0), up, 0.03, M["paint_red"])
    zl = z_r + 0.2
    b.add(log((0, -length / 2 - 0.25, zl), (0, length / 2 + 0.15, zl), 0.17, n=10), M["honey_y"], "root", "ridge")
    carved(b, RIDGE_HORSE, (0, -length / 2 - 0.25, zl), (0, -1, 0), up, 0.16, M["honey_z"], "horse")
    # The porch: its floor two steps up, turned posts, rails, its own carved gable.
    y0, pd, pw = front - LOG_R, 1.5, 2.3
    y1 = y0 - pd
    b.add(box((0, (y0 + y1) / 2 + 0.05, (floor - SINK) / 2), (pw, pd + 0.1, floor + SINK)), M["planks_y"], "root", "deck")
    b.add(box((0, y1 - 0.2, (0.3 - SINK) / 2), (1.5, 0.4, 0.3 + SINK)), M["planks_y"], "root", "step")
    ph = 2.65
    xp = pw / 2 - 0.12
    for x in (-xp, xp):
        yp = y1 + 0.14
        keys = [(floor, 0.1), (0.95, 0.1), (1.05, 0.065), (1.2, 0.13), (1.42, 0.14), (1.6, 0.07), (1.68, 0.115), (1.78, 0.07), (2.05, 0.12), (2.3, 0.1),
                (ph, 0.1)]
        b.add(tube([((x, yp, z), r, r) for z, r in keys], sub=1, n=8, ref=V((1, 0, 0))), M["honey_z"], "root", "post")
        b.add(log((x, y0 + 0.05, ph), (x, y1 - 0.05, ph), 0.09), M["honey_y"], "root", "beam")
        for z in (0.8, 1.35):
            b.add(box((x, (y0 + y1) / 2, z), (0.07, pd - 0.1, 0.08)), M["honey_y"], "root", "rail")
        for k in range(4):
            b.add(box((x, y0 - 0.22 - 0.3 * k, 1.07), (0.04, 0.12, 0.5)), M["carved"], "root", "rail")
    b.add(log((-pw / 2, y1 + 0.14, ph), (pw / 2, y1 + 0.14, ph), 0.09), M["honey_x"], "root", "beam")
    plen = pd + 0.75
    pp, ph2 = math.radians(42), pw / 2
    gable_roof(b, RM, plen, ph2, ph + 0.08, pp, "shingle", 0.3, 0.3, heads=False, mat_axis="y",
               place=lambda g: turn_z(g, 90, (0, y0 - plen / 2 + 0.35, 0)))
    py = y0 - plen + 0.35
    pz = ph + 0.08 + ph2 * math.tan(pp)
    carved(b, [(-ph2, 0), (ph2, 0), (0, pz - ph - 0.08)], (0, y1 + 0.14, ph + 0.08), (1, 0, 0), up, 0.06, M["paint_blue"], "gable")
    carved(b, [(u * 1.5, v * 1.5) for u, v in sun], (0, y1 + 0.09, ph + 0.42), (1, 0, 0), up, 0.05, M["carved"])
    for s in (-1, 1):
        barge(b, M["carved"], s, py - 0.03, pz, pp, (ph2 + 0.3) / math.cos(pp), 0.13, -0.08, tooth=0.09, step=0.18)


def cross(b, M, base, h, r=0.045):
    """A Latin cross h metres high standing on `base`, facing the front and the back."""
    c = V(base)
    b.add(box(c + V((0, 0, h / 2)), (2 * r, 2 * r, h)), M["iron"], "root", "cross")
    b.add(box(c + V((0, 0, h * 0.68)), (h * 0.62, 1.7 * r, 2 * r)), M["iron"], "root", "cross")


def plank_walls(b, M, x0, x1, y0, y1, z0, z1, sides="xXyY", every=0.42):
    """A room clad in upright tarred planks, battens over their seams, between corner posts, a sill and a top beam; its
    battens on `sides` (x: the wall at x0, X: at x1, y: y0, Y: y1)."""
    cx, cy, h = (x0 + x1) / 2, (y0 + y1) / 2, z1 - z0
    verts, faces, fuv = sides_only(box((cx, cy, (z0 + z1) / 2), (x1 - x0, y1 - y0, h)))
    for mat, normal in (("tarred_planks_x", 1), ("tarred_planks_y", 0)):  # the seams of the planks along each wall
        pick = [k for k, f in enumerate(faces) if abs((verts[f[1]] - verts[f[0]]).cross(verts[f[2]] - verts[f[1]]).normalized()[normal]) > 0.9]
        b.add((verts, [faces[k] for k in pick], [fuv[k] for k in pick]), M[mat], "root", "wall")
    for x in (x0, x1):
        for y in (y0, y1):
            b.add(sides_only(box((x, y, (z0 + z1) / 2), (0.24, 0.24, h))), M["tarred_z"], "root", "post")
    for side in sides:
        lo, hi = (y0, y1) if side in "xX" else (x0, x1)
        n = round((hi - lo) / every)
        o, along, out = {"x": (V((x0, cy, 0)), V((0, 1, 0)), V((-1, 0, 0))), "X": (V((x1, cy, 0)), V((0, 1, 0)), V((1, 0, 0))),
                         "y": (V((cx, y0, 0)), V((1, 0, 0)), V((0, -1, 0))), "Y": (V((cx, y1, 0)), V((1, 0, 0)), V((0, 1, 0)))}[side]
        for k in range(1, n):
            c = o + along * ((hi - lo) * (k / n - 0.5)) + V((0, 0, (z0 + z1) / 2))
            raised(b, c, V((0, 0, h / 2)), along * 0.045, out * 0.035, M["tarred_z"], "batten")
        for z in (z0 + 0.09, z1 - 0.09):
            raised(b, o + V((0, 0, z)), along * ((hi - lo) / 2), V((0, 0, 0.1)), out * 0.075, M["tarred_y" if side in "xX" else "tarred_x"], "beam")


def arch_window(b, M, o, along, w, h, rise, slats=0):
    """A pointed window (or a belfry's sound hole with `slats`) on a wall at o (the middle of its foot): a dark pane, a
    pale surround, a sill."""
    up, along = V((0, 0, 1)), V(along)
    out = along.cross(up)
    o = V(o)
    b.add(extrude(arch(w, h, rise), o + out * 0.04, along, up, 0.06), M["pane"], "root", "pane")
    b.add(ring_frame(arch(w, h, rise), arch(w, h, rise, 0.11), o + out * 0.06, along, up, 0.14), M["trim"], "root", "frame")
    b.add(slab(o + out * 0.08 - up * 0.04, along * (w / 2 + 0.18), out * 0.1, up * 0.045), M["trim"], "root", "frame")
    if slats:
        for k in range(slats):
            z = (h - rise * 0.7) * (k + 0.5) / slats
            raised(b, o + out * 0.07 + up * z, along * (w / 2), up * 0.07, out * 0.06, M["tarred_x"], "slat")
    else:
        raised(b, o + out * 0.07 + up * (h * 0.47), up * (h * 0.47), along * 0.03, out * 0.03, M["trim"], "bar")
        for f in (0.3, 0.6):
            raised(b, o + out * 0.07 + up * (h * f), along * (w / 2), up * 0.028, out * 0.022, M["trim"], "bar")


def build_wooden_church(b, M):
    # The bell tower at the front (the door in it), the nave behind, the chancel at the back; the middle of all at y 0.
    yt0, yt1, yn1, yc1 = -7.5, -4.0, 4.7, 7.5
    T, N, C = 1.75, 3.4, 2.2  # half their widths
    zp, zt, zn, zc = 0.4, 9.4, 4.0, 3.3  # the plinth, the walls' tops
    for hw, y0, y1 in ((T, yt0, yt1), (N, yt1, yn1), (C, yn1, yc1)):
        plinth(b, M, (0, (y0 + y1) / 2, (zp - SINK) / 2), (2 * hw + 0.3, y1 - y0 + 0.3, zp + SINK))
    plank_walls(b, M, -T, T, yt0, yt1, zp, zt)
    plank_walls(b, M, -N, N, yt1, yn1, zp, zn)
    plank_walls(b, M, -C, C, yn1, yc1, zp, zc, sides="xXY")
    # The steep shingled roofs of the nave and the chancel, their gables boarded.
    RM = {**M, "shingle_y": M["shingle_wall"], "wood_y": M["tarred_y"]}
    for hw, y0, y1, z, deg, o0, o1 in ((N, yt1, yn1, zn, 55, 0.35, 0.35), (C, yn1, yc1, zc, 53, 0.0, 0.35)):
        pitch = math.radians(deg)
        half = hw + 0.05
        rise = half * math.tan(pitch)
        r0, r1 = y0 - o0, y1 + o1
        gable_roof(b, RM, r1 - r0, half, z, pitch, "shingle", 0.45, 0.45, heads=False, mat_axis="y",
                   place=lambda g, m=(r0 + r1) / 2: turn_z(g, 90, (0, m, 0)))
        for y, edge in ((y0, r0 - 0.03), (y1, r1 + 0.03)):
            if y0 == yn1 and y < 5:
                continue  # the chancel's inner end, in the nave's wall
            gable_wall(b, M["tarred_planks_x"], half, rise, y, z)
            for s in (-1, 1):
                barge(b, M["tarred_z"], s, edge, z + rise, pitch, (half + 0.45) / math.cos(pitch), 0.13, -0.16)
        cross(b, M, (0, r1 - 0.2, z + rise + 0.2), 1.0)
    # The tower: string courses, sound holes on four sides, a flared spire, the cross.
    for z in (4.2, 7.0):
        b.add(box((0, (yt0 + yt1) / 2, z), (2 * T + 0.2, yt1 - yt0 + 0.2, 0.2)), M["tarred_x"], "root", "beam")
    ym = (yt0 + yt1) / 2
    for o, along in (((0, yt0, 7.45), (1, 0, 0)), ((0, yt1, 7.45), (-1, 0, 0)), ((-T, ym, 7.45), (0, -1, 0)), ((T, ym, 7.45), (0, 1, 0))):
        for a in (-0.62, 0.62):
            arch_window(b, M, V(o) + V(along) * a, along, 0.7, 1.5, 0.6, slats=5)
    arch_window(b, M, (0, yt0, 4.85), (1, 0, 0), 0.6, 1.4, 0.5)
    q = math.sqrt(2)
    spire = [((T + 0.45) * q, zt - 0.08), ((T + 0.42) * q, zt + 0.08), ((T - 0.35) * q, zt + 1.3), (0.09, zt + 6.0)]
    b.add(transform(octagon(spire, sides=4), lambda p: p + V((0, ym, 0))), M["shingle_wall"], "root", "roof")
    b.add(ellipsoid((0, ym, zt + 6.05), (0.15, 0.15, 0.15), n=10, rings=6), M["iron"], "root", "knob")
    cross(b, M, (0, ym, zt + 6.1), 1.35, 0.055)
    # The door in the tower's front: two leaves under a pointed arch, strap hinges, stone steps.
    dw, dh = 1.5, 2.75
    o = V((0, yt0, zp))
    b.add(extrude(arch(dw, dh, 1.2), o + V((0, -0.05, 0)), (1, 0, 0), (0, 0, 1), 0.1), M["planks_x"], "root", "door")
    b.add(ring_frame(arch(dw, dh, 1.2), arch(dw, dh, 1.2, 0.17), o + V((0, -0.07, 0)), (1, 0, 0), (0, 0, 1), 0.22), M["trim"], "root", "frame")
    b.add(box(o + V((0, -0.105, 1.15)), (0.05, 0.03, 2.3)), M["pane"], "root", "door")
    for x in (-1, 1):
        for z in (0.45, 1.5):
            raised(b, o + V((x * 0.42, -0.1, z)), (0.28, 0, 0), (0, 0, 0.045), (0, -0.025, 0), M["iron"], "iron")
        b.add(box(o + V((x * 0.12, -0.12, 1.05)), (0.05, 0.05, 0.18)), M["iron"], "root", "iron")
    for k, (d, z) in enumerate(((0.8, 0.2), (0.4, 0.38))):
        b.add(box((0, yt0 - 0.15 - d / 2, (z - SINK) / 2), (2.4 - 0.4 * k, d, z + SINK)), M["fieldstone"], "root", "step")
    # The nave's and the chancel's windows.
    for x, along in ((-N, (0, -1, 0)), (N, (0, 1, 0))):
        for y in (-2.35, 0.35, 3.05):
            arch_window(b, M, (x, y, 1.6), along, 0.75, 1.85, 0.65)
    for x, along in ((-C, (0, -1, 0)), (C, (0, 1, 0))):
        arch_window(b, M, (x, 6.1, 1.5), along, 0.6, 1.4, 0.5)
    arch_window(b, M, (0, yc1, 1.6), (-1, 0, 0), 0.7, 1.7, 0.6)


# ---------------------------------------------------------------- the guilds of water, earth, body, spirit and mind (plan guild-houses)


def sheet(at, nu, nv, thick=0.03):
    """A cloth: at(u, v) (0..1 each) its middle, `thick` through, thinning out to a sharp edge all round (a rim of its
    own would be under a texel wide)."""
    e = 1e-3
    verts, front, back, nrm = [], {}, {}, {}
    for i in range(nu + 1):
        for j in range(nv + 1):
            u, v = i / nu, j / nv
            du = V(at(u + e, v)) - V(at(u - e, v))
            dv = V(at(u, v + e)) - V(at(u, v - e))
            p, k = V(at(u, v)), du.cross(dv).normalized()
            nrm[i, j] = k
            front[i, j] = back[i, j] = len(verts)
            if i in (0, nu) or j in (0, nv):
                verts.append(p)
            else:
                back[i, j] += 1
                verts += [p + k * (thick / 2), p - k * (thick / 2)]
    faces, fuv = [], []
    for i in range(nu):
        for j in range(nv):
            q = [(i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)]
            for side, sign in ((front, 1), (back, -1)):
                _face(faces, fuv, verts, [side[c] for c in q], q, sum((nrm[c] for c in q), V()) * sign)
    return verts, faces, fuv


def disc(r, n=20, cx=0.0, cy=0.0):
    return [(cx + r * math.cos(2 * math.pi * k / n), cy + r * math.sin(2 * math.pi * k / n)) for k in range(n)]


def stroke(points, w):
    """The outline of a line w wide through points (u, v)."""
    left, right = [], []
    for k, p in enumerate(points):
        a, c = V((*points[max(0, k - 1)], 0)), V((*points[min(len(points) - 1, k + 1)], 0))
        d = (c - a).normalized()
        left.append((p[0] - d.y * w / 2, p[1] + d.x * w / 2))
        right.append((p[0] + d.y * w / 2, p[1] - d.x * w / 2))
    return left + right[::-1]


def wave_line(x0, x1, y, amp, length, n=12):
    return [(x0 + (x1 - x0) * k / n, y + amp * math.sin(2 * math.pi * (x1 - x0) * k / n / length)) for k in range(n + 1)]


def school_sign(b, M, school, o, size, mat, back=None, thick=0.05):
    """A school's own sign, as on the spellbook's bookmark (tools/textures/spells.py `school_sign`), carved on a front:
    round o, `size` across, facing -y; `back`: the material of a round board behind it."""
    o = V(o)
    ex, ez = V((size, 0, 0)), V((0, 0, size))
    if back:
        carved(b, disc(0.66, 24), o + V((0, 0.03, 0)), ex, ez, 0.06, back, "sign")
        b.add(ring_frame(disc(0.64, 24), disc(0.72, 24), o, ex, ez, 0.12), mat, "root", "sign")
    c = o - V((0, 0.03, 0))
    put = lambda pts: carved(b, [(u - 0.5, 0.5 - v) for u, v in pts], c, ex, ez, thick, mat, "sign")  # noqa: E731
    if school == "water":  # a drop over waves
        put([(0.5, 0.0), (0.6, 0.18), (0.69, 0.36), (0.68, 0.5), (0.6, 0.59), (0.5, 0.62), (0.4, 0.59), (0.32, 0.5), (0.31, 0.36), (0.4, 0.18)])
        for v in (0.76, 0.93):
            put(stroke(wave_line(0.06, 0.94, v, 0.045, 0.44), 0.075))
    elif school == "earth":  # two peaks, a stone under them
        put([(0.02, 0.85), (0.35, 0.12), (0.53, 0.5), (0.68, 0.28), (0.98, 0.85), (0.72, 0.85), (0.6, 0.68), (0.42, 0.68), (0.3, 0.85)])
        put([(0.38, 0.85), (0.45, 0.75), (0.57, 0.75), (0.64, 0.85), (0.6, 0.93), (0.42, 0.93)])
    elif school == "body":  # a figure, arms and legs spread
        put(disc(0.105, 14, 0.5, 0.12))
        put([(0.02, 0.06), (0.1, 0.04), (0.2, 0.2), (0.42, 0.27), (0.58, 0.27), (0.8, 0.2), (0.9, 0.04), (0.98, 0.06), (0.88, 0.28), (0.62, 0.42), (0.6, 0.6), (0.84, 0.95), (0.73, 0.98),
             (0.5, 0.68), (0.27, 0.98), (0.16, 0.95), (0.4, 0.6), (0.38, 0.42), (0.12, 0.28)])
    elif school == "spirit":  # a sun of long and short rays
        put(disc(0.2, 20, 0.5, 0.5))
        for k in range(16):
            a = k * math.pi / 8
            r1 = 0.5 if k % 2 == 0 else 0.37
            d, s = (math.cos(a), math.sin(a)), (-math.sin(a), math.cos(a))
            put([(0.5 + d[0] * 0.24 - s[0] * 0.032, 0.5 + d[1] * 0.24 - s[1] * 0.032), (0.5 + d[0] * 0.24 + s[0] * 0.032, 0.5 + d[1] * 0.24 + s[1] * 0.032),
                 (0.5 + d[0] * r1, 0.5 + d[1] * r1)])
    else:  # mind: a head in profile, its eye
        put([(0.34, 1.0), (0.34, 0.78), (0.2, 0.62), (0.14, 0.42), (0.2, 0.2), (0.36, 0.06), (0.56, 0.03), (0.73, 0.1), (0.81, 0.24), (0.82, 0.38),
             (0.92, 0.53), (0.83, 0.57), (0.85, 0.64), (0.81, 0.68), (0.82, 0.78), (0.74, 0.84), (0.62, 0.83), (0.62, 1.0)])
        eye = [(0.55, 0.4), (0.62, 0.34), (0.7, 0.34), (0.77, 0.4), (0.7, 0.45), (0.62, 0.45)]
        carved(b, [(u - 0.5, 0.5 - v) for u, v in eye], c - V((0, 0.03, 0)), ex, ez, 0.03, back or M["pane"], "sign")


def canopy(b, M, y_wall, pw, pd, ph, deg, gable, wood="wood_"):
    """A small gabled roof on two posts out over a door (the wall's face at y_wall), pw wide, pd out, its beam ph up; a
    board of `gable` in its front. Returns the front board's y and the height of its foot."""
    y1 = y_wall - pd
    for x in (-pw / 2, pw / 2):
        b.add(log((x, y1 + 0.12, -SINK), (x, y1 + 0.12, ph), 0.09), M[wood + "z"], "root", "post")
        b.add(log((x, y_wall + 0.1, ph), (x, y1 - 0.05, ph), 0.08), M[wood + "y"], "root", "beam")
    b.add(log((-pw / 2 - 0.12, y1 + 0.12, ph), (pw / 2 + 0.12, y1 + 0.12, ph), 0.085), M[wood + "x"], "root", "beam")
    length, pitch = pd + 0.9, math.radians(deg)
    mid = y_wall - length / 2 + 0.55
    half = pw / 2 + 0.05
    gable_roof(b, M, length, half, ph + 0.07, pitch, "shingle", 0.3, 0.3, heads=False, mat_axis="y", place=lambda g: turn_z(g, 90, (0, mid, 0)))
    b.add(extrude([(-half, 0), (half, 0), (0, half * math.tan(pitch))], (0, y1 + 0.12, ph + 0.07), (1, 0, 0), (0, 0, 1), 0.06), gable, "root", "gable")
    return y1 + 0.09, ph + 0.07


def hanging_cloth(b, mat, x, y, z, w, front, back, seed, band=None):
    """A cloth over a rail along x at (y, z): w wide, hanging `front` and `back` metres down, in soft folds; `band`: the
    material of a stripe near its foot."""
    r = 0.06
    total = front + back + math.pi * r

    def at(u, v, lift=0.0):
        s = v * total - front  # along the cloth, 0 where it reaches the rail
        a = 2 * math.pi * (u * 2.6 + seed * 0.37)
        drop = -s if s < 0 else max(0.0, s - math.pi * r)
        fold = min(1.0, w / 1.5) * min(1.0, drop / 0.5) * (0.05 * math.sin(a) + 0.025 * math.sin(2.3 * a + seed))
        xx = x + (u - 0.5) * w * (1 - 0.06 * min(1.0, drop))
        if s < 0:
            return V((xx, y - r - 0.01 - lift + fold - 0.05 * drop, z + s))
        if s < math.pi * r:
            t = s / r
            return V((xx, y - r * math.cos(t), z + r * math.sin(t) + lift))
        return V((xx, y + r + 0.01 + lift + fold * 0.6, z - drop))

    b.add(sheet(at, 10, 10), mat, "root", "cloth")
    if band:
        for lo, hi in ((0.18, 0.36), (0.42, 0.5)):
            b.add(sheet(lambda u, v: at(0.004 + u * 0.992, (lo + v * (hi - lo)) / total, 0.022), 10, 2, 0.02), band, "root", "cloth")


def build_guild_water(b, M):
    W, D = 7.0, 5.0
    log_house(b, M, W, D, 2.985, math.radians(42), "shingle", doors=((0.0, 1.0, 1.85),),
              windows=(("front", -2.35, 1.15), ("front", 2.35, 1.15), ("left", 0.0, 1.15), ("right", 0.0, 1.15), ("back", -1.6, 1.15),
                       ("back", 1.6, 1.15)), seed=61, ov=(0.65, 0.65, 0.5))
    # A blue board carved in waves along the front and the back eaves.
    tp = math.tan(math.radians(42))
    zt = 2.98
    for side in (-1, 1):
        half = D / 2 + LOG_R
        y = side * (half + 0.65 + 0.09)
        z = zt - 0.65 * tp + 0.1
        L = W / 2 + EXT + 0.5
        n = 22
        pts = [(L, 0.14), (-L, 0.14)] + [(-L + 2 * L * k / (n * 4), -0.12 - 0.075 * math.sin(math.pi / 2 * k)) for k in range(n * 4 + 1)]
        carved(b, pts, (0, y, z), (1, 0, 0), (0, 0, 1), 0.05, M["paint_blue"], "board")
    # The little roof over the door, the school's sign on its blue board.
    face, foot = canopy(b, M, -D / 2 - LOG_R, 2.3, 1.5, 2.3, 48, M["paint_blue"])
    school_sign(b, M, "water", (0, face - 0.03, foot + 0.42), 0.62, M["linen"])
    # Blue cloth: a long banner either side of the door on the canopy's posts, and dyed cloths drying on a rail.
    for x in (-1.15, 1.15):
        hanging_cloth(b, M["cloth_blue"], x * 1.32, face + 0.03, 2.2, 0.5, 1.5, 0.25, 3 + x, M["linen"])
        b.add(log((x * 1.02, face + 0.03, 2.2), (x * 1.57, face + 0.03, 2.2), 0.035, n=6), M["wood_x"], "root", "rail")
    y = -4.9
    for x in (2.35, 4.35, 6.35):
        b.add(log((x, y, -SINK), (x, y, 2.15), 0.075), M["wood_z"], "root", "post")
    b.add(log((2.15, y, 2.1), (6.55, y, 2.1), 0.05), M["wood_x"], "root", "rail")
    for k, (x, w, fr, col) in enumerate(((3.35, 1.45, 1.55, "cloth_blue"), (4.95, 0.85, 1.25, "linen"), (5.8, 0.75, 1.6, "cloth_deep"))):
        hanging_cloth(b, M[col], x, y, 2.1, w, fr, 0.7, 11 + k, M["linen"] if col == "cloth_blue" else M["cloth_blue"] if col == "linen" else None)
    # The well: a round fieldstone wall, its own little roof on two posts, a windlass with the bucket on its rope.
    wx, wy = -3.1, -4.9
    n = 16
    ring = [(1.0, -SINK), (0.98, 0.78), (0.72, 0.78), (0.70, 0.3), (0.0, 0.3)]
    verts = [V((wx + r * math.cos(2 * math.pi * k / n), wy + r * math.sin(2 * math.pi * k / n), z)) for r, z in ring[:-1] for k in range(n)]
    faces, fuv = [], []
    for i in range(3):
        for k in range(n):
            k2 = (k + 1) % n
            a = 2 * math.pi * (k + 0.5) / n
            out = V((math.cos(a), math.sin(a), 0)) * (1 if i == 0 else -1 if i == 2 else 0) + V((0, 0, 1 if i == 1 else 0))
            _face(faces, fuv, verts, [i * n + k, i * n + k2, (i + 1) * n + k2, (i + 1) * n + k], [(k, i), (k + 1, i), (k + 1, i + 1), (k, i + 1)], out)
    b.add((verts, faces, fuv), M["fieldstone"], "root", "well")
    b.add(ellipsoid((wx, wy, 0.42), (0.72, 0.72, 0.03), n=n, rings=4), M["cloth_deep"], "root", "water")
    for k in range(13):
        a = 2 * math.pi * k / 13
        stone(b, M, (wx + 0.86 * math.cos(a), wy + 0.86 * math.sin(a), 0.8), (0.21, 0.19, 0.09), 610 + k, amp=0.15)
    for s in (-1, 1):
        b.add(log((wx + s * 0.95, wy, -SINK), (wx + s * 0.95, wy, 2.15), 0.08), M["wood_z"], "root", "post")
    b.add(log((wx - 1.12, wy, 1.5), (wx + 1.25, wy, 1.5), 0.075), M["wood_x"], "root", "windlass")
    b.add(log((wx + 1.22, wy, 1.5), (wx + 1.22, wy - 0.3, 1.32), 0.03, n=6), M["wood_z"], "root", "crank")
    b.add(log((wx + 1.18, wy - 0.3, 1.32), (wx + 1.42, wy - 0.3, 1.32), 0.03, n=6), M["wood_x"], "root", "crank")
    b.add(tube([((wx - 0.16, wy, 1.5), 0.095, 0.095), ((wx + 0.16, wy, 1.5), 0.095, 0.095)], sub=1, n=8, ref=V((0, 0, 1))), M["hay"], "root", "rope")
    b.add(log((wx, wy - 0.08, 1.5), (wx, wy - 0.08, 1.12), 0.014, n=5), M["hay"], "root", "rope")
    b.add(tube([((wx, wy - 0.08, 0.86), 0.12, 0.12), ((wx, wy - 0.08, 1.12), 0.155, 0.155)], sub=1, n=10, ref=V((1, 0, 0))), M["planks_x"], "root", "bucket")
    gable_roof(b, M, 2.6, 0.62, 2.12, math.radians(40), "shingle", 0.3, 0.3, heads=False, place=lambda g: turn_z(g, 0, (wx, wy, 0)))
    for s in (-1, 1):
        b.add(extrude([(-0.62, 0), (0.62, 0), (0, 0.62 * math.tan(math.radians(40)))], (wx + s * 1.0, wy, 2.12), (0, 1, 0), (0, 0, 1), 0.05),
              M["paint_blue"], "root", "gable")


def build_guild_earth(b, M):
    # A house dug into the ground: only its turf roof and its stone front stand out, the roof coming down to the grass.
    L, e, deg = 7.6, 4.5, 33  # front to back, half the roof's width at the ground, its slope
    pitch = math.radians(deg)
    y0, y1 = -L / 2, L / 2
    rise = e * math.tan(pitch)
    zg = -0.12
    T = {**M, "thatch": M["turf"]}

    def sinking(geo):  # the ridge goes down into the hill at the back
        return transform(turn_z(geo, 90, (0, 0.2, 0)), lambda p: p - V((0, 0, 0.45 * max(0.0, p.y - 2.6))))

    gable_roof(b, T, L + 0.2, e, zg, pitch, "thatch", 0.45, 0.45, heads=False, mat_axis="y", place=sinking)
    b.add(tube([((0, y0 - 0.02, zg + rise + 0.1), 0.24, 0.55), ((0, 0, zg + rise + 0.02), 0.42, 0.95), ((0, y1 + 0.6, zg + rise - 0.35), 0.42, 0.9)], sub=4, n=14,
               ref=V((1, 0, 0))), M["turf"], "root", "turf")  # the ridge, rounded
    # The back runs out into the ground as a hill.
    c = (0, y1 - 0.3, -0.3)
    b.add(lumpy(ellipsoid(c, (e + 0.35, 2.7, rise + 0.62), n=26, rings=12), c, 0.05, 0.9, 620), M["turf"], "root", "turf")
    # The front: a fieldstone gable, boards holding the turf's edge.
    gable_wall(b, M["fieldstone"], e, rise, y0 + 0.02, zg)
    for s in (-1, 1):
        barge(b, M["wood_z"], s, y0 - 0.1, zg + rise, pitch, (e - 0.1) / math.cos(pitch), 0.3, -0.12, thick=0.1)
    # The door between two great stones, a slab across them with the school's sign.
    for s in (-1, 1):
        crag(b, M, (s * 0.88, y0 - 0.1, 0.8), (0.34, 0.36, 1.2), 622 + s)
    b.add(box((0, y0 - 0.04, 0.9), (1.2, 0.1, 1.9)), M["planks_x"], "root", "door")
    for z in (0.45, 1.4):
        b.add(box((0, y0 - 0.11, z), (1.1, 0.05, 0.12)), M["wood_x"], "root", "door")
    b.add(box((0.4, y0 - 0.13, 0.95), (0.06, 0.06, 0.2)), M["iron"], "root", "iron")
    b.add(slab((0, y0 - 0.16, 2.17), (1.25, 0, 0), (0, 0, 0.36), (0, -0.3, 0), 10, 4,
               lambda u, v: 0.04 * noise.noise(V((u * 4, v * 2, 7.0))) - 0.12 * (abs(u) ** 6 + abs(v) ** 6)), M["rock"], "root", "rock")
    school_sign(b, M, "earth", (0, y0 - 0.48, 2.19), 0.62, M["gold"])
    # The way in, cut between two banks: turf outside, held by boulders on the way's side.
    for s in (-1, 1):
        c = (s * 2.75, y0 - 0.55, -0.25)
        b.add(lumpy(ellipsoid(c, (1.45, 2.0, 1.55), n=18, rings=9), c, 0.08, 1.1, 625 + s), M["turf"], "root", "turf")
        for k, (dy, z, r) in enumerate(((-0.45, 0.28, 0.5), (-1.15, 0.22, 0.44), (-1.8, 0.14, 0.36), (-0.6, 0.86, 0.38), (-1.25, 0.72, 0.3))):
            crag(b, M, (s * (1.52 + 0.12 * (z > 0.5)), y0 + dy, z), (r * 0.8, r, r * 0.9), 630 + k + 10 * (s > 0), cuts=10)
        # A standing stone at the end of each bank.
        crag(b, M, (s * 2.1, y0 - 2.75, 0.75), (0.42, 0.34, 1.35), 650 + s, cuts=9)
    for k in range(3):  # flat stones along the way
        stone(b, M, (0.08 * (-1) ** k, y0 - 0.75 - 0.75 * k, -0.02), (0.62 - 0.05 * k, 0.33, 0.07), 655 + k, amp=0.08)
    # The smoke hole: a ring of stones round it on the ridge; juniper and boulders grown into the roof.
    zr = zg + rise + 0.4
    for k in range(8):
        a = 2 * math.pi * k / 8
        stone(b, M, (0.42 * math.cos(a), 1.0 + 0.42 * math.sin(a), zr + 0.05), (0.21, 0.19, 0.2), 660 + k, amp=0.15)
    b.add(ellipsoid((0, 1.0, zr + 0.04), (0.36, 0.36, 0.1), n=10, rings=4), M["pane"], "root", "hole")
    for k, (x, y, r) in enumerate(((-2.6, -1.4, 0.42), (2.2, 1.6, 0.5), (3.1, -0.9, 0.33), (-1.9, 2.4, 0.4))):
        z = zg + (e - abs(x)) * math.tan(pitch) + 0.45
        c = (x, y, z + r * 0.5)
        if k % 2:
            b.add(lumpy(ellipsoid(c, (r, r, r * 1.1), n=10, rings=6), c, 0.35, 4.0, 670 + k), M["rue"], "root", "leaf")
        else:
            crag(b, M, (x, y, z), (r, r * 0.9, r * 0.7), 670 + k, cuts=9)


def herb_bundle(b, M, x, y, z, length, r, kind, seed):
    """A bunch of herbs hanging head down from (x, y, z): its cord, the stems tied with red wool, the leafy head."""
    rnd = random.Random(seed)
    leaf, bloom = {"wort": ("herb_green", "wort"), "yarrow": ("herb_grey", "yarrow"), "heather": ("herb_brown", "heather"),
                   "wormwood": ("herb_grey", None), "linden": ("herb_green", "yarrow"), "mint": ("leaf", None)}[kind]
    b.add(log((x, y, z + 0.02), (x, y, z - 0.12), 0.01, n=4), M["hay"], "root", "cord")
    b.add(tube([((x, y, z - 0.06), 0.3 * r, 0.3 * r), ((x, y, z - 0.16), 0.22 * r, 0.22 * r), ((x, y, z - 0.3), 0.42 * r, 0.42 * r)], sub=1, n=7,
               ref=V((1, 0, 0))), M["herb_brown"], "root", "stems")
    b.add(tube([((x, y, z - 0.13), 0.29 * r, 0.29 * r), ((x, y, z - 0.19), 0.29 * r, 0.29 * r)], sub=1, n=7, ref=V((1, 0, 0))), M["paint_red"], "root", "tie")
    c = V((x, y, z - 0.24 - (length - 0.24) * 0.5))
    hh = (length - 0.24) / 2 + 0.03
    b.add(lumpy(ellipsoid(c, (r, r * 0.9, hh), n=8, rings=6), c, 0.4, 5.0 / max(r, 0.12) * 0.2 + 4, seed, flat=1.0), M[leaf], "root", "leaf")
    if bloom:
        for k in range(6):
            a = 2 * math.pi * (k / 6 + rnd.random() * 0.08)
            f = rnd.uniform(-0.85, 0.25)
            rr = r * 0.95 * math.sqrt(1 - f * f * 0.85)
            b.add(ellipsoid((x + rr * math.cos(a), y + rr * 0.9 * math.sin(a), c.z + hh * f), (0.07, 0.07, 0.055), n=6, rings=3), M[bloom], "root", "bloom")


def build_guild_body(b, M):
    W, D, h, deg, out = 7.4, 4.8, 3.22, 36, 1.45
    pitch = math.radians(deg)
    holes = {"front": [(-0.5, 0.5, 0.05, 2.05)]}
    wins = (("front", -2.3, 1.2), ("front", 2.3, 1.2), ("left", 0.0, 1.2), ("right", 0.0, 1.2), ("back", -1.8, 1.2), ("back", 1.8, 1.2))
    for wall, a, z in wins:
        holes.setdefault(wall, []).append((a - 0.3, a + 0.3, z, z + 0.6))
    top = log_walls(b, M, W, D, h, holes=holes, gable=(pitch, h), seed=71)
    door(b, M, "front", W, D, -0.5, 0.5, 0.15, 2.05)
    for wall, a, z in wins:
        window(b, M, wall, W, D, a, z)
    sill_stones(b, M, W, D, 71)
    yw = -D / 2 - LOG_R
    gable_roof(b, M, W + 2 * EXT + 1.0, D / 2 + LOG_R, top, pitch, "thatch", out + 0.45, 0.6)
    # The deep eave on posts, the herbs drying in rows under it: on the beam in front and along the wall.
    yp = yw - out
    zp = top - out * math.tan(pitch)
    for x in (-W / 2, -1.25, 1.25, W / 2):
        b.add(log((x, yp, -SINK), (x, yp, zp), 0.095), M["wood_z"], "root", "post")
        stone(b, M, (x, yp, 0.0), (0.22, 0.2, 0.13), 720 + int(x * 3))
        b.add(log((x, yp + 0.05, zp - 0.13), (x, yw + 0.1, zp - 0.13), 0.06), M["wood_y"], "root", "beam")
    b.add(log((-W / 2 - EXT - 0.2, yp, zp - 0.06), (W / 2 + EXT + 0.2, yp, zp - 0.06), 0.09), M["wood_x"], "root", "beam")
    kinds = ["wort", "wormwood", "yarrow", "heather", "mint", "linden"]
    xs = [-3.3, -2.88, -2.46, -2.04, -1.62, 1.62, 2.04, 2.46, 2.88, 3.3]
    for k, x in enumerate(xs):
        herb_bundle(b, M, x, yp, zp - 0.12, 0.72 + 0.1 * ((k * 5) % 3), 0.17, kinds[k % 6], 730 + k)
    for k, x in enumerate((-0.8, -0.4, 0.4, 0.8)):  # short ones over the way in, above a head
        herb_bundle(b, M, x, yp, zp - 0.12, 0.42, 0.12, kinds[(k * 2 + 1) % 6], 745 + k)
    b.add(log((-W / 2, yw - 0.35, 2.5), (W / 2, yw - 0.35, 2.5), 0.035, n=6), M["wood_x"], "root", "rail")
    for k, x in enumerate((-3.3, -2.9, -1.4, -0.9, 0.9, 1.4, 2.9, 3.3)):
        herb_bundle(b, M, x, yw - 0.35, 2.48, 0.62, 0.15, kinds[(k + 2) % 6], 750 + k)
    # A gablet in the thatch over the way in, the school's sign on its red board.
    gp, gw, gz = math.radians(48), 1.35, zp + 0.3
    y1 = yp - 0.5
    length = 3.2

    def into_roof(geo):  # what would hang under the big roof goes up into its thatch
        return transform(turn_z(geo, 90, (0, y1 + length / 2, 0)),
                         lambda p: V((p.x, p.y, max(p.z, top - (yw - p.y) * math.tan(pitch) + 0.12))) if p.y > yp - 0.3 else p)

    gable_roof(b, M, length, gw, gz, gp, "thatch", 0.25, 0.25, heads=False, place=into_roof)
    rise = gw * math.tan(gp)
    b.add(extrude([(-gw, 0), (gw, 0), (0, rise)], (0, y1 + 0.25, gz), (1, 0, 0), (0, 0, 1), 0.08), M["paint_red"], "root", "gable")
    b.add(log((-gw - 0.1, y1 + 0.22, gz), (gw + 0.1, y1 + 0.22, gz), 0.08), M["wood_x"], "root", "beam")
    for s in (-1, 1):
        barge(b, M["wood_z"], s, y1 - 0.02, gz + rise, gp, (gw + 0.25) / math.cos(gp), 0.42, -0.06)
    school_sign(b, M, "body", (0, y1 + 0.2, gz + 0.56), 0.84, M["linen"])
    # Herbs growing in two beds between the posts, a mortar as high as a stool by the door.
    rnd = random.Random(77)
    for s in (-1, 1):
        cx = s * (1.25 + W / 2) / 2
        w = W / 2 - 1.25 - 0.35
        for y in (yp - 0.62, yp - 0.12):
            b.add(log((cx - w / 2 - 0.05, y, 0.1), (cx + w / 2 + 0.05, y, 0.1), 0.08), M["wood_x"], "root", "bed")
        for x in (cx - w / 2, cx + w / 2):
            b.add(log((x, yp - 0.67, 0.12), (x, yp - 0.07, 0.12), 0.08), M["wood_y"], "root", "bed")
        b.add(box((cx, yp - 0.37, 0.0), (w, 0.45, 0.32)), M["soil"], "root", "soil")
        for k in range(5):
            flower(b, M, ("rue", "marigold", "peony", "marigold", "rue")[k], cx + (k - 2) * w / 5.2, yp - 0.37 + 0.06 * (-1) ** k, 0.15, rnd)
    mx, my = 1.05, yw - 0.6
    b.add(tube([((mx, my, -0.05), 0.24, 0.24), ((mx, my, 0.12), 0.2, 0.2), ((mx, my, 0.55), 0.3, 0.3)], sub=2, n=12, ref=V((1, 0, 0))), M["rock"], "root", "mortar")
    b.add(ellipsoid((mx, my, 0.55), (0.23, 0.23, 0.03), n=12, rings=4), M["herb_green"], "root", "mortar")
    b.add(tube([((mx, my, 0.5), 0.07, 0.07), ((mx + 0.2, my + 0.08, 1.05), 0.045, 0.045)], sub=1, n=7, ref=V((0, 1, 0))), M["wood_z"], "root", "pestle")


def pole_face(b, M, x, f, z=1.68, place=None):
    """An ancestor's face cut into a pole's front, the pole's surface at y = f: brows, a nose, eyes, a long beard.
    place(geo) moves the parts."""
    place = place or (lambda g: g)
    b.add(place(ellipsoid((x, f + 0.05, z), (0.15, 0.1, 0.24), n=10, rings=7)), M["carved"], "root", "face")
    b.add(place(slab((x, f - 0.05, z + 0.09), (0.135, 0, 0), (0, 0.035, 0), (0, 0, 0.022))), M["honey_z"], "root", "face")
    b.add(place(slab((x, f - 0.06, z + 0.01), (0.026, 0, 0), (0, 0.035, 0), (0, 0, 0.075))), M["carved"], "root", "face")
    for s in (-1, 1):
        b.add(place(ellipsoid((x + s * 0.065, f - 0.035, z + 0.045), (0.03, 0.02, 0.018), n=6, rings=4)), M["pane"], "root", "face")
    b.add(place(extrude([(-0.13, 0.1), (0.13, 0.1), (0.09, -0.16), (0.0, -0.34), (-0.09, -0.16)], (x, f - 0.045, z - 0.18), (1, 0, 0), (0, 0, 1), 0.07)),
          M["linen"], "root", "face")


def roofed_pole(b, M, x, y, h, seed, tiers=2):
    """A stogastulpis: a turned oak pole with little shingled roofs, an ancestor's face cut under the lowest, a sun on
    its top."""
    keys = [(-SINK, 0.17), (0.3, 0.17), (0.42, 0.12), (0.55, 0.19), (0.72, 0.19), (0.85, 0.12), (1.0, 0.175), (1.18, 0.12), (1.26, 0.19), (2.0, 0.19)]
    z = 2.0
    b.add(tube([((x, y, zz), r, r) for zz, r in keys], sub=1, n=8, ref=V((1, 0, 0))), M["honey_z"], "root", "post")
    for zz in (0.635, 1.0):
        b.add(tube([((x, y, zz - 0.035), 0.2, 0.2), ((x, y, zz + 0.035), 0.2, 0.2)], sub=1, n=8, ref=V((1, 0, 0))), M["gold"], "root", "band")
    pole_face(b, M, x, y - 0.17)
    step = (h - z) / tiers
    for k in range(tiers):
        r = (0.62 - 0.17 * k) * math.sqrt(2)
        b.add(transform(octagon([(r, z), (r * 0.97, z + 0.05), (0.13, z + 0.42)], sides=4), lambda p: p + V((x, y, 0))), M["shingle_wall"], "root", "roof")
        z0, z = z + 0.38, z + step
        rr = 0.12 - 0.03 * k
        b.add(tube([((x, y, z0), rr, rr), ((x, y, (z0 + z) / 2 - 0.08), rr, rr), ((x, y, (z0 + z) / 2), rr * 1.5, rr * 1.5),
                    ((x, y, (z0 + z) / 2 + 0.08), rr, rr), ((x, y, z), rr, rr)], sub=1, n=8, ref=V((1, 0, 0))), M["honey_z"], "root", "post")
    b.add(extrude(disc(0.13, 12), (x, y, z + 0.16), (1, 0, 0), (0, 0, 1), 0.05), M["gold"], "root", "sun")
    for k in range(8):
        a = math.pi * k / 4
        d = V((math.cos(a), 0, math.sin(a)))
        b.add(slab(V((x, y, z + 0.16)) + d * 0.2, d * 0.09, V((0, 0.02, 0)), V((-d.z, 0, d.x)) * 0.02), M["gold"], "root", "sun")


def build_guild_spirit(b, M):
    # Built with its ridge along x and its door in the left wall (-x), then turned so the left wall is the front (-y).
    v0, f0 = len(b.verts), len(b.faces)
    L, F, h, deg = 7.0, 5.0, 2.285, 66
    pitch = math.radians(deg)
    wins = [("left", -1.6, 1.15), ("left", 1.6, 1.15), ("right", 0.0, 1.15)]
    holes = {"left": [(-0.55, 0.55, 0.05, 2.1)]}
    for wall, a, z in wins:
        holes.setdefault(wall, []).append((a - 0.3, a + 0.3, z, z + 0.6))
    top = log_walls(b, M, L, F, h, holes=holes, gable=(pitch, h), seed=81)
    door(b, M, "left", L, F, -0.55, 0.55, 0.15, 2.1)
    for wall, a, z in wins:
        window(b, M, wall, L, F, a, z)
    sill_stones(b, M, L, F, 81)
    turn_part(b, M, v0, f0, 90)
    half = F / 2 + LOG_R
    length = L + 2 * EXT + 1.5
    gable_roof(b, {**M, "shingle_y": M["shingle_wall"]}, length, half, top, pitch, "shingle", 0.5, 0.5, heads=False, mat_axis="y",
               place=lambda g: turn_z(g, 90))
    z_r = top + half * math.tan(pitch)
    up = V((0, 0, 1))
    for y in (-1, 1):
        ye = y * (length / 2 + 0.03)
        for s in (-1, 1):
            barge(b, M["carved"], s, ye, z_r, pitch, (half + 0.5) / math.cos(pitch), 0.15, -0.14, tooth=0.12, step=0.3)
        # The gable's top: two carved horns crossing over the ridge.
        for s in (-1, 1):
            a = pitch
            d = V((s * math.cos(a), 0, math.sin(a)))
            n = V((-s * math.sin(a), 0, math.cos(a)))
            carved(b, [(-0.3, -0.12), (0.5, -0.1), (0.85, -0.22), (1.05, -0.42), (1.45, -0.5), (1.2, -0.26), (1.08, -0.02), (0.75, 0.13), (-0.3, 0.13)],
                   V((0, ye + y * (0.05 + 0.03 * s), z_r + 0.2)), d, n, 0.05, M["honey_z"], "horn")
    # The sun in the gable, the moon under it, a hanging tie beam with turned drops across.
    yf = -L / 2 - LOG_R - 0.05
    school_sign(b, M, "spirit", (0, yf - 0.05, 4.6), 1.35, M["gold"], back=M["carved"])
    moon = [(0.42 * math.cos(math.radians(a)), 0.42 * math.sin(math.radians(a))) for a in range(200, 341, 14)] + \
           [(0.5 * math.cos(math.radians(a)) * 0.79, 0.12 + 0.36 * math.sin(math.radians(a))) for a in range(333, 206, -14)]
    carved(b, [(u, v + 0.1) for u, v in moon], (0, yf - 0.02, 3.35), (1, 0, 0), up, 0.05, M["linen"], "moon")
    ye = -length / 2 + 0.1
    zb = 5.9
    wb = (z_r - zb) / math.tan(pitch)
    b.add(box((0, ye, zb), (2 * wb, 0.14, 0.18)), M["honey_x"], "root", "beam")
    for k in range(-2, 3):
        x = k * wb / 3.1
        b.add(tube([((x, ye, zb - 0.05), 0.045, 0.045), ((x, ye, zb - 0.2), 0.03, 0.03), ((x, ye, zb - 0.32), 0.07, 0.07), ((x, ye, zb - 0.45), 0.015, 0.015)],
                   sub=2, n=8, ref=V((1, 0, 0))), M["honey_z"], "root", "drop")
    b.add(log((0, ye, zb), (0, ye, z_r - 0.05), 0.08), M["honey_z"], "root", "beam")
    # A flat stone before the door; carved poles down the way to it, the taller ones by the house.
    stone(b, M, (0, -L / 2 - 0.65, 0.0), (0.85, 0.42, 0.12), 810, amp=0.06)
    for s in (-1, 1):
        roofed_pole(b, M, s * 2.0, -L / 2 - 1.9, 4.3, 820 + s, tiers=3)
        roofed_pole(b, M, s * 2.0, -L / 2 - 4.0, 3.3, 830 + s, tiers=2)


def build_guild_mind(b, M):
    # A yard shut off by a wall, the house at its back, the way in a closed gate in the wall's front.
    W, D = 9.0, 10.0
    x1, y0, y1 = W / 2, -D / 2, D / 2
    HW, HD = 7.6, 3.8
    v0 = len(b.verts)
    M = {**M, "tarred_x": M["tarred_planks_x"], "tarred_y": M["tarred_planks_y"]}  # its level beams were baked so, and approved
    P = {**M, **{"wood_" + a: M["tarred_" + a] for a in "xyz"}}
    log_house(b, P, HW, HD, 2.755, math.radians(40), "shingle", doors=((0.0, 0.9, 1.8),),
              windows=(("front", -2.2, 1.15), ("front", 2.2, 1.15)), seed=91, ov=(0.7, 0.45, 0.35), heads=False)
    hy = y1 - HD / 2 - 0.35
    b.verts[v0:] = [p + V((0, hy, 0)) for p in b.verts[v0:]]
    # The wall: a fieldstone foot, upright planks on it, a cap of shingles. Its back closes the yard behind the house.
    foot, wz, t = 0.55, 2.15, 0.34
    gw = 0.95  # half the gate's way with its posts

    def wall(ax, ay, bx, by):
        d = V((bx - ax, by - ay, 0))
        ln = d.length
        d.normalize()
        side = V((-d.y, d.x, 0))
        mid = V(((ax + bx) / 2, (ay + by) / 2, 0))
        b.add(slab(mid + V((0, 0, (foot - SINK) / 2)), d * (ln / 2 + 0.2), side * (t / 2 + 0.05), V((0, 0, (foot + SINK) / 2))), M["fieldstone"], "root", "foot")
        b.add(slab(mid + V((0, 0, (foot + wz) / 2)), d * (ln / 2 + t / 2), side * (t / 2), V((0, 0, (wz - foot) / 2))), M["planks_x" if abs(d.x) > 0.5 else "planks_y"], "root", "wall")
        gable_roof(b, M, ln + t + 0.3, t / 2 + 0.02, wz - 0.02, math.radians(38), "shingle", 0.2, 0.2, heads=False,
                   place=lambda g: turn_z(g, math.degrees(math.atan2(d.y, d.x)), mid))

    wall(-x1, y0, -gw - 0.1, y0)
    wall(gw + 0.1, y0, x1, y0)
    wall(x1, y0, x1, y1)
    wall(-x1, y0, -x1, y1)
    wall(-x1, y1, x1, y1)
    # The gate: two posts, a closed pair of leaves, its own roof, the school's sign on a violet board under it.
    for s in (-1, 1):
        b.add(box((s * gw, y0 - 0.05, 1.35 - SINK / 2), (0.24, 0.5, 2.7 + SINK)), M["tarred_z"], "root", "post")
        b.add(box((s * gw / 2 * 0.88, y0 - 0.1, 1.08), (gw * 0.86, 0.08, 2.1)), M["tarred_planks_x"], "root", "door")
        for z in (0.4, 1.75):
            b.add(box((s * gw / 2 * 0.88, y0 - 0.155, z), (gw * 0.74, 0.03, 0.08)), M["iron"], "root", "iron")
        ring = [((s * 0.17 + 0.075 * math.sin(a), y0 - 0.17, 1.08 + 0.075 * math.cos(a)), 0.014, 0.014) for a in (2 * math.pi * k / 12 for k in range(12))]
        b.add(tube(ring, sub=1, n=6, ref=V((0, 1, 0)), closed=True), M["iron"], "root", "iron")
    b.add(box((0, y0 - 0.02, 1.08), (2 * gw, 0.05, 2.15)), M["pane"], "root", "gap")
    b.add(box((0, y0 - 0.05, 2.28), (2 * gw + 0.5, 0.42, 0.22)), M["tarred_x"], "root", "beam")
    gl, gh, gp = 1.7, gw + 0.2, math.radians(42)
    ym = y0 - 0.05
    gable_roof(b, M, gl, gh, 2.68, gp, "shingle", 0.35, 0.35, heads=False, mat_axis="y", place=lambda g: turn_z(g, 90, (0, ym, 0)))
    b.add(box((0, ym, 2.48), (2 * gw + 0.3, 0.3, 0.2)), M["tarred_x"], "root", "beam")
    b.add(extrude([(-gh, 0), (gh, 0), (0, gh * math.tan(gp))], (0, ym, 2.68), (1, 0, 0), (0, 0, 1), 2 * (gl / 2 - 0.12)), M["paint_violet"], "root", "gable")
    b.add(box((0, ym, 2.62), (2 * gh, 2 * (gl / 2 - 0.08), 0.12)), M["tarred_x"], "root", "beam")
    school_sign(b, M, "mind", (0, ym - gl / 2 + 0.09, 3.1), 0.8, M["linen"])
    for s in (-1, 1):
        barge(b, M["tarred_z"], s, ym - gl / 2 - 0.03, 2.68 + gh * math.tan(gp), gp, (gh + 0.35) / math.cos(gp), 0.13, -0.08)
    # In the yard: a path of flat stones to the house, a still pool in a ring of stones, a bench, one small tree.
    for k in range(5):
        stone(b, M, (0.06 * (-1) ** k, y0 + 0.75 + 0.85 * k, 0.0), (0.45, 0.33, 0.06), 910 + k, amp=0.08)
    px, py = -2.5, -2.2
    for k in range(13):
        a = 2 * math.pi * k / 13
        stone(b, M, (px + 0.95 * math.cos(a), py + 0.95 * math.sin(a), 0.05), (0.24, 0.2, 0.15), 920 + k, amp=0.12)
    b.add(ellipsoid((px, py, 0.06), (0.92, 0.92, 0.04), n=16, rings=4), M["water"], "root", "water")
    tx, ty = 2.75, -2.3
    trunk = [((tx, ty, -SINK), 0.17, 0.17), ((tx + 0.05, ty, 0.9), 0.12, 0.12), ((tx - 0.08, ty + 0.05, 1.9), 0.1, 0.1), ((tx + 0.05, ty, 2.9), 0.05, 0.05)]
    b.add(tube(trunk, sub=2, n=8, ref=V((1, 0, 0))), M["wood_z"], "root", "trunk")
    for k, (dx, dy, z, r) in enumerate(((0.0, 0.0, 3.3, 0.95), (-0.65, 0.2, 2.85, 0.7), (0.62, -0.15, 2.8, 0.72), (0.05, 0.6, 2.75, 0.65), (0.05, -0.6, 2.8, 0.62))):
        c = (tx + dx, ty + dy, z)
        b.add(lumpy(ellipsoid(c, (r, r, r * 0.8), n=13, rings=8), c, 0.3, 2.6, 940 + k), M["leaf"], "root", "leaf")
    b.add(box((2.7, -0.9, 0.42), (1.5, 0.36, 0.08)), M["tarred_x"], "root", "bench")
    for x in (2.15, 3.25):
        b.add(box((x, -0.9, 0.19 - SINK / 2), (0.12, 0.3, 0.38 + SINK)), M["rock"], "root", "bench")


def build_oak_temple(b, M):
    W, h = 7.0, 2.8
    OM = {**M, **{"wood_" + a: M["honey_" + a] for a in "xyz"}}
    dw, dh = 1.5, 2.1
    wins = [("left", -1.8, 1.2), ("left", 1.8, 1.2), ("right", -1.8, 1.2), ("right", 1.8, 1.2), ("back", 0.0, 1.2)]
    holes = {"front": [(-dw / 2, dw / 2, 0.05, 0.15 + dh)]}
    for wall, a, z in wins:
        holes.setdefault(wall, []).append((a - 0.3, a + 0.3, z, z + 0.6))
    top = log_walls(b, OM, W, W, h, holes=holes, seed=91)
    door(b, OM, "front", W, W, -dw / 2, dw / 2, 0.15, 0.15 + dh, leaves=2)
    for wall, a, z in wins:
        window(b, OM, wall, W, W, a, z)
    sill_stones(b, M, W, W, 91, size=0.27)
    # The lower roof: hipped, up to the walls of the smoke storey.
    q = math.sqrt(2)
    U = 3.0  # the smoke storey's side
    e, zu = W / 2 + 0.85, 5.0  # the eaves' half side, where the roof meets the storey
    b.add(octagon([((e - 0.03) * q, top - 0.32), (e * q, top - 0.22), ((U / 2 + 0.12) * q, zu), ((U / 2 - 0.2) * q, zu + 0.02)], sides=4),
          M["shingle_wall"], "root", "roof")
    # The smoke storey: logs, a dark slit through each wall under the upper roof.
    v0 = len(b.verts)
    slits = {w: [(-0.8, 0.8, 0.95, 1.35)] for w in ("front", "back", "left", "right")}
    ut = log_walls(b, OM, U, U, 1.7, z0=0.0, holes=slits, seed=92, r=0.11, ext=0.2)
    for wall in slits:
        along, out, _ = wall_axes(wall)
        b.add(slab(wall_point(wall, U, U, 0, -0.05, 1.15), along * 0.85, out * 0.03, V((0, 0, 0.24))), M["pane"], "root", "pane")
    for k in range(v0, len(b.verts)):
        b.verts[k] = V(b.verts[k]) + V((0, 0, zu - 0.25))
    zt = zu - 0.25 + ut
    b.add(octagon([((U / 2 + 0.6) * q, zt - 0.2), ((U / 2 + 0.62) * q, zt - 0.1), (0.12, zt + 2.05)], sides=4), M["shingle_wall"], "root", "roof")
    # The sun on its pole.
    zs = zt + 2.75
    b.add(tube([((0, 0, zt + 1.9), 0.08, 0.08), ((0, 0, zs - 0.2), 0.06, 0.06)], sub=1, n=8, ref=V((1, 0, 0))), M["honey_z"], "root", "post")
    b.add(extrude(disc(0.26, 16), (0, 0, zs), (1, 0, 0), (0, 0, 1), 0.07), M["gold"], "root", "sun")
    for k in range(8):
        a = math.pi * k / 4
        d = V((math.cos(a), 0, math.sin(a)))
        b.add(slab(V((0, 0, zs)) + d * 0.4, d * 0.15, V((0, 0.025, 0)), V((-d.z, 0, d.x)) * 0.035), M["gold"], "root", "sun")
    # The porch: a gabled roof on two posts over the door, the sun in its gable; a flat stone before it.
    yw = -W / 2 - LOG_R
    yg, zg = canopy(b, M, yw, 2.7, 1.7, 2.55, 48, M["carved"], wood="honey_")
    school_sign(b, M, "spirit", (0, yg - 0.12, zg + 0.55), 0.8, M["gold"])
    stone(b, M, (0, yw - 0.75, 0.0), (1.0, 0.55, 0.12), 910, amp=0.06)
    for s in (-1, 1):
        roofed_pole(b, M, s * 2.7, yw - 1.9, 3.6, 920 + s, tiers=2)


def oak_sign(b, M, o, size, mat):
    """An oak with its roots and crown, carved flat on a front facing -y: round o, `size` high."""
    o, ex, ez = V(o), V((size, 0, 0)), V((0, 0, size))
    put = lambda pts, lift=0.0: carved(b, pts, o - V((0, lift, 0)), ex, ez, 0.05, mat, "sign")  # noqa: E731
    put([(-0.05, -0.34), (0.05, -0.34), (0.035, 0.36), (-0.035, 0.36)])
    put(disc(0.09, 10, 0.0, 0.43))
    for s in (-1, 1):
        put(stroke([(s * 0.0, -0.3), (s * 0.12, -0.36), (s * 0.27, -0.45), (s * 0.4, -0.46)], 0.06), 0.004)  # a root
        for k, (z, reach, up) in enumerate(((-0.1, 0.46, 0.2), (0.08, 0.36, 0.19), (0.23, 0.22, 0.15))):  # the boughs
            pts = [(0.0, z), (s * reach * 0.45, z + up * 0.3), (s * reach * 0.8, z + up * 0.62), (s * reach, z + up)]
            put(stroke(pts, 0.055), 0.008 + 0.004 * k)
            for f, g in ((1.0, 1.0), (0.58, 0.95)):
                put(disc(0.066, 8, s * reach * f, z + up * g + 0.02), 0.014 + 0.004 * k)


def build_grove_temple(b, M):
    up, q = V((0, 0, 1)), math.cos(math.radians(22.5))  # an octagon's flat side over its corner radius
    R, RC, RP, floor, zc = 2.6 / q, 3.65, 4.3, 0.25, 2.62  # the room, the columns, the floor's edge; the ceiling
    # The floor: two rounds of fieldstone, the lower one a step.
    for rr, z in ((RP + 0.32, 0.12), (RP, floor)):
        b.add(octagon([(rr, -SINK), (rr, z)]), M["fieldstone"], "root", "plinth")
    # The room's walls: oak trunks standing side by side, a sill and a head beam; the door's gap in front.
    side = 2 * 2.6 * math.tan(math.radians(22.5))
    rnd, n, r = random.Random(131), 9, 0.135
    for k in range(8):
        g = lambda geo, k=k: turn_z(geo, 45 * k)  # noqa: E731  (k = 0: the front)
        for i in range(n):
            a = -side / 2 + side * (i + 0.5) / n
            if k == 0 and abs(a) < 0.6:
                continue
            rr = r * rnd.uniform(0.95, 1.08)
            b.add(g(log((a, -2.6, floor - 0.03), (a + rnd.uniform(-0.01, 0.01), -2.6, zc), rr, n=8)), M["honey_z"], "root", "trunk")
        for z, rr in ((floor + 0.1, 0.09), (zc - 0.12, 0.1)):
            if k or z > 1:
                b.add(g(log((-side / 2 - 0.08, -2.6 - 0.1, z), (side / 2 + 0.08, -2.6 - 0.1, z), rr)), M["wood_" + "xxyy"[k % 4]], "root", "beam")
    dw, dh = 1.12, 2.0
    for s in (-1, 1):  # two leaves with a carved sun half each
        b.add(slab((s * dw / 4, -2.6, floor + dh / 2), (dw / 4 - 0.008, 0, 0), (0, 0.04, 0), (0, 0, dh / 2)), M["planks_x"], "root", "door")
        for z in (0.32, 1.66):
            b.add(slab((s * dw / 4, -2.655, floor + z), (dw / 4 - 0.04, 0, 0), (0, 0.02, 0), (0, 0, 0.05)), M["iron"], "root", "door")
    b.add(rect_frame(dw, dh, 0.14, V((0, -2.64, floor + dh / 2)), V((1, 0, 0)), up, 0.3), M["carved"], "root", "frame")
    for j in range(8):
        a = math.pi * (j + 0.5) / 4
        d = V((math.cos(a), 0, math.sin(a)))
        b.add(slab(V((0, -2.65, floor + 1.02)) + d * 0.27, d * 0.09, V((0, 0.018, 0)), V((-d.z, 0, d.x)) * 0.024), M["gold"], "root", "sun")
    # The columns: turned oak, bands of red, a face cut into the four at the front; the beams from one to the next.
    keys = [(floor - 0.03, 0.23), (0.55, 0.23), (0.65, 0.17), (0.78, 0.22), (0.95, 0.22), (1.05, 0.17), (1.17, 0.21), (2.05, 0.21), (2.17, 0.15), (2.27, 0.25), (zc - 0.12, 0.25)]
    ends = []
    for k in range(8):
        a = math.radians(45 * k - 67.5)
        x, y = RC * math.cos(a), RC * math.sin(a)
        ends.append(V((x, y, zc - 0.1)))
        b.add(tube([((x, y, z), rr, rr) for z, rr in keys], sub=1, n=10, ref=V((1, 0, 0))), M["honey_z"], "root", "post")
        for z, rr in ((0.865, 0.232), (2.22, 0.215)):
            b.add(tube([((x, y, z - 0.03), rr, rr), ((x, y, z + 0.03), rr, rr)], sub=1, n=10, ref=V((1, 0, 0))), M["paint_red"], "root", "band")
        if k in (0, 1, 6, 7):
            pole_face(b, M, 0, -0.19, 1.72, place=lambda g, k=k, x=x, y=y: turn_z(g, 45 * k + 22.5 if k in (1, 6) else 0, (x, y, 0)))
    for k in range(8):
        p, p2 = ends[k], ends[(k + 1) % 8]
        b.add(log(tuple(p), tuple(p2), 0.12), M["wood_" + "xxyy"[(k + 1) % 4]], "root", "beam")
    # Bunches of herbs drying between the columns, on the two sides the visitor comes by; none before the door.
    kinds = ("wort", "yarrow", "wormwood", "heather")
    for k in (0, 6):
        p, p2 = ends[k], ends[(k + 1) % 8]
        for j in range(3):
            c = p.lerp(p2, 0.27 + 0.23 * j)
            herb_bundle(b, M, c.x, c.y, zc - 0.2, 0.66 + 0.06 * (j % 2), 0.15, kinds[(k + j) % 4], 1310 + k * 7 + j)
    # The boards of the ceiling, the roof over all, the smoke lantern on it.
    b.add(octagon([(4.68, zc), (4.68, zc + 0.05)]), M["planks_x"], "root", "ceiling")
    zr = zc + 0.05
    b.add(octagon([(4.78, zr - 0.02), (4.82, zr + 0.08), (3.0, zr + 1.36), (1.12, zr + 2.86), (1.0, zr + 2.88)]), M["shingle_wall"], "root", "roof")
    zl = zr + 2.84
    b.add(octagon([(0.8, zl), (0.8, zl + 0.62)]), M["pane"], "root", "lantern")
    for k in range(8):
        a = math.radians(45 * k + 22.5)
        x, y = 0.92 * math.cos(a), 0.92 * math.sin(a)
        b.add(log((x, y, zl - 0.12), (x, y, zl + 0.6), 0.07, n=7), M["honey_z"], "root", "post")
    b.add(octagon([(1.42, zl + 0.5), (1.45, zl + 0.58), (0.1, zl + 1.62)]), M["shingle_wall"], "root", "roof")
    zs = zl + 2.2
    b.add(tube([((0, 0, zl + 1.5), 0.07, 0.07), ((0, 0, zs - 0.18), 0.05, 0.05)], sub=1, n=8, ref=V((1, 0, 0))), M["honey_z"], "root", "post")
    b.add(extrude(disc(0.22, 16), (0, 0, zs), (1, 0, 0), up, 0.07), M["gold"], "root", "sun")
    for k in range(8):
        a = math.pi * k / 4
        d = V((math.cos(a), 0, math.sin(a)))
        b.add(slab(V((0, 0, zs)) + d * 0.35, d * 0.13, V((0, 0.025, 0)), V((-d.z, 0, d.x)) * 0.032), M["gold"], "root", "sun")
    # The gable over the way in: horse heads, a gold oak on a red ground, a tie beam under it.
    half, pitch, y0, y1 = 1.72, math.radians(47), -4.62, -1.9
    gable_roof(b, {**M, "shingle_y": M["shingle_wall"]}, y1 - y0, half, zc + 0.02, pitch, "shingle", 0.28, 0.28, ends=(-1,), mat_axis="y",
               place=lambda g: turn_z(g, 90, (0, (y0 + y1) / 2, 0)))
    rise = half * math.tan(pitch)
    yg = y0 + 0.42
    carved(b, [(-half, 0), (half, 0), (0, rise)], (0, yg, zc + 0.02), (1, 0, 0), up, 0.08, M["paint_red"], "gable")
    b.add(box((0, yg - 0.03, zc - 0.02), (2 * half + 0.3, 0.2, 0.2)), M["honey_x"], "root", "beam")
    oak_sign(b, M, (0, yg - 0.06, zc + 0.72), 1.12, M["gold"])
    # Flat stones on the way to it.
    stone(b, M, (0.05, -RP * q - 0.75, 0.0), (0.62, 0.4, 0.09), 1320, amp=0.06)
    stone(b, M, (-0.12, -RP * q - 1.65, -0.02), (0.5, 0.36, 0.08), 1321, amp=0.06)


def build_guard_tent(b, M):
    w, d, h = 1.3, 1.7, 2.0  # half across, half deep, the ridge
    rope, cloth = M["hay"], M["linen"]
    # The two sides, slack between ridge and ground, a thin closed sheet each; their feet a little out.
    for s in (-1, 1):
        n = 6
        out = [(s * w * (t ** 0.88), h * (1 - t) + 0.02) for t in (k / n for k in range(n + 1))]
        inner = [(x - s * 0.03, z - 0.03) for x, z in out]
        b.add(extrude(out + inner[::-1], (0, 0, 0), (1, 0, 0), (0, 0, 1), 2 * d), cloth, "root", "side")
    # The back's cloth and the dark inside behind the open front.
    b.add(extrude([(-w + 0.03, 0.0), (w - 0.03, 0.0), (0, h - 0.04)], (0, d - 0.06, 0), (1, 0, 0), (0, 0, 1), 0.04), cloth, "root", "back")
    b.add(extrude([(-w + 0.1, 0.0), (w - 0.1, 0.0), (0, h - 0.16)], (0, -d + 0.35, 0), (1, 0, 0), (0, 0, 1), 0.04), M["pane"], "root", "dark")
    # The front flaps, folded back against the sides.
    for s in (-1, 1):
        b.add(extrude([(s * w * 0.97, 0.03), (s * w * 0.52, 0.03), (s * 0.03, h - 0.1)], (0, -d - 0.02, 0), (1, 0, 0), (0, 0, 1), 0.05),
              cloth, "root", "flap")
    # Poles: a crossed pair at each end, the ridge pole over them.
    for y in (-d - 0.08, d + 0.08):
        for s in (-1, 1):
            b.add(log((s * (w + 0.03), y, -SINK), (-s * 0.16, y + s * 0.03, h + 0.3), 0.035, n=6), M["wood_z"], "root", "pole")
    b.add(log((0, -d - 0.25, h + 0.05), (0, d + 0.25, h + 0.05), 0.035, n=6), M["wood_y"], "root", "ridge")
    # Pegs and ropes at the sides.
    for s in (-1, 1):
        for y in (-d + 0.3, 0.0, d - 0.3):
            b.add(log((s * (w * 0.62), y, h * 0.42), (s * (w + 0.55), y, 0.04), 0.012, n=4), rope, "root", "rope")
            b.add(log((s * (w + 0.52), y, -0.15), (s * (w + 0.6), y, 0.14), 0.022, n=5), M["wood_z"], "root", "peg")
    # A bedroll by the entry.
    b.add(log((-0.45, -d - 0.5, 0.12), (0.3, -d - 0.55, 0.12), 0.13, n=9), M["herb_brown"], "root", "roll")


def build_training_tent(b, M):
    w, d, h, eave = 3.0, 2.5, 3.0, 1.2  # half across, half deep, the ridge, the walls' height
    cloth, red, up = M["linen"], M["paint_red"], V((0, 0, 1))
    over = 3.1  # half the roof's width: a little past the walls

    def slope(t):  # the roof from the ridge (0) to its edge (1), slack between
        return over * t, h - (h - eave + 0.06) * t - 0.16 * math.sin(math.pi * t)
    for s in (-1, 1):
        roof = [slope(k / 7) for k in range(8)]
        out = [(s * x, z + 0.02) for x, z in roof]
        inner = [(s * max(0.0, x - 0.03), z - 0.03) for x, z in roof]
        b.add(extrude(out + inner[::-1], (0, 0, 0), (1, 0, 0), (0, 0, 1), 2 * d + 0.16), cloth, "root", "side")
        b.add(extrude([(s * w, 0.0), (s * (w - 0.09), eave + 0.02), (s * (w - 0.13), eave + 0.02), (s * (w - 0.04), 0.0)], (0, 0, 0), (1, 0, 0), (0, 0, 1), 2 * d), cloth, "root", "wall")
        # The hem hanging from the roof's edge, cut in dags, the woven band along it.
        n, half, z0 = 14, d + 0.08, eave - 0.05
        hem = [(-half, z0)] + [(-half + half * k / n, z0 - (0.2 if k % 2 == 0 else 0.31)) for k in range(2 * n + 1)] + [(half, z0)]
        carved(b, hem, (s * (over + 0.005), 0, 0), (0, s, 0), up, 0.03, cloth, "hem")
        b.add(slab((s * (over + 0.022), 0, z0 - 0.1), (0, half, 0), (0, 0, 0.045), (s * 0.008, 0, 0)), red, "root", "band")
    # The front in two halves beside the way in, the back whole.
    edge = [(0.0, h - 0.05)] + [(x, z - 0.05) for x, z in (slope(k / 7) for k in range(1, 7))] + [(w - 0.09, eave)]
    way = [(0.0, 2.25), (0.62, 1.72), (0.74, 0.0)]
    for s in (-1, 1):
        half = [(s * x, z) for x, z in way[::-1] + edge + [(w, 0.0)]]
        b.add(extrude(half if s < 0 else half[::-1], (0, -d, 0), (1, 0, 0), up, 0.04), cloth, "root", "front")
    back = [(-w, 0.0), (w, 0.0)] + [(x, z) for x, z in edge[::-1]] + [(-x, z) for x, z in edge[1:]]
    b.add(extrude(back, (0, d - 0.04, 0), (1, 0, 0), up, 0.04), cloth, "root", "back")
    b.add(extrude([(-0.95, 0.0), (0.95, 0.0), (0.8, 1.85), (0.0, 2.5), (-0.8, 1.85)], (0, -d + 0.3, 0), (1, 0, 0), up, 0.04), M["pane"], "root", "dark")
    # The band up both gable edges, linen diamonds woven in it; its like along the way in's foot of the walls.
    for s in (-1, 1):
        a, c = V((s * 0.03, -d - 0.09, h - 0.07)), V((s * (over - 0.02), -d - 0.09, eave - 0.07))
        prev = a
        for k in range(1, 8):
            x, z = slope(k / 7)
            p = V((s * (x - 0.02), a.y, z - 0.07))
            along = (p - prev) / 2
            side = V((0, -1, 0)).cross(along).normalized() * 0.075
            b.add(slab(tuple((p + prev) / 2), tuple(along * 1.01), tuple(side), (0, -0.01, 0)), red, "root", "band")
            m = (p + prev) / 2 + V((0, -0.013, 0))
            u, v = along.normalized() * 0.1, side.normalized() * 0.05
            b.add(extrude([(-1, 0), (0, -1), (1, 0), (0, 1)] if s > 0 else [(-1, 0), (0, 1), (1, 0), (0, -1)], tuple(m), tuple(u), tuple(v) if s > 0 else tuple(v), 0.006), cloth, "root", "face")
            prev = p
        b.add(slab((s * (0.78 + w) / 2, -d - 0.026, 0.3), ((w - 0.86) / 2, 0, 0), (0, 0, 0.05), (0, -0.008, 0)), red, "root", "band")
    # The flap: gathered to the left, tied at the way's side, its foot loose.
    for k in range(5):
        t = k / 4
        top, tie, foot = V((-0.03 - 0.6 * t, -d - 0.07, 2.25 - 0.55 * t)), V((-0.84 - 0.05 * t, -d - 0.11, 1.02)), V((-0.72 - 0.42 * t, -d - 0.09 - 0.05 * (k % 2), 0.05))
        mid = top.lerp(tie, 0.55) + V((-0.02, -0.05, -0.1))
        rings = [(tuple(top), 0.035, 0.09), (tuple(mid), 0.06, 0.085), (tuple(tie), 0.05, 0.035), (tuple(tie.lerp(foot, 0.4)), 0.06, 0.07), (tuple(foot), 0.055, 0.09)]
        b.add(tube(rings, sub=2, n=7, ref=V((0, 1, 0))), cloth, "root", "flap")
    b.add(tube([((-0.87, -d - 0.12, 0.985), 0.13, 0.115), ((-0.87, -d - 0.12, 1.055), 0.13, 0.115)], sub=1, n=10, ref=V((1, 0, 0))), red, "root", "band")
    # Poles: posts at the corners, a crossed pair at each end, the ridge pole over them, its pennon.
    for y in (-d - 0.15, d + 0.15):
        for s in (-1, 1):
            b.add(log((s * (w + 0.02), y, -SINK), (s * (w + 0.02), y, eave + 0.06), 0.05, n=7), M["wood_z"], "root", "pole")
            b.add(log((s * (w + 0.08), y, eave - 0.05), (-s * 0.32, y + s * 0.045, h + 0.32), 0.045, n=7), M["wood_x"], "root", "pole")
    b.add(log((0, -d - 0.5, h + 0.12), (0, d + 0.4, h + 0.12), 0.05, n=7), M["wood_y"], "root", "ridge")
    b.add(log((0, -d - 0.42, h + 0.1), (0, -d - 0.42, h + 0.95), 0.025, n=6), M["wood_z"], "root", "pole")
    carved(b, [(0, 0), (0.42, 0.06), (0.8, 0.02), (0.5, 0.17), (0.82, 0.32), (0.4, 0.29), (0, 0.34)], (0, -d - 0.42, h + 0.57), (1, 0, 0), up, 0.02, red, "pennon")
    # Ropes and pegs at the sides.
    for s in (-1, 1):
        for y in (-d + 0.1, -d / 3, d / 3, d - 0.1):
            b.add(log((s * (over - 0.02), y, eave - 0.03), (s * (over + 0.8), y * 1.04, 0.05), 0.014, n=4), M["hay"], "root", "rope")
            b.add(log((s * (over + 0.76), y * 1.04, -0.18), (s * (over + 0.86), y * 1.04, 0.16), 0.03, n=5), M["wood_z"], "root", "peg")
    # On the front's right half: a round shield over two crossed wooden swords.
    c = V((1.62, -d - 0.05, 1.02))
    for s in (-1, 1):
        u = V((s * math.sin(math.radians(38)), 0, math.cos(math.radians(38))))
        v, at = V((u.z, 0, -u.x)), c + V((0, -0.02 - 0.012 * s, 0))
        b.add(slab(tuple(at + u * 0.05), tuple(u * 0.5), tuple(v * 0.032), (0, -0.01, 0)), M["honey_x"], "root", "sword")
        b.add(slab(tuple(at - u * 0.45), tuple(v * 0.12), tuple(u * 0.022), (0, -0.018, 0)), M["honey_x"], "root", "sword")
        b.add(log(tuple(at - u * 0.45), tuple(at - u * 0.66), 0.02, n=6), M["honey_x"], "root", "sword")
    for r, y0, y1, m in ((0.4, -0.05, -0.085, "wood_x"), (0.37, -0.086, -0.095, "paint_red"), (0.25, -0.096, -0.104, "linen"), (0.18, -0.105, -0.112, "paint_red"), (0.1, -0.11, -0.17, "iron")):
        ends = [(tuple(c + V((0, y0, 0))), r, r), (tuple(c + V((0, y1, 0))), r * (0.55 if m == "iron" else 1), r * (0.55 if m == "iron" else 1))]
        b.add(tube(ends, sub=1, n=20, ref=V((1, 0, 0))), M[m], "root", "face" if m != "wood_x" else "shield")


def build_practice_post(b, M):
    rnd = random.Random(31)
    b.add(log((0, 0, -0.4), (0.02, 0, 1.92), 0.1, n=10), M["wood_z"], "root", "post")
    b.add(log((-0.55, -0.02, 1.36), (0.55, 0.03, 1.4), 0.05, n=8), M["wood_x"], "root", "arm")
    for z0, z1, r in ((0.62, 1.22, 0.145), (1.5, 1.8, 0.135)):  # straw rope wound round it
        n = round((z1 - z0) / 0.055)
        for k in range(n):
            z, rr = z0 + (z1 - z0) * (k + 0.5) / n, r + rnd.uniform(-0.008, 0.012)
            b.add(tube([((0.01, 0, z - 0.028), rr - 0.012, rr - 0.012), ((0.01, 0, z), rr, rr), ((0.01, 0, z + 0.028), rr - 0.012, rr - 0.012)], sub=1, n=10, ref=V((1, 0, 0))), M["hay"], "root", "rope")
    for s in (-1, 1):  # and round the arm's ends
        b.add(tube([((s * 0.36, 0, 1.38), 0.075, 0.075), ((s * 0.5, 0, 1.38), 0.08, 0.08)], sub=1, n=9, ref=V((0, 1, 0))), M["hay"], "root", "rope")
    for z, a in ((0.42, 0.2), (0.5, -0.25), (1.29, 0.3)):  # the cuts: pale chips out of the wood
        b.add(box((0.012, -0.085, z), (0.13, 0.04, 0.03)), M["cut_wood"], "root", "cut")


def build_archery_target(b, M):
    zc, r, t = 1.12, 0.55, 0.26  # the butt's middle, radius, thickness
    tilt = math.radians(8)  # leaning back on its stand
    back, up = V((0, math.cos(tilt), -math.sin(tilt))), V((0, math.sin(tilt), math.cos(tilt)))
    c = V((0, 0, zc))

    def disc(rad, y0, y1, n=20):
        p, q = c + back * y0, c + back * y1
        return tube([(tuple(p), rad, rad), (tuple(q), rad, rad)], sub=1, n=n, ref=V((1, 0, 0)))
    b.add(disc(r, 0, t), M["hay"], "root", "butt")
    for rad, y in ((r + 0.02, 0.05), (r + 0.02, 0.17)):  # its bindings
        b.add(disc(rad, y, y + 0.04), M["leather"] if "leather" in M else M["wood_y"], "root", "band")
    for rad, y, col in ((0.46, -0.012, "linen"), (0.33, -0.018, "paint_red"), (0.23, -0.024, "linen"), (0.1, -0.03, "paint_red")):
        b.add(disc(rad, y, 0.01), M[col], "root", "face")
    # The stand: two legs in front of... beside the butt, one behind, a bar under it.
    for s in (-1, 1):
        b.add(log((s * 0.62, -0.12, -SINK), (s * 0.2, 0.36, 1.8), 0.045, n=7), M["wood_z"], "root", "leg")
    b.add(log((0, 1.0, -SINK), (0, 0.34, 1.75), 0.045, n=7), M["wood_z"], "root", "leg")
    b.add(log((-0.62, 0.1, 0.56), (0.62, 0.1, 0.56), 0.04, n=7), M["wood_x"], "root", "bar")
    # Arrows in it, their feathers out.
    for x, z, dx, dz in ((0.06, 0.05, 0.05, 0.05), (-0.17, 0.14, -0.06, 0.1), (0.24, -0.2, 0.1, 0.02), (-0.05, -0.33, 0.0, 0.12)):
        tip = c + V((x, 0, 0)) + up * z
        tail = tip + V((dx, -0.62, dz))
        b.add(log(tuple(tip), tuple(tail), 0.009, n=5), M["wood_y"], "root", "arrow")
        for k in range(3):
            a = 2 * math.pi * k / 3
            o = V((math.cos(a), 0, math.sin(a)))
            b.add(box(tuple(tail + V((0, 0.07, 0)) + o * 0.022), (0.03 if k == 0 else 0.018, 0.12, 0.018 if k == 0 else 0.03)), M["bone"], "root", "feather")


# ---------------------------------------------------------------- the pirtis (plan pirtis)


def leaf(b, mat, p, down, out, length, width):
    """A dry leaf at p: a kite of four triangles, `length` along `down`, its keel raised towards `out`."""
    p, down, out = V(p), V(down).normalized(), V(out).normalized()
    side = down.cross(out).normalized()
    m = p + down * (length * 0.42)
    verts = [p, m + side * (width / 2), p + down * length, m - side * (width / 2), m + out * (width * 0.3)]
    faces, fuv = [], []
    uv = [(0.5, 0), (1, 0.42), (0.5, 1), (0, 0.42), (0.5, 0.42)]
    for f, n in (([0, 1, 4], out), ([1, 2, 4], out), ([2, 3, 4], out), ([3, 0, 4], out), ([0, 1, 2, 3], -out)):
        _face(faces, fuv, verts, f, [uv[k] for k in f], n)
    b.add((verts, faces, fuv), mat, "root", "vanta")


def vanta(b, M, x, y, z, mat, seed, length=0.78, r=0.18, out=(0, -1, 0), leaves=70, big=1.0):
    """A bath whisk hanging head down from a pole at (x, y, z): the twig handle with two pale bands, then the leaves, a
    broad brush, flatter towards the wall (`out`: away from it)."""
    rnd = random.Random(seed)
    out = V(out)
    side = V((0, 0, 1)).cross(out).normalized()
    top = V((x, y, z))
    lean = side * rnd.uniform(-0.05, 0.05)
    at = lambda f: top + V((0, 0, -length * f)) + lean * f  # noqa: E731
    b.add(log(top + V((0, 0, 0.04)), at(0.08), 0.01, n=4), M["hay"], "root", "cord")
    for k in range(4):  # the twigs, a finger thick each
        a = 2 * math.pi * k / 4 + 0.4
        o = (side * math.cos(a) + out * math.sin(a)) * 0.02
        b.add(log(at(0.04) + o * rnd.uniform(0.6, 1.6), at(0.36) + o, 0.017, n=5), M["wood_dark"], "root", "twig")
    for f in (0.17, 0.29):
        b.add(tube([(at(f - 0.018), 0.045, 0.045), (at(f + 0.018), 0.045, 0.045)], sub=1, n=7, ref=out), M["hay"], "root", "tie")
    rings = [(0.31, 0.04), (0.42, 0.45), (0.6, 0.8), (0.78, 0.86), (0.9, 0.6), (0.97, 0.2)]
    core = tube([(at(f), r * k * 0.88, r * k * 0.53) for f, k in rings], sub=1, n=8, ref=side)
    b.add(core, M["vanta_dark"], "root", "vanta_core")  # what shows between the leaves: dark
    others = [m for m in ("vanta_birch", "vanta_oak", "vanta_pale", "vanta_green") if m != mat and (m != "vanta_green" or mat == "vanta_pale")]
    for k in range(leaves):
        f = 0.325 + 0.6 * (k + rnd.random()) / leaves
        wide = next(k0 + (k1 - k0) * (f - f0) / (f1 - f0) for (f0, k0), (f1, k1) in zip(rings, rings[1:]) if f <= f1)
        a = math.pi * ((k * 0.618) % 1.0) * 1.12 - 0.19  # the front and the sides; the wall hides the back
        n = side * math.cos(a) + out * math.sin(a) * 0.6
        p = at(f) + n * (r * wide * 1.03)
        down = V((0, 0, -1)) + n.normalized() * rnd.uniform(0.0, 0.65) + side * rnd.uniform(-0.7, 0.7)
        s = rnd.uniform(0.75, 1.2) * big
        turn = V((rnd.uniform(-0.5, 0.5), rnd.uniform(-0.5, 0.5), 0.35))  # dry leaves curl every way
        leaf(b, M[mat if rnd.random() < 0.68 else rnd.choice(others)], p, down, n.normalized() + turn, 0.1 * s, 0.078 * s)


def seed_bunch(b, M, x, y, z, kind, seed, out=(0, -1, 0), length=0.6):
    """A bunch of flax (thin stems, round seed heads) or of oats (a pale sheaf, its ears drooping), head down."""
    rnd = random.Random(seed)
    out = V(out)
    side = V((0, 0, 1)).cross(out).normalized()
    top = V((x, y, z))
    b.add(log(top + V((0, 0, 0.04)), top + V((0, 0, -0.1)), 0.01, n=4), M["hay"], "root", "cord")
    b.add(tube([(top + V((0, 0, -0.08)), 0.03, 0.03), (top + V((0, 0, -0.14)), 0.03, 0.03)], sub=1, n=6, ref=out), M["paint_red"], "root", "tie")
    spread = 0.16 if kind == "flax" else 0.11
    if kind == "oats":
        c = [(0.06, 0.035), (0.13, 0.024), (0.45, 0.05), (0.72, 0.075), (0.9, 0.04)]
        b.add(tube([(top + V((0, 0, -length * f)), w, w * 0.8) for f, w in c], sub=1, n=8, ref=side), M["hay"], "root", "sheaf")
    for k in range(16 if kind == "flax" else 12):
        a = rnd.uniform(0, math.pi)
        d = (side * math.cos(a) + out * math.sin(a) * 0.6) * spread * rnd.uniform(0.35, 1.0)
        tip = top + V((0, 0, -length * rnd.uniform(0.62, 1.0))) + d
        if kind == "flax":
            b.add(log(top + V((0, 0, -0.1)) + d * 0.08, tip, 0.0085, n=3), M["hay"], "root", "stalk")
            b.add(ellipsoid(tip, (0.026, 0.026, 0.03), n=6, rings=4), M["flax"], "root", "seed")
        else:
            leaf(b, M["hay"], tip + V((0, 0, 0.12)), V((0, 0, -1)) + d * 1.5, d.normalized(), 0.17, 0.045)


def build_pirtis(b, M):
    D, h, z0, pitch = 3.8, 2.3, 0.1, math.radians(30)
    S = dict(M, wood_x=M["smoked_x"], wood_y=M["smoked_y"], wood_z=M["smoked_z"])
    x0, x1, x2 = -5.15, -0.75, 1.7  # the steam room of logs, the front room of boards
    cx, W = (x0 + x1) / 2, x1 - x0
    yw = -D / 2 - LOG_R  # the log wall's face
    win = (-1.4, -0.85, 0.86, 1.14)  # along the log wall from its middle
    v0 = len(b.verts)
    top = log_walls(b, S, W, D, h, z0=z0, holes={"front": [win]}, gable=(pitch, h), seed=91)
    sill_stones(b, S, W, D, 91)
    # The one small window, low and wide: a carved frame, a gable of its own.
    a0, a1, w0, w1 = win
    am = (a0 + a1) / 2
    b.add(slab((am, -D / 2 - 0.02, (w0 + w1) / 2), ((a1 - a0) / 2, 0, 0), (0, 0.03, 0), (0, 0, (w1 - w0) / 2)), M["pane"], "root", "pane")
    frame(b, S, "front", W, D, a0, a1, w0, w1, LOG_R, M["carved_old"], trim=M["carved_old"])
    for s in (-1, 1):
        b.add(slab((am + s * 0.21, yw - 0.07, w1 + 0.22), (0.24, 0, -s * 0.105), (0, 0.035, 0), (0.01 * s, 0, 0.028)), M["carved_old"], "root", "frame")
    b.add(extrude([(-0.36, 0.0), (0.36, 0.0), (0.0, 0.2)], (am, yw - 0.05, w1 + 0.12), (1, 0, 0), (0, 0, 1), 0.05), M["carved_old"], "root", "frame")
    for i in range(v0, len(b.verts)):
        b.verts[i] = V(b.verts[i]) + V((cx, 0, 0))
    # The front room: upright boards, a plank door low enough to stoop through.
    ybd = -D / 2 - 0.04
    d0, d1, dz = -0.42, 0.42, 1.72
    for u0, u1, bz in ((x1 + 0.1, d0 - 0.08, z0 - SINK), (d1 + 0.08, x2, z0 - SINK), (d0 - 0.08, d1 + 0.08, dz + 0.1)):
        b.add(box(((u0 + u1) / 2, ybd, (bz + top) / 2), (u1 - u0, 0.07, top - bz)), M["smoked_planks_x"], "root", "boards")
        if bz < 0:
            b.add(box(((u0 + u1) / 2, D / 2 + 0.04, (bz + top) / 2), (u1 - u0, 0.07, top - bz)), M["smoked_planks_x"], "root", "boards")
    b.add(box(((d0 + d1) / 2, D / 2 + 0.04, (z0 - SINK + top) / 2), (d1 - d0 + 0.16, 0.07, top - z0 + SINK)), M["smoked_planks_x"], "root", "boards")
    hd = D / 2 + 0.07
    rise = (hd + 0.06) * math.tan(pitch)
    b.add(extrude([(-hd, z0 - SINK), (hd, z0 - SINK), (hd, top + 0.02), (0, top + rise), (-hd, top + 0.02)], (x2, 0, 0), (0, 1, 0), (0, 0, 1), 0.07),
          M["smoked_planks_y"], "root", "boards")
    for y in (-hd, hd):
        b.add(log((x2, y, -SINK), (x2, y, top), 0.085), S["wood_z"], "root", "post")
    door(b, dict(S, planks_x=M["honey_planks_x"], wood_x=M["honey_x"]), "front", W, D, d0, d1, z0, dz)
    b.add(box((d1 - 0.1, yw + 0.02, 0.95), (0.05, 0.12, 0.2)), S["wood_z"], "root", "handle")
    stone(b, M, (0, yw - 0.35, -0.03), (0.5, 0.3, 0.1), 911, amp=0.06)  # the step
    ridge_x = (x0 - EXT - 0.45, x2 + 0.5)
    gable_roof(b, S, ridge_x[1] - ridge_x[0], D / 2 + LOG_R, top, pitch, "thatch", 0.6, 0.6, heads=False,
               place=lambda geo: transform(geo, lambda p: p + V(((ridge_x[0] + ridge_x[1]) / 2, 0, 0))))
    # The vantos and the bunches on their pole, along the logs under the eave, and on another round the gable's side.
    yp, zp = yw - 0.3, top - 0.42
    b.add(log((x0 - 0.2, yp, zp), (x1 + 0.15, yp, zp), 0.032, n=6), S["wood_x"], "root", "rail")
    for x in (x0 + 0.05, cx, x1 - 0.05):
        b.add(log((x, yp - 0.05, zp - 0.02), (x, yw + 0.12, zp + 0.05), 0.028, n=6), S["wood_y"], "root", "rail")
    row = ["birch", "oak", None, None, "flax", "birch", "oats", "oak", "green", "flax", "pale", "oak"]  # none before the window
    for k, kind in enumerate(row):
        x = x0 + 0.24 + k * (W - 0.95) / (len(row) - 1)
        if kind is None:
            continue
        if kind in ("flax", "oats"):
            seed_bunch(b, M, x, yp, zp - 0.02, kind, 920 + k)
        else:
            vanta(b, M, x, yp, zp - 0.02, "vanta_" + kind, 920 + k, length=0.74 + 0.05 * (k % 3), big=1.35 if kind == "oak" else 1.0)
    hanging_cloth(b, M["linen"], x1 - 0.13, yp, zp, 0.36, 0.72, 0.5, 5)
    xl = x0 - LOG_R - 0.3
    b.add(log((xl, -1.35, zp), (xl, 1.35, zp), 0.032, n=6), S["wood_y"], "root", "rail")
    for y in (-1.1, 1.1):
        b.add(log((xl - 0.05, y, zp - 0.02), (x0 - 0.05, y, zp + 0.05), 0.028, n=6), S["wood_x"], "root", "rail")
    for k, kind in enumerate(("oak", "birch", "oats", "green", "birch")):
        y = -0.95 + k * 0.475
        if kind == "oats":
            seed_bunch(b, M, xl, y, zp - 0.02, kind, 940 + k, out=(-1, 0, 0))
        else:
            vanta(b, M, xl, y, zp - 0.02, "vanta_" + kind, 940 + k, out=(-1, 0, 0), big=1.35 if kind == "oak" else 1.0)
    # Round field stones heaped along the wall: the stove's, waiting their turn.
    rnd = random.Random(93)
    kinds = ["cobble_red", "cobble_grey", "cobble_pale", "cobble_red", "cobble_grey"]
    for layer, (n, y_out, z) in enumerate(((11, 0.52, 0.08), (11, 0.2, 0.1), (9, 0.34, 0.27), (6, 0.22, 0.42))):
        for k in range(n):
            x = x0 + 0.35 + layer * 0.12 + (k + rnd.uniform(0.3, 0.7)) * (3.1 - layer * 0.3) / n
            s = rnd.uniform(0.13, 0.19)
            c = V((x, yw - y_out + rnd.uniform(-0.05, 0.05), z))
            geo = ellipsoid(c, (s * rnd.uniform(1.0, 1.25), s, s * rnd.uniform(0.75, 0.9)), n=8, rings=5)
            b.add(lumpy(geo, c, 0.09, 1.8, 950 + layer * 20 + k, flat=0.9), M[kinds[(k * 3 + layer) % 5]], "root", "rock")
    # Split firewood stacked by the door, its pale ends to the front.
    r = 0.077
    for j, n in enumerate((6, 6, 5, 5, 3)):
        for k in range(n):
            x = d1 + 0.24 + r + (k + (j % 2) * 0.5) * 2 * r
            z = r + j * r * 1.75
            y = ybd - 0.09 + rnd.uniform(-0.03, 0.0)
            rr = r * rnd.uniform(0.86, 1.0)
            b.add(log((x, y, z), (x, y - 0.42, z), rr, n=7), S["wood_y"], "root", "firewood")
            b.add(tube([((x, y - 0.415, z), rr * 0.88, rr * 0.88), ((x, y - 0.428, z), rr * 0.88, rr * 0.88)], sub=1, n=7, ref=V((0, 0, 1))),
                  M["cut_wood"], "root", "cut")
    # A stave tub with two handles.
    tx, ty = x1 - 0.12, yw - 0.42
    b.add(tube([((tx, ty, -0.05), 0.25, 0.25), ((tx, ty, 0.34), 0.29, 0.29)], sub=1, n=14, ref=V((1, 0, 0))), M["honey_planks_x"], "root", "tub")
    b.add(ellipsoid((tx, ty, 0.342), (0.255, 0.255, 0.008), n=14, rings=3), M["water"], "root", "tub")
    for z in (0.08, 0.26):
        b.add(tube([((tx, ty, z), 0.262 + z * 0.1, 0.262 + z * 0.1), ((tx, ty, z + 0.035), 0.268 + z * 0.1, 0.268 + z * 0.1)], sub=1, n=14, ref=V((1, 0, 0))),
              S["wood_x"], "root", "hoop")
    for s in (-1, 1):
        b.add(box((tx + s * 0.285, ty, 0.4), (0.035, 0.13, 0.2)), M["honey_z"], "root", "tub")


def build_banya(b, M):
    # As the izba: its ridge along x and its door in the left wall, then turned so the left wall is the front (-y).
    v0, f0 = len(b.verts), len(b.faces)
    H = {**M, **{"wood_" + a: M["honey_" + a] for a in "xyz"}}
    L, F, h, floor = 4.4, 4.4, 2.45, 0.3
    pitch = math.radians(38)
    xd, ww = -0.95, 0.5  # the door's middle, the windows' size
    wins = [("left", 0.95, 1.2), ("front", 1.1, 1.2)]  # beside the door; on the right side's back half
    holes = {"left": [(xd - 0.5, xd + 0.5, floor, floor + 1.72)]}
    for wall, a, z in wins:
        holes.setdefault(wall, []).append((a - ww / 2 - 0.06, a + ww / 2 + 0.06, z, z + ww))
    top = log_walls(b, H, L, F, h, z0=0.12, holes=holes, gable=(pitch, h), seed=71)
    door(b, {**H, "planks_y": M["tarred_planks_y"]}, "left", L, F, xd - 0.44, xd + 0.44, floor, floor + 1.72)
    b.add(rect_frame(0.85, 1.68, 0.13, wall_point("left", L, F, xd, 0, floor + 0.86), wall_axes("left")[0], V((0, 0, 1)), 0.4), M["carved"],
          "root", "frame")
    for wall, a, z in wins:
        carved_window(b, M, wall, L, F, a, z, ww, ww, shutters=False)
    sill_stones(b, M, L, F, 72)
    turn_part(b, H, v0, f0, 90)

    up = V((0, 0, 1))
    wall = -L / 2 - LOG_R  # the front logs' face
    y1 = wall - 1.6  # the porch's front
    # The roof of long boards, out over the porch.
    RM = {**H, "shingle_y": M["roof_board"]}
    half = F / 2 + LOG_R
    yf, yb = y1 - 0.4, L / 2 + EXT + 0.45
    ym, length = (yf + yb) / 2, yb - yf
    gable_roof(b, RM, length, half, top, pitch, "shingle", 0.6, 0.6, heads=False, mat_axis="y", place=lambda g: turn_z(g, 90, (0, ym, 0)))
    z_r = top + half * math.tan(pitch)
    for y in (yf - 0.03, yb + 0.03):
        for s in (-1, 1):
            barge(b, M["carved"], s, y, z_r, pitch, (half + 0.6) / math.cos(pitch), 0.14, -0.1, tooth=0.11, step=0.25)
    towel = [(-0.14, 0.1), (0.14, 0.1), (0.14, -0.36), (0.2, -0.46), (0.14, -0.56), (0.0, -0.76), (-0.14, -0.56), (-0.2, -0.46), (-0.14, -0.36)]
    sun = [(math.cos(math.radians(t)), math.sin(math.radians(t))) for t in range(0, 360, 30)]
    carved(b, towel, (0, yf - 0.08, z_r - 0.04), (1, 0, 0), up, 0.05, M["carved"])
    carved(b, [(u * 0.11, v * 0.11) for u, v in sun], (0, yf - 0.115, z_r - 0.22), (1, 0, 0), up, 0.03, M["paint_red"])
    zl = z_r + 0.19
    b.add(log((0, yf - 0.2, zl), (0, yb + 0.12, zl), 0.14, n=10), M["honey_y"], "root", "ridge")
    carved(b, [(u * 0.75, v * 0.75) for u, v in RIDGE_HORSE], (0, yf - 0.2, zl), (0, -1, 0), up, 0.13, M["honey_z"], "horse")
    # The porch: a plank floor a step up, turned posts under the beams, the gable over them boarded blue with a white sun.
    b.add(box((0, (wall + y1) / 2 + 0.05, (floor - 0.05 - SINK) / 2), (F + 0.06, wall - y1 + 0.02, floor - 0.05 + SINK)), M["planks_x"], "root", "deck")
    n = 16
    for k in range(n):
        w = (F + 0.16) / n
        b.add(box((-(F + 0.16) / 2 + w * (k + 0.5), (wall + y1) / 2, floor - 0.025), (w - 0.012, wall - y1 + 0.12 + 0.02 * (k % 3), 0.05)), M["wood_y"], "root", "board")
    xp, yp, zb = F / 2 - 0.02, y1 + 0.14, top - 0.09
    for x in (-xp, xp):
        keys = [(floor, 0.1), (0.75, 0.1), (0.85, 0.065), (1.0, 0.125), (1.2, 0.135), (1.38, 0.07), (1.46, 0.11), (1.56, 0.07), (1.85, 0.115), (zb, 0.1)]
        b.add(tube([((x, yp, z), r, r) for z, r in keys], sub=1, n=8, ref=V((1, 0, 0))), M["honey_z"], "root", "post")
        b.add(log((x, wall + 0.05, zb), (x, y1 - 0.12, zb), 0.1), M["honey_y"], "root", "beam")
    b.add(log((-half - 0.12, yp, zb), (half + 0.12, yp, zb), 0.1), M["honey_x"], "root", "beam")
    rise = half * math.tan(pitch) - 0.02
    carved(b, [(-half, 0), (half, 0), (0, rise)], (0, yp, top), (1, 0, 0), up, 0.06, M["paint_blue"], "gable")
    carved(b, [(u * 0.3, v * 0.3) for u, v in sun], (0, yp - 0.05, top + 0.62), (1, 0, 0), up, 0.05, M["carved"])
    carved(b, [(u * 0.13, v * 0.13) for u, v in sun], (0, yp - 0.09, top + 0.62), (1, 0, 0), up, 0.03, M["paint_red"])
    # Bath whisks drying on a rail under the beam, on the window's side: the banya's sign.
    rail, zr = yp + 0.02, zb - 0.16
    b.add(log((-0.25, rail, zr), (xp, rail, zr), 0.026, n=6), M["honey_x"], "root", "rail")
    for k, kind in enumerate(("green", "birch", "green", "oak", "green")):
        vanta(b, M, 0.0 + k * 0.42, rail, zr, "vanta_" + kind, 970 + k, length=0.7 + 0.05 * (k % 2), r=0.18, leaves=50, big=1.5 if kind == "oak" else 1.25)
    # A bench under the window, two pails on it.
    b.add(box((0.95, wall - 0.26, floor + 0.42), (1.7, 0.36, 0.06)), M["planks_x"], "root", "bench")
    for x in (0.22, 1.68):
        b.add(box((x, wall - 0.26, floor + 0.195), (0.07, 0.3, 0.39)), M["wood_z"], "root", "bench")
    for x in (0.55, 0.98):
        z = floor + 0.45
        b.add(tube([((x, wall - 0.26, z), 0.11, 0.11), ((x, wall - 0.26, z + 0.22), 0.135, 0.135)], sub=1, n=10, ref=V((1, 0, 0))), M["honey_planks_x"], "root", "tub")
        b.add(ellipsoid((x, wall - 0.26, z + 0.222), (0.115, 0.115, 0.006), n=10, rings=3), M["water"], "root", "tub")
    # The stove's chimney, whitewashed, a cap of stone on it.
    cx, cy, ct = 0.95, 0.75, z_r + 0.5
    b.add(box((cx, cy, ct - 0.9), (0.56, 0.56, 1.8)), M["lime"], "root", "chimney")
    b.add(box((cx, cy, ct - 0.12), (0.66, 0.66, 0.1)), M["lime"], "root", "chimney")
    b.add(box((cx, cy, ct + 0.04), (0.7, 0.7, 0.08)), M["rock"], "root", "chimney")
    b.add(box((cx, cy, ct + 0.09), (0.36, 0.36, 0.05)), M["pane"], "root", "chimney")
    # Split birch stacked along the right wall under the eave, its pale ends out.
    rnd, r = random.Random(73), 0.085
    for j, n in enumerate((12, 11, 12, 10, 7)):
        for k in range(n):
            y = -1.95 + (k + (j % 2) * 0.5) * 2 * r
            z, x = r + j * r * 1.75, F / 2 + LOG_R + 0.03 + rnd.uniform(0.0, 0.03)
            rr = r * rnd.uniform(0.86, 1.0)
            b.add(log((x, y, z), (x + 0.42, y, z), rr, n=6), M["wood_x"], "root", "firewood")
            b.add(tube([((x + 0.415, y, z), rr * 0.88, rr * 0.88), ((x + 0.428, y, z), rr * 0.88, rr * 0.88)], sub=1, n=6, ref=up), M["cut_wood"], "root", "cut")
    barrel(b, M, lambda g: transform(g, lambda p: p + V((F / 2 + 0.55, y1 + 0.35, -0.02))))


BUILDERS = {
    "guard_tent": build_guard_tent,
    "archery_target": build_archery_target,
    "training_tent": build_training_tent,
    "practice_post": build_practice_post,
    "log_house": build_log_house,
    "log_house_small": build_log_house_small,
    "log_house_shingle": build_log_house_shingle,
    "log_house_elder": build_log_house_elder,
    "smithy": build_smithy,
    "tavern": build_tavern,
    "granary": build_granary,
    "barn": build_barn,
    "well_sweep": build_well_sweep,
    "altar": build_altar,
    "pier": build_pier,
    "palisade": build_palisade,
    "palisade_gate": build_palisade_gate,
    "haystack": build_haystack,
    "windmill": build_windmill,
    "windmill_post": build_windmill_post,
    "stable": build_stable,
    "flower_bed": build_flower_bed,
    "flower_bed_long": build_flower_bed_long,
    "cart": build_cart,
    "cart_hay": build_cart_hay,
    "cart_broken": build_cart_broken,
    "cart_burnt": build_cart_burnt,
    "coach": build_coach,
    "coach_bow": build_coach_bow,
    "bell_broken": build_bell_broken,
    "barrel": build_barrel,
    "barrel_stack": build_barrel_stack,
    "guild_fire": build_guild_fire,
    "guild_air": build_guild_air,
    "castle_gate": build_castle_gate,
    "castle_tower": build_castle_tower,
    "duke_hall": build_duke_hall,
    "cave_door": build_cave_door,
    "cellar_door": build_cellar_door,
    "timber_frame_house": build_timber_frame_house,
    "izba": build_izba,
    "wooden_church": build_wooden_church,
    "guild_water": build_guild_water,
    "guild_earth": build_guild_earth,
    "guild_body": build_guild_body,
    "guild_spirit": build_guild_spirit,
    "guild_mind": build_guild_mind,
    "oak_temple": build_oak_temple,
    "chief_hall": build_chief_hall,
    "pirtis": build_pirtis,
    "banya": build_banya,
    "grove_temple": build_grove_temple,
}


# ---------------------------------------------------------------- build and export


def build(bake=True, tex_dir=None, only=None, builder=Builder, picture=None):
    """Returns {name: obj}; each obj gets obj["texture"] = image name when baked. builder, picture: a house look's (looks.py):
    what puts the parts together, and the name of the baked file (one model in `only`)."""
    if bpy.context.object and bpy.context.object.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")
    coll = common.clear_collection(COLL)
    M = materials()
    objs = {}
    for k, name in enumerate(MODELS):
        if only and name not in only:
            continue
        b = builder()
        BUILDERS[name](b, M)
        obj = common.finish_mesh(b, coll, name)
        obj.data.set_sharp_from_angle(angle=math.radians(SHARP.get(name, 60)))
        obj.location = (k * SPACING, 0, 0)
        placed = press_flat(obj, b)
        common.uv_unwrap(obj, b.tags, {tag: ((0, 0, 0), k) for tag, k in BOOST.get(name, {}).items()})
        for v, co in zip(obj.data.vertices, placed):
            v.co = co
        if bake:
            out = tex_dir or bpy.app.tempdir or "/tmp"
            tex = common.bake_texture(obj, os.path.join(out, "%s.png" % (picture or name)), TEX_SIZE.get(name, 1024), name, ao_distance=0.6)
            common.use_baked_material(obj, tex)
            obj["texture"] = tex.name
        objs[name] = obj
    for name, obj in objs.items():
        (x0, x1), (y0, y1), (z0, z1) = trees.extents(obj)
        print("{}: {} verts, {} tris, x {:.2f}..{:.2f}, y {:.2f}..{:.2f}, z {:.2f}..{:.2f} (m)".format(
            name, len(obj.data.vertices), common.tri_count(obj), x0, x1, y0, y1, z0, z1))
    return objs


def export(objs, models_dir=None):
    models_dir = models_dir or os.path.join(REPO, "media", "models", "decor")
    os.makedirs(models_dir, exist_ok=True)
    p = os.path.join(REPO, "tools", "blender", "md3_export.py")
    g = {"__file__": p, "__name__": "md3_export"}
    exec(open(p).read(), g)
    for name, obj in objs.items():
        loc = obj.location.copy()
        obj.location = (0, 0, 0)
        bpy.context.view_layer.update()
        g["export_md3"](obj, os.path.join(models_dir, "%s.md3" % name), 0, 0)
        obj.location = loc
    bpy.context.view_layer.update()


def review(out_dir, objs):
    """Workbench renders of each from the front-left, low (eye height) and from above, framed on its size."""
    os.makedirs(out_dir, exist_ok=True)
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "TEXTURE"
    scene.render.resolution_x, scene.render.resolution_y = 640, 480
    cam = bpy.data.objects.get("village_cam") or bpy.data.objects.new("village_cam", bpy.data.cameras.new("village_cam"))
    if cam.name not in scene.collection.objects:
        scene.collection.objects.link(cam)
    scene.camera = cam
    cam.data.lens = 35
    for name, obj in objs.items():
        (x0, x1), (y0, y1), (z0, z1) = trees.extents(obj)
        size = max(x1 - x0, y1 - y0, z1 - z0)
        target = obj.location + V(((x0 + x1) / 2, (y0 + y1) / 2, max(0.5, (z0 + z1) / 2 * 0.8)))
        for yaw, elev in ((25, 8), (-40, 35), (160, 20)):
            d = V((math.sin(math.radians(yaw)) * math.cos(math.radians(elev)), -math.cos(math.radians(yaw)) * math.cos(math.radians(elev)),
                   math.sin(math.radians(elev))))
            cam.location = target + d * (size * 1.35 + 1.0)
            cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
            for o in objs.values():
                o.hide_render = o is not obj
            scene.render.filepath = os.path.join(out_dir, "{}_{}_{}.png".format(name, yaw, elev))
            bpy.ops.render.render(write_still=True)
            print("review ->", scene.render.filepath)
    for o in objs.values():
        o.hide_render = False


if __name__ == "__main__" and "--" in sys.argv:
    args = sys.argv[sys.argv.index("--") + 1 :]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    only = args[args.index("--only") + 1].split(",") if "--only" in args else None
    exporting = "--export" in args
    tex_dir = os.path.join(REPO, "media", "textures", "decor")
    if exporting:
        os.makedirs(tex_dir, exist_ok=True)
    objs = build(bake=exporting or "--bake" in args or "--review" in args, tex_dir=tex_dir if exporting else None, only=only)
    if "--review" in args:
        review(args[args.index("--review") + 1], objs)
    if exporting:
        export(objs)
