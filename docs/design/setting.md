# Setting

Part of the [design](../design.md): the world in short, the looks of the peoples and of their buildings, the duke's sign.

An almost medieval Baltic Europe, its pagan Baltic tribes in the centre: a land of forests, lakes, bogs, small villages,
hill forts and sacred groves, with the Christian orders pressing in from outside. A third faction, foreign devil
worshippers from the south and east, is the enemy of both and the late game's focus (the user, 2026-12-17). Mythology from three sources: Baltic
folklore, Christian belief and MM-style fantasy of our own making. Small at first: no big cities at the start, a few
villages; towns and castles come later in the game. The world, its peoples, gods and creatures:
[game-lore.md](../game-lore.md) (proposals there until the user confirms them).

Clothing (the user, 2026-12-14): Baltic men wear white linen shirts (the Balts' name comes from "white", baltas).

## Looks of the peoples

A person's look comes from their people (plan [baltic-faces](../plan/solved/baltic-faces.feature.md); the user, 2026-12-17): the
party's portraits, the paper doll's figures, the villagers' portraits and the walkers' 3D models are all built from
the same MPFB bodies, so one place sets it for all four: `PEOPLES` in `tools/blender/models/doll_body.py` (a race mix
and the face targets every face of that people starts from; a face's own targets add to them) and the colouring in
`tools/portraits.py`'s FACES (`villagers.py`'s ROSTER for the villagers). A body that names no people is Baltic, the
game's land; townsfolk of the other peoples name theirs. `portraits.tsv` says each portrait's people; the creation screen offers a character's
homeland's faces first.

| People | Face | Colouring | Dress |
|---|---|---|---|
| Baltic | thin lips and a narrow mouth, a straight, fairly narrow nose, a marked brow, broad high cheekbones; heads from round and broad to long and narrow; a touch of the east (Finno-Ugric) in the mix | fair skin, flaxen to light brown hair (red rare), light eyes: blue, grey, green-grey | men white linen shirts with a woven red trim; women linen and wool dresses in undyed, madder, woad and moss colours |
| Germanic | much like the Balts: a longer, narrower face, a higher, narrower nose with a marked bridge, a stronger chin and jaw, deeper-set eyes, thin lips | fair skin, blonde to red-brown hair, light eyes | the Order's: a white or a dark habit, long for men too, a cowl on the shoulders and the Order's mark on the chest; a churchman tonsured; women a dark veil over a white wimple, or a white linen veil; its knights and men-at-arms: mail and a white surcoat with the dark mark, the men a kettle hat, a white heater shield and a spear (plan [order-commander](../plan/solved/order-commander.feature.md)) |
| Slavic | much like the Balts: a broader, rounder face, wide cheekbones, a shorter nose with a softer, wider tip, a fuller lower face; lips thin to medium | fair skin, light to dark brown hair, grey, blue or brown eyes | linen with red embroidery: a standing collar with the slit beside the throat, the cuffs, the hem; a woven red belt; a married woman's headscarf (mostly red) tied under the chin, a Baltic woman's at the nape (plan women-headdress) |

## The Order's mark

**The Order's mark** (plan [germanic-faces](../plan/solved/germanic-faces.feature.md), our own sign): an upright
cross, its foot longer, in a ring; dark on a white habit, white on a dark one.

## Hair

**Hair** (the user, 2026-12-21: the shell hair looked like glazed clay): hair, beards, brows and lashes are strands,
never a solid shell. Every person made from an MPFB body (portraits, doll figures, villagers, walkers, later NPCs) takes
them from the installed MPFB asset packs (card meshes with an alpha texture, fitted by their `.mhclo`: plans
[mpfb-hair](../plan/solved/mpfb-hair.feature.md), [mpfb-brows-walkers](../plan/solved/mpfb-brows-walkers.feature.md)),
tinted to the face's hair colour, matte (rough, low specular, no sheen). Only what no asset gives may be our own (a
tonsure's cut, stubble painted on the skin, a bald man's fringe), and then it is matte and soft-edged too. A new face
or villager names its hair and beard assets (`hair_asset`, `beard_asset`); its brows and lashes come by sex and brow
thickness (`brows=`, `lashes=` to name its own). The 3D walkers wear the same assets as cards too (the implementer's
choice in plan mpfb-brows-walkers, over matte shells): the engine cuts them out by their texture's alpha (a `.glb`
material of alphaMode MASK); their brows and lashes are baked onto the skin.

Portraits 8 to 15 are Baltic, 16 to 19 Germanic (17 the tonsured Missionary, the default party's), 20 to 23 Slavic.
The variety faces (portraits 0 to 7, the first ones made) have no people: they keep MPFB's old even race mix, pinned,
and stay for variety; the default party does not use them.

## Buildings of the peoples

Villages build as their people do (the user, 2026-12-18, play-test of plan village-props). Mills: a Baltic village's
is a smock mill as in Lithuania (a tapered octagonal tower clad in shingles on a fieldstone base, a cap that turns the
four lattice sails to the wind; decor `windmill`, its sails turn: `windmill_sails` on a line of its own at the same place); the post mill (a plank body turning on one post over a trestle;
decor `windmill_post` with `windmill_post_sails`) belongs to Slavic or Germanic villages; the first stands in Kernavė's Slavic district. Kernavė, the duke's city, has a district per people (Baltic, Germanic, Slavic; the user,
2026-12-20, plan [kernave-districts](../plan/solved/kernave-districts.feature.md)), each built in its people's way:
the Baltic one north and west of the market square with the sacred oak, the Germanic one north of the east road, its
church facing the oak across the square, the Slavic one south-east, on both sides of a lane to its post mill.
A palisade closes round the whole town, from the duke's hill to the duke's hill, with four gates, each with its guard (plan
[kernave-north-wall](../plan/solved/kernave-north-wall.feature.md)): west, south, east, and north on the road to Ritterburg. Inside the
north gate lie the duke's paddock, two Baltic yards (a potter, the duke's horsemen) and two Germanic ones; the hill forts' sides are
turf. Every house has a door: some tell whose it is, the others share a text per people. Medvėgalis (plan
[medvegalis-fort-life](../plan/solved/medvegalis-fort-life.feature.md)) is done the same way: its bailey is shut but for two gates, one to the
village's ramp, one to the ledge road up to the fort; the war horn hangs by the fort's gate, bog iron and charcoal lie by the
smithy and amber on a table before the trader's, of which the town lives; three of the warriors' small horses stand in the bailey.
A shop is found by its **sign** (plan [town-props](../plan/solved/town-props.feature.md)): a post by the door with the trade's
picture hanging from its arm, never letters, for few can read; Balts and Slavs hang the thing itself, the Germanic towns a painted
board. Every open trade, inn and house of worship has one; a house that sells nothing has none. The magic guilds wear their school's sign
on the front instead. On the market squares stand stalls with striped awnings; nobody trades behind them, the trade stays behind the doors.
Houses (plan peoples-houses; the looks are the agent's default): a Baltic one lies low and long, its eaves to the lane, logs under thatch or
shingles, crossed horse heads at both gable ends. The others turn their gable to the lane: a Germanic one
(`timber_frame_house`) is a tall two-storey timber frame, dark beams with lime-white infill, the upper storey jutting
out, a steep red tile roof, a stone chimney; a Slavic one (`izba`) is of logs under a board roof, white carved
gable boards and window surrounds, blue shutters, a carved porch, one horse's head on the ridge. The Christian church
of a town outside the Order's lands (`wooden_church`) is of tarred planks: a bell tower with a spire and a cross over
its door, the nave, a chancel. In the Order's lands it is of dark red brick (`stone_church`, plan stone-church; the look is
the agent's default): a massive tower and high stepped gables with whitewashed blind niches, buttresses, tall pointed
windows, red tiles, the Order's shield (its mark, dark on white) over the door. Yards for `decor.py place`: `germanic_yard`, `slavic_yard`.
**New and old** (the user, 2026-12-26; plan [house-looks](../plan/solved/house-looks.feature.md)): not every townsman keeps his house well. Every
people has houses of fresh honey-coloured wood under a new roof and of grey weathered wood under a mossy one, painted and bare, in every
town: 40 % new and painted, 20 % new and bare, 20 % old and never painted, 20 % old with the paint of long ago, pale, cracked
and flaked. Fresh paint is on new houses only. So the wood no longer tells the people, the shape and the paint do: the Balts paint shutters and
some of the horse heads in earthy red, ochre and a coastal blue; the Slavs in brighter blue, green or red beside white carving; the Germans' paint is the
limewash, white (bare), ochre or red, in the old ones stained and fallen off near the ground. Next neighbours differ; a granary,
barn or stable is as old as its house; a known owner's house fits them: the elder's, the taverns, merchants and traders new, the old widow's and
Gedvydė's old. Guilds, halls, churches, castles, mills and bathhouses keep their one look. `tools/map/house_looks.py` gives out the looks.
Each has a second shape and outbuildings of its own (plan peoples-outbuildings; the looks are the agent's default): Germanic a low
`timber_frame_cottage`, its eaves to the street (craftsmen), a `merchant_house` of three storeys with a hoist in its gable (the
square), a stable, a tithe barn on a brick foot (`barn_germanic`), a brick `storehouse_germanic` with stepped gables; Slavic a longer izba with a yard gate (`izba_long`),
the izba's paint also green or red, a stable under a blue gable, the storehouse on posts (`ambar`). Each stands with its front where
the building it takes the place of has it, so a map swaps the id. Baltic towns keep `stable`, `barn`, `granary`.
A Slavic boyar's fortress (plan slavic-kremlin): a kremlin of logs on a turfed earth rampart, its wall roofed over a
gallery, eight-sided towers under tent roofs, one gate with an icon over it; in it the boyar's terem (two storeys of
honey logs, a taller tower, barrel gables) and a church of five shingled onion domes. Placed by `decor.py place`
(set `slavic_kremlin`).
The Order builds its castles of dark red brick on a fieldstone foot (plan order-castle; the looks are the agent's default): a net of
burnt black bricks in the walls, white plaster in blind pointed arches and friezes, steep red tile roofs, stepped gables, the Order's
mark on a white shield over the gate and the hall's door. Its pieces (`order_wall`, `order_tower`, `order_gate`,
`order_convent`) build every Order castle; the first as a set for `decor.py place`: `order_castle`.
The duke's castle in Kernavė (the user, 2027-01-01; plan duke-stone-castle) is the seat of the highest rank in the land and looks it: its buildings
of fieldstone and brick, its keep (28 m) taller than every church and kremlin tower, while its ring on the hilltop stays a wooden palisade. Not
the Order's look (the agent's default): warm red brick on a high stone base, round arches and round towers, white bands, roofs glazed in the duke's
red and yellow, his sign over the gate and the hall's door, his banners. Timber towers (`castle_gate`, `castle_tower`) are for a bajoras.
Set `duke_castle`.
The Order's town Ritterburg (plan order-town; the layout is the agent's choice) is laid out by the cord: a rectangle of the same
brick wall with corner towers and three gates, one street from the south gate over the market square to the north gate and the
castle's rise, the church on the square with its chancel to the east; timber-framed houses in three limewashes (white, ochre,
red: `timber_frame_house`, `_ochre`, `_red`). Its Baltic village lies outside the wall, the oak on its green felled.
Its quarters (plan [ritterburg-quarters](../plan/solved/ritterburg-quarters.feature.md); the agent's choices): inside the wall every
building is Germanic; on the square a market of five stalls and the market cross, the Order's mark in stone; three merchants'
houses on its west side; the craftsmen in low cottages under the west wall, the tanners' yard among them; a smith's yard under the
east wall; the tithe barn and store in a yard of their own; the brothers' herb garden north of the church; in the south-east a lane
of gardens, two cottages and the brothers' lindens. Every garden is closed by boards or rails and has one way in; every house has a door that answers. The
Balts sell eggs and mushrooms at tables outside the east gate.
Guild houses (the user saw the looks 2026-12-22, no objection; plan guild-houses): Baltic, one model per school in every
town; the five new ones wear the spellbook's school sign on the front, in the school's colour, and tell the school by their shape. Water: a well and
blue cloth drying, blue wave boards along the eaves (it stands by water where there is some). Earth: half sunk in the ground, a turf
roof down to the grass, stone round the door. Body: herbs drying in rows under a deep eave, herb beds. Spirit: a roof
steep as a spire, a gold sun, carved roofed poles with ancestors' faces along the way in. Mind: a low quiet house in a yard shut
off by a wall, the gate its door. Fire (a stone plinth, flames, a sun) and Air (a tower with chimes and a vane) are older.

## The duke's sign

**The duke's sign** (the user, 2026-12-20; plan [leitis-gear](../plan/solved/leitis-gear.feature.md)): yellow on red,
a mix of Baltic (the duke's people) and Roman (the origin of nobility), as the real Columns of Gediminas are partly
Roman: a Baltic sign joined with a Roman form. Our own, not a real coat of arms. On the Leitis's surcoats and shields
and the duke's banners. Three sketches in `tools/textures/duke_sign.py` (a gate with the sun wheel, a standard, a column); the
gate is worn (its `CHOSEN`; the user, 2026-12-23).
