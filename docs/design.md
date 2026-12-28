# Design

What the game is, and the decisions taken so far. The source of truth for design questions: a draft plan that
changes a decision here changes this doc in the same commit. Open questions are listed at the end; the user answers
them (a grill-me session), then the answer moves up into its section.

## Pillars

A first-person party RPG in the spirit of Might and Magic 6, 7 and 8: a wide world to walk, towns full of trainers and
shops, dungeons under it, a party that grows from four nobodies into heroes. Our own world, names, story, art and
music: the series is the inspiration for the feel and the systems, never a source of content.

A tribute, not a continuation and not a copy: the readme and the credits say "inspired by Might and Magic", nothing
more; the name is never used in the game. From MM we take systems (attributes, skill ranks, magic schools, alchemy by
mixing, building screens, travel), never its named lore (its peoples, gods, villains, places, story).

* **A party of four, in first person.** The player leads four characters; the view is their shared eyes. Each has a
  class, stats, skills, gear and a portrait.
* **Real time, or turn by turn.** The world runs in real time; a key switches combat to turns, the monsters waiting
  while each character acts, and back.
* **Outdoor and indoor maps.** Open outdoor regions (terrain, towns, roads, water) and indoor maps under them
  (dungeons, caves, castles, houses), entered through doors and stairs.
* **3D monsters.** Monsters are animated 3D models, not sprites: the dungeon-crawl models first (MD3), new ones from
  Blender. Every new animated model is a skinned `.glb` (rule of 2026-12-15;
  [modeling.md](modeling.md#skeletal-models)).

## Art

dungeon-crawl's lighting: per-pixel point lights, normal maps on every surface, metal highlights, shadows. Never
toon shading or ink outlines (removed from the engine). Outdoors adds a sun and sky (plan outdoor-lighting).

## Setting

An almost medieval Baltic Europe, its pagan Baltic tribes in the centre: a land of forests, lakes, bogs, small villages,
hill forts and sacred groves, with the Christian orders pressing in from outside. A third faction, foreign devil
worshippers from the south and east, is the enemy of both and the late game's focus (the user, 2026-12-17). Mythology from three sources: Baltic
folklore, Christian belief and MM-style fantasy of our own making. Small at first: no big cities at the start, a few
villages; towns and castles come later in the game. The world, its peoples, gods and creatures:
[game-lore.md](game-lore.md) (proposals there until the user confirms them).

Clothing (the user, 2026-12-14): Baltic men wear white linen shirts (the Balts' name comes from "white", baltas).

### Looks of the peoples

A person's look comes from their people (plan [baltic-faces](plan/solved/baltic-faces.feature.md); the user, 2026-12-17): the
party's portraits, the paper doll's figures, the villagers' portraits and the walkers' 3D models are all built from
the same MPFB bodies, so one place sets it for all four: `PEOPLES` in `tools/blender/models/doll_body.py` (a race mix
and the face targets every face of that people starts from; a face's own targets add to them) and the colouring in
`tools/portraits.py`'s FACES (`villagers.py`'s ROSTER for the villagers). A body that names no people is Baltic, the
game's land; townsfolk of the other peoples name theirs. `portraits.tsv` says each portrait's people; the creation screen offers a character's
homeland's faces first.

| People | Face | Colouring | Dress |
|---|---|---|---|
| Baltic | thin lips and a narrow mouth, a straight, fairly narrow nose, a marked brow, broad high cheekbones; heads from round and broad to long and narrow; a touch of the east (Finno-Ugric) in the mix | fair skin, flaxen to light brown hair (red rare), light eyes: blue, grey, green-grey | men white linen shirts with a woven red trim; women linen and wool dresses in undyed, madder, woad and moss colours |
| Germanic | much like the Balts: a longer, narrower face, a higher, narrower nose with a marked bridge, a stronger chin and jaw, deeper-set eyes, thin lips | fair skin, blonde to red-brown hair, light eyes | the Order's: a white or a dark habit, long for men too, a cowl on the shoulders and the Order's mark on the chest; a churchman tonsured; women a dark veil over a white wimple, or a white linen veil; its knights and men-at-arms: mail and a white surcoat with the dark mark, the men a kettle hat, a white heater shield and a spear (plan [order-commander](plan/solved/order-commander.feature.md)) |
| Slavic | much like the Balts: a broader, rounder face, wide cheekbones, a shorter nose with a softer, wider tip, a fuller lower face; lips thin to medium | fair skin, light to dark brown hair, grey, blue or brown eyes | linen with red embroidery: a standing collar with the slit beside the throat, the cuffs, the hem; a woven red belt; a married woman's headscarf (mostly red) tied under the chin, a Baltic woman's at the nape (plan women-headdress) |

**The Order's mark** (plan [germanic-faces](plan/solved/germanic-faces.feature.md), our own sign): an upright
cross, its foot longer, in a ring; dark on a white habit, white on a dark one.

**Hair** (the user, 2026-12-21: the shell hair looked like glazed clay): hair, beards, brows and lashes are strands,
never a solid shell. Every person made from an MPFB body (portraits, doll figures, villagers, walkers, later NPCs) takes
them from the installed MPFB asset packs (card meshes with an alpha texture, fitted by their `.mhclo`: plans
[mpfb-hair](plan/solved/mpfb-hair.feature.md), [mpfb-brows-walkers](plan/solved/mpfb-brows-walkers.feature.md)),
tinted to the face's hair colour, matte (rough, low specular, no sheen). Only what no asset gives may be our own (a
tonsure's cut, stubble painted on the skin, a bald man's fringe), and then it is matte and soft-edged too. A new face
or villager names its hair and beard assets (`hair_asset`, `beard_asset`); its brows and lashes come by sex and brow
thickness (`brows=`, `lashes=` to name its own). The 3D walkers wear the same assets as cards too (the implementer's
choice in plan mpfb-brows-walkers, over matte shells): the engine cuts them out by their texture's alpha (a `.glb`
material of alphaMode MASK); their brows and lashes are baked onto the skin.

Portraits 8 to 15 are Baltic, 16 to 19 Germanic (17 the tonsured Missionary, the default party's), 20 to 23 Slavic.
The variety faces (portraits 0 to 7, the first ones made) have no people: they keep MPFB's old even race mix, pinned,
and stay for variety; the default party does not use them.

### Buildings of the peoples

Villages build as their people do (the user, 2026-12-18, play-test of plan village-props). Mills: a Baltic village's
is a smock mill as in Lithuania (a tapered octagonal tower clad in shingles on a fieldstone base, a cap that turns the
four lattice sails to the wind; decor `windmill`, its sails turn: `windmill_sails` on a line of its own at the same place); the post mill (a plank body turning on one post over a trestle;
decor `windmill_post` with `windmill_post_sails`) belongs to Slavic or Germanic villages; the first stands in Kernavė's Slavic district. Kernavė, the duke's city, has a district per people (Baltic, Germanic, Slavic; the user,
2026-12-20, plan [kernave-districts](plan/solved/kernave-districts.feature.md)), each built in its people's way:
the Baltic one north and west of the market square with the sacred oak, the Germanic one north of the east road, its
church facing the oak across the square, the Slavic one south-east, on both sides of a lane to its post mill.
A palisade closes round the whole town, from the duke's hill to the duke's hill, with four gates, each with its guard (plan
[kernave-north-wall](plan/solved/kernave-north-wall.feature.md)): west, south, east, and north on the road to Ritterburg. Inside the
north gate lie the duke's paddock, two Baltic yards (a potter, the duke's horsemen) and two Germanic ones; the hill forts' sides are
turf. Every house has a door: some tell whose it is, the others share a text per people. Medvėgalis (plan
[medvegalis-fort-life](plan/solved/medvegalis-fort-life.feature.md)) is done the same way: its bailey is shut but for two gates, one to the
village's ramp, one to the ledge road up to the fort; the war horn hangs by the fort's gate, bog iron and charcoal lie by the
smithy and amber on a table before the trader's, of which the town lives; three of the warriors' small horses stand in the bailey.
A shop is found by its **sign** (plan [town-props](plan/solved/town-props.feature.md)): a post by the door with the trade's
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
**New and old** (the user, 2026-12-26; plan [house-looks](plan/solved/house-looks.feature.md)): not every townsman keeps his house well. Every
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
A Slavic prince's fortress (plan slavic-kremlin): a kremlin of logs on a turfed earth rampart, its wall roofed over a
gallery, eight-sided towers under tent roofs, one gate with an icon over it; in it the prince's terem (two storeys of
honey logs, a taller tower, barrel gables) and a church of five shingled onion domes. Placed by `decor.py place`
(set `slavic_kremlin`).
The Order builds its castles of dark red brick on a fieldstone foot (plan order-castle; the looks are the agent's default): a net of
burnt black bricks in the walls, white plaster in blind pointed arches and friezes, steep red tile roofs, stepped gables, the Order's
mark on a white shield over the gate and the hall's door. Its pieces (`order_wall`, `order_tower`, `order_gate`,
`order_convent`) build every Order castle; the first as a set for `decor.py place`: `order_castle`.
The Order's town Ritterburg (plan order-town; the layout is the agent's choice) is laid out by the cord: a rectangle of the same
brick wall with corner towers and three gates, one street from the south gate over the market square to the north gate and the
castle's rise, the church on the square with its chancel to the east; timber-framed houses in three limewashes (white, ochre,
red: `timber_frame_house`, `_ochre`, `_red`). Its Baltic village lies outside the wall, the oak on its green felled.
Its quarters (plan [ritterburg-quarters](plan/solved/ritterburg-quarters.feature.md); the agent's choices): inside the wall every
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

**Ritterburg's people** (plan [order-commander](plan/solved/order-commander.feature.md); names but Konrad's and all
characters are the agent's): in the castle's hall (`commander_hall`, the convent house's door) the commander Konrad von
Wolfsee, who understands Germanic only, and his scribe Brother Ludger, who speaks the Olden tongue and tells a party
without Germanic where to learn it. Five men-at-arms at the castle's gate and yard and the south and east gates; nine
townsfolk in the streets, who speak only Germanic; outside the walls four of the conquered Balts, who speak only Baltic.
All walkers stand under the town's law: attack one and all fight, the men-at-arms among them.
By the church walk two of the Order's monks (plan [monk-walker](plan/solved/monk-walker.feature.md)): Brother Anno,
tonsured, a grey-brown habit with the white mark and a rope belt, and the novice Kuno, blonde, the same habit without the
mark. Both speak the Olden tongue.

**Ritterburg's church and trades** (plan [order-shops](plan/solved/order-shops.feature.md); names, stock and prices the agent's):
the church (Father Gerold, Germanic and Latin; heals 50, donation 50, teaches what a church does), and in the square's and
the main street's houses four traders who speak Germanic and the Olden tongue: Ambrosius the scrivener (a spell book of
every normal spell of the elemental and self schools, two of each, and of every expert and master one, one of each, to anyone: the Order keeps no guilds; a book still
needs the school's skill, letters and Latin), Kunigunde's inn the Crossed Keys (food 10 gold for 10 days, bed 8, disarm traps), the
merchant Dieter (potions, clothes, jewellery, prayer books; identify item), the armourer Reinhold (crossbows, plate, the
knight's plate, mail hauberks; repairs and buys armour and bows; teaches crossbow, heavy armour and shield, the
only teacher of the three). None rests on the seventh day, as no shop does.

**The duke's sign** (the user, 2026-12-20; plan [leitis-gear](plan/solved/leitis-gear.feature.md)): yellow on red,
a mix of Baltic (the duke's people) and Roman (the origin of nobility), as the real Columns of Gediminas are partly
Roman: a Baltic sign joined with a Roman form. Our own, not a real coat of arms. On the Leitis's surcoats and shields
and the duke's banners. Three sketches in `tools/textures/duke_sign.py` (a gate with the sun wheel, a standard, a column); the
gate is worn (its `CHOSEN`; the user, 2026-12-23).

## First map

The first playable is one outdoor region and one small indoor map, played as an introduction (a tutorial in all but
name):

* A small village at a forest's edge, where people forage, pick mushrooms and berries, and hunt.
* Easy quests: gather mushrooms, berries and herbs; clear the rats from a barn or granary.
* Enemies: rats and bats, the dungeon-crawl models (`rat`, `bat` and their stronger textures). Wolves deep in the forest,
  off every early path (plan wolves).
* A small indoor map (a cellar or a cave) for the bats: the bat cave (plan bat-cave, `content/maps/dungeons/bat-cave/`), its
  mouth in the rock outcrop at the hill fort's west foot, a plank door in the rock that shows inside too (plan
  cave-doors; a still model, no opening clip: the user, 2026-12-15); a passage down into a chamber of bats, a low crawl to a
  lower chamber of giant bats, a nook at the dead end for the quest's reward.

The user, 2026-12-13 (plan village-map): buildings MM's way, solid exteriors whose door opens a building screen, no
walk-in interiors. Around the village: a small lake and a river, fields and barns, a hill fort, a sacred grove, and a
larger forest with a small bog inside. The region is Pagirys, the village Laumkiemis. The new game starts in the
village. The models come first (village-buildings, forest-flora), then the map; its people, trade, foraging, the bat
cave and the quests are drafts that need it (bat-cave, foraging, village-npcs, village-shops, village-quests; the
quests also monster-combat). At the grove's north edge stands the village's temple of the old gods (the user, 2026-12-22;
plan [grove-temple](plan/solved/grove-temple.feature.md)), a round room of oak trunks in a ring of columns: Girdvainis the
vaidila heals the party for 40 gold, takes donations of 20 and teaches what a temple teaches
(Links, Church and temple); no membership.
The village's yard (plan [laumkiemis-yard](plan/solved/laumkiemis-yard.feature.md); the agent's choices): the road of the start runs on to the
pier, where Gaudrimas has two log boats and a net rack; five kitchen gardens of split rails behind the houses, one way into each; the
stable with horses at its rail and the coach beside it, behind the start's back; signs at the stable, the tavern and the smithy; Linas has a
little sister, Eivilė. The hill fort's sides are turf, rock shows at the bat cave and in small patches.

## Alchemy

Foraged things (mushrooms, berries, herbs, roots) are reagents from the start, not only quest items: alchemy turns them
into potions, simple ones first, better ones later. Not the focus of the first map, but the items it gives are real
reagents. The mixing rules (the user, 2026-12-20; plans [alchemy-base](plan/solved/alchemy-base.feature.md),
[alchemy-elements](plan/solved/alchemy-elements.feature.md), [alchemy-grey](plan/solved/alchemy-grey.feature.md),
[alchemy-grandmaster](plan/alchemy-grandmaster.feature.draft.opus.md), [weapon-oils](plan/solved/weapon-oils.feature.md)):
five basic colours, after printer ink, each from a reagent in an empty bottle by anyone, no skill: sky-blue (the Essence of
magic), rose (the Essence of health), yellow (the Essence of poison: an element, no use alone), white and dark (the polarity). A raw essence drunk restores 3 mana or health, whatever its power. An
essence with white protects or cures, with dark harms or arms (health + white: a Healing potion, magic + white: a
Mana potion, yellow + white: an antidote; yellow + dark: a poison
oil for weapons, a few minutes of poison damage). Mixing two potions needs Alchemy; a table `alchemy.tsv` (input1,
input2, result, rank) says every mix. The empty bottle: a glass bottle sold only by shops; a drinker with Alchemy at
expert or above keeps it, careful with potions, anyone else breaks it. Held item dropped on another in the grid. A
potion's power comes from the brewer's Alchemy power, their level x its rank's factor (1, 2, 3, 5): e.g. a Healing potion +5
health, +1 per 2 power; the two power rules: The elements, below.
The same potion on itself does nothing, it is one potion in two bottles: refused with a message, both kept (the user,
2026-12-26).
A wrong mix explodes, MM's way: inputs lost, the brewer hurt by the tier. White + dark makes grey, at master alone
(below, it explodes): grey with an essence gives effects over time, grey + sky-blue mana regeneration, grey + rose
health regeneration, for a while (Grey potions, below). A grandmaster alchemist remembers each pair that exploded in their hands
since reaching grandmaster and refuses it after (the first try still explodes).

**The base rules as built** (plan alchemy-base, the agent's choices, open to change). The reagents per colour:
sky-blue from bilberries and linden blossom, rose from lingonberries, St John's wort and chanterelles, yellow from fly
agaric and wormwood, white from snowdrops, dark from nightshade (two new reagents: snowdrops in the forest between the
river and the bog, nightshade at the bog's edge). Drunk alone, white and dark do nothing but a message ("it tastes of
nothing", "it burns the throat"); yellow poisons the drinker. A held reagent or potion dropped on an empty bottle or a
potion in a character's grid is brewed by that character (any other drop on an item is no room, as before); the
result takes the target's cell, the drop's message names it ("Rūta brews the Healing potion"); an unconscious one
cannot brew. A fighter with no Alchemy brews colours all the same, of the reagent's power alone, their
effects flat; a bought or found one has its row's fixed power (potions.tsv `power`: the Healing and Mana potions 10,
so +10 as before). The Mana potion: +5 mana, +1 per 2 power. The item box shows "Power: N". The explosion's damage by
the higher input's tier, physical, no resistance: a reagent, the bottle or a colour 2d4; a normal mix (or a potion no
row makes, as the Potion of might) 4d6; expert 6d8; master 10d10; grandmaster 20d10 (it can kill). The bottle an
expert keeps goes back where the potion was (else the first free cell; none: lost). The herb woman sells 12 bottles.
The look (the user, 2026-12-20): the empty bottle is the basic one; every potion is the same bottle with its coloured
liquid inside.

**The elements** (the user, 2026-12-22; plan [alchemy-elements](plan/solved/alchemy-elements.feature.md)). Five
elements now, fire, air, water, earth, body (the poison resistance later), no reagents of their own: colours mix as
printer ink. The rows (the mapping, the ranks, all numbers and prices the agent's, open to change):

| Essence | Colour | Mix | Rank | with white (expert) | with dark (expert) |
|---|---|---|---|---|---|
| fire | orange | rose + yellow | normal | Potion of fire resistance | Fire oil |
| earth | green | sky-blue + yellow | normal | Potion of earth resistance | Earth oil |
| body | violet | rose + sky-blue | normal | Potion of body resistance | Body oil |
| water | turquoise | green + sky-blue | expert | Potion of water resistance | Water oil |
| air | indigo | violet + sky-blue | expert | Potion of air resistance | Air oil |
| health | rose | a reagent | none | Healing potion (normal) | Wasting oil |

No row yet, they explode: yellow-green (green + yellow), kept for the poison resistance; sky-blue + dark, a mana drain
once monsters have mana. Drunk alone, an element's essence does nothing but a message. Only the grandmaster's
potions will be all black or a glowing black (the look open).

* **Power** (the user): a reagent has a power of its own (reagents.tsv `power`; the basic ones 1, stronger ones come
  with later regions). In a bottle: the brewer's Alchemy power + the reagent's. Two potions mixed: MAX(the brewer's
  Alchemy power, (power 1 + power 2) / 2), rounded down (the agent's).
* **Timed potions** last 30 game minutes a power (the user; tuned later). A resistance potion: + 5, + 1 per 2
  power, to its resistance; the Potion of might: + 5 might (a bought one's power is 10, 5 hours; one from an old save
  has none and lasts as power 1). Their bottle shows on the portrait, "Potion of might ends" when over. The same
  resistance from a spell and a potion does not add up: the stronger counts, the other goes on under it. The same
  potion drunk again replaces the first, a weaker one too (the agent's, as a spell cast again).
* **The elements' oils** are weapon oils as the Poison oil, the same numbers and length, damage of their element.
* **The Wasting oil** (rose + dark; the user: dark is damage, a sort of poison, a negative regeneration): the coated weapon's
  hit is no stronger, but the monster loses 1 health, + 1 per 10 of the oil's power, every 3 seconds for 30 (the
  agent's numbers). A new hit renews it, never adds up: the stronger amount stays, the ticks keep their time. It is a
  poison: the poison resistance cuts it, down to 1 a tick; the immune (ooze, bog ghost) do not waste. A death by it is a
  kill as any: experience, corpse, message. No one turns on the party for a tick. In turn mode it runs with the world,
  in the monsters' walk phase. The monster flashes at each tick, its info names it "Wasting" to who sees its states.
  It is kept with the map over a trip and in a save (a monster's wounds are not, as before).

**The master potions** (the user, 2026-12-22; plan [alchemy-master](plan/solved/alchemy-master.feature.md); the names, mixes and
numbers the agent's, open to change). Each a mix at master; the first four timed as every timed potion:

| Potion | Mix | Does |
|---|---|---|
| Potion of the falcon | fire + air | attack + 5, + 1 per 2 power, blows and shots, as Bless |
| Potion of the bear | fire + body | damage + 2, + 1 per 4 power, blows and shots |
| Potion of oak bark | earth + body | armour class + 5, + 1 per 2 power, as Stone Skin |
| Potion of steam | the fire and the water resistance potions | both resistances + 5, + 1 per 2 power |
| Tempering oil | fire + water | hardens an item for good |

* The same effect from a spell and a potion: the stronger counts, as with the resistances.
* **Hardening**: the Tempering oil dropped on a weapon, a piece of armour, a ring or an amulet, worn or in the grid, is used
  up; the info box says "Hardened". When a hit would break it (Broken items, [Items](#items)) it stays whole 80 % of
  the time. A broken or already hardened item, or an unconscious hand, refuses; nothing is lost. Drunk it does nothing.
* Skaistė, the charm seller in Kernavė, has two Potions of the falcon and two of oak bark (power 20), for a party with no
  master yet. Milda in Medvėgalis trains the master's rank; a Herbalist's class allows it once promoted.

**Grey potions** (the user, 2026-12-20; plan [alchemy-grey](plan/solved/alchemy-grey.feature.md); the names and numbers the
agent's, open to change). White + dark = the Grey potion, at master; alone it only tastes of ash. Its mixes, at master too:

| Potion | Mix | Does |
|---|---|---|
| Potion of slow healing | grey + rose | health back over time |
| Potion of the deep well | grey + sky-blue | mana back over time |

* 1 health or mana, + 1 per 10 power, every 10 game minutes, for 10 game minutes a power (not a timed potion's 30): 3 a time and
  60 in all at power 20. Also over a rest and on the road; it can wake an unconscious one; nothing past the maximum.
* Slow Mending and the slow healing do not add up: at every tick the stronger counts, and the one that lasts longer goes on
  alone. The same potion again replaces the first.
* Grey + yellow and grey + an element explode until the user wants them (open question 4).
* The Grey potion is never found or sold (only a master can use it, and it must not pass for a master's potion in Milda's
  quest); the two others are found as the other master potions are, no shop has them.

The bottles' necks tell the kinds apart beside the liquid's colour (plan alchemy-grey): milky glass on the resistances, black
on the oils, ash grey on the grey three, indigo on the falcon, leaf green on the oak bark, plain green glass on the others.

**Weapon oils** (the user, 2026-12-20; plan [weapon-oils](plan/solved/weapon-oils.feature.md); the numbers the agent's,
open to change). An essence mixed with the dark potion arms: yellow + dark = Poison oil, Alchemy at normal. Held and
dropped on a weapon, in the grid or worn, it coats it and is used up; every hit with it, a bow's or a crossbow's shot
too, does extra damage of the oil's type, a part of its own beside the physical and an enchantment's, cut by the
monster's resistance ("Darius hits Giant rat for 9: 5 physical, 4 poison"). Poison oil: 2, + 1 per 5 power
(`potions.tsv`'s `coat` columns). It lasts 60 game minutes, + 10 a power (a game minute is a real second: 1 to 9 real
minutes); a new coat replaces the old one. The weapon shows a drop of the oil's colour in its corner, its info box
the damage and the time left; a message says when it wears off. A broken weapon is not oiled, a worn-off or a broken
one adds nothing. An oil dropped on the doll beside the weapon is drunk: the Poison oil poisons, the others only burn the throat. Saved with the weapon.

**Foraging** (plan foraging, 2026-12-15; the agent's choices, open to change). A region's `forage ITEM X Z [count N]
[radius METRES]` lines put reagents where they grow, spread round the point as a monster group; each spot is drawn
as its reagent's plant (reagents.tsv's `plant`, a decor row `plant_<id>`, walked through). Within 2.5 m and 60
degrees of the look (or 1 m, any way) the message line says "Chanterelles: Space to pick"; Space, F or a click on it
picks it: the item goes to the selected character's grid, else the next one's with room ("Darius picks
Chanterelle"; "No room for the Chanterelle", the plant stays). Picked, it is gone, remembered per
map and saved, until the region's [reset](#reset). Pagirys: chanterelles and fly agaric in the forest, bilberries and lingonberries at the bog's edge,
St John's wort and wormwood by the fields, linden blossom under the village's lindens.

**Foraging is a knowledge**, not a skill (the user, 2026-12-15; plan
[foraging-knowledge](plan/solved/foraging-knowledge.feature.md)): no levels, no ranks. The party picks while a
conscious member knows it; without, the hint says "Chanterelle: nobody in the party knows how to pick it" and Space
says "Nobody in the party knows how to forage the Chanterelle", the plant stays. Every herbalist knows it from birth
(knowledge.tsv's `start` names a tier 1 class too); a party without one learns it from Žieda the herb woman (150 gold,
the selected one). Why: in MM6-8 alchemy is strong until about level 20 and then fades; two levelled skills for the
same reagents (foraging and alchemy) are too much, one purchase that pays off early fits that arc. Rarer reagents in
later regions need nothing more: a harder one is placed harder to reach, not gated by a level.

## Party

Decided in a grill (2026-12-11; plan party-stats). The numbers (bases, gains, thresholds, costs) are table data
(`content/tables/`), balanced there, not here; two are code constants: the experience a level needs,
1000 x (L - 1) x L / 2 for level L (`experienceFor`), and the training price ([Levels](#party), `TRAINING_PRICE`).

**Four characters, fixed** (MM6's way): made at the start, the party for the whole game, no hiring or dismissing them. Hired
help beside them, MM's way (the user, 2026-12-20; plan [hirelings](plan/solved/hirelings.feature.md)): two
hireling slots, a one-time fee and a share of the gold found, a bonus by profession (a skill, a spell, food, travel);
quest followers (craftsmen walked to a site) without limit, bonus or share ([Hired help](#hired-help)). All human: no races. A character: name, portrait, class and its promotion tier,
sex (the portrait's, read-only: picks the voice and how a class or title reads; no effect on the numbers). A portrait
step on the creation screen draws a random name of that sex from `names.tsv`, none another member has (the player may
type over it). Names are not unique (the user, 2026-12-15): a
character, a villager and anyone else may share one; Lithuanian names, UTF-8.

**Classes with promotions** (MM6/7's way), five, each from a homeland whose names it takes (the user, 2026-12-17;
plan [class-homelands](plan/solved/class-homelands.feature.md); lore: [game-lore.md](game-lore.md#classes-and-homelands)):
Fighter (any land, the player picks Baltic, Germanic or Slavic; the best melee, heavy armour, no magic) → Champion →
Paladin / Leitis; Hunter (Slavic; bow, light armour, a little Air and Earth) → Tracker → Warden of the Order /
Girinis; Missionary (Germanic, the priest; Spirit, Mind, Body) → Cleric → Inquisitor / Vaidila (f. Vaidilutė);
Sorcerer (Baltic, one name for both sexes; Fire, Air, Water, Earth) → Elementalist → Magus / Raganius (f. Ragana);
Herbalist (Baltic, druid-like, alchemy and foraging; Body, Earth, a little Water) → Alchemist → Master Alchemist /
Žiniuonis (f. Žiniuonė). Two promotions each: the second tier by a quest ([Quests](#quests), Promotions; the givers live in the three regions of the duke's errand,
the Missionary's in Kernavė's church), the third follows the party's path, its
Christian name the Order's word, its Pagan name a Baltic one. The Missionary's third: the
fort's church dressed by the path, crosses and a priest or Baltic signs, an eternal fire and a Krivis (plan
[fort-temple](plan/fort-temple.feature.draft.opus.md)). The Fighter's third is more than a name (the user, 2026-12-17; plan
[tier3-perks](plan/solved/tier3-perks.feature.md)): the Paladin gains mana (by personality), Spirit, Mind, Body and Light to
expert and +5 heavy armour; the Leitis no magic, more health a level (8, the Paladin 6), +5 spear, medium armour and shield. A **skill
bonus** (`classes.tsv` `skill_bonus`) raises the level every effect reads, shown as "4 +5" on the Skills page; it does
nothing on a skill not known, and the trainers' level checks and the price of the next level do not count it. A change of class
counts its health and mana over all the levels at once (MM's). A character's homeland
shows on its Stats page; a portrait step draws a name of its sex and homeland.

**The path** (the user, 2026-12-15; MM7's way): midgame the whole party makes one story choice, the Christian path or
the Pagan path. It is made by an oath before one of two lords, after the raid on the party's fort (the user, 2026-12-26;
[game-lore.md](game-lore.md#vilkakalnis), plan [path-envoys](plan/path-envoys.feature.draft.opus.md)), and cannot be changed. The Christian path leans on the self schools (spirit, mind, body) and Light. The
Pagan path leans on the elemental schools (fire, air, water, earth) and Dark, the old gods' school (not Velnias's: the
pagans worship Perkūnas). Light and Dark are MM's names here; the placeholders are "holy" and "dark elemental", real
names later (the user, 2026-12-17). Every character's third
promotion follows the party's path. The path gates:
* Normal and expert ranks of every magic school are open before the choice.
* Master: every magic school (Light and Dark aside) has two master teachers, one on each path, and each teaches only a
  party on its own path: before the choice, or to the other path's party, the master refuses and says why. No
  master rank before the choice. The pagan masters of the self schools come from their
  patrons (Laima, the žyniai, the herb women); the monks have studied the elements up to master on their own
  (the user, 2026-12-15).
* Grandmaster of an elemental school is taught only to a party on the Pagan path, grandmaster of a self school only to
  one on the Christian path. Class maximums still apply to every rank.
* Weapon, armour and misc skill teachers ignore the path: every rank, grandmaster included, is taught to either path and
  before the choice, as far as the character's class and promotions allow (the user, 2026-12-15).
* Light and Dark are learned only after the third promotion: Light on the Christian path, Dark on the Pagan path,
  never both.
* Built (plan [path-choice](plan/solved/path-choice.feature.md); the agent's choices): the party's path is none until a
  quest with the reward `path christian|pagan` (quests.tsv) sets it, once; the reputations move with it. Such a quest is
  not offered, and not rewarded, to a party that has a path. A talk file's master of an elemental or a self school names
  its teacher's side (`trains fire master pagan`). The Awards page shows the path to everyone, first under Promotions. No
  quest sets it yet (plan [path-envoys](plan/path-envoys.feature.draft.opus.md)).
* The teachers (the user, 2026-12-27; plan [magic-master-teachers](plan/solved/magic-master-teachers.feature.md); towns as
  in the table of [who teaches which rank](#party)). Slavic priests count for the Christian path.

  | School | Pagan master | Christian master | Grandmaster |
  |---|---|---|---|
  | fire | Tarvydas M | Brother Ludger R | Tarvydas M |
  | air | Tarvydas M | Brother Ludger R | Tarvydas M |
  | water | Tarvydas M | Father Savva B | Almantas M |
  | earth | Visvaldas M (members) | Ambrosius R | Visvaldas M (members) |
  | spirit | Almantas M | Father Gerold R | Father Gerold R |
  | mind | Austėja M | Father Gerold R | Brother Ludger R |
  | body | Milda M | Father Dietmar K | Father Dietmar K |

  A refused tile names its lesson: "Master Fire magic: only on the Pagan path", "Master Fire magic: not before the party
  chooses its path"; each teacher has a topic that says whom they teach. The grandmasters of the weapon, armour and other
  skills are not there yet.
* Light targets the undead and the demons above all (the user, 2026-12-20; [game-lore.md](game-lore.md#creatures)):
  its spells hit them hardest or work only on them. A demon is marked like an undead (a `demon` column beside
  `undead` in monsters.tsv, when the first demon comes). Spirit's Turn Undead is the weak version; Light's are far
  stronger: massive damage to every undead in sight, or one undead destroyed outright. Weapon enchantments against
  undead or demons come too (later drafts).

**Six attributes:** might, intellect, personality, endurance, accuracy, speed. No luck: every bonus is a visible number
(what luck did in MM, criticals and resistances, comes from visible numbers or goes). Intellect drives the elemental
schools, personality the Spirit, Mind and Body ones, the Herbalist both. An attribute's bonus follows MM's stepped
table (data). Making a character: the class gives base attributes and their min and max, a pool of bonus points is
spread over them; two starting skills fixed by the class, two picked from its list. The creation screen (plan
party-create) comes before the game, preset with a default party: Fighter (Baltic), Herbalist, Missionary, Sorcerer.
A new party has 200 gold (plan [knowledge-per-person](plan/solved/knowledge-per-person.feature.md): one tongue's price).
There a character gets a portrait (any of the 24, its homeland's first, [Looks of the peoples](#looks-of-the-peoples); it sets the sex and draws a name), a name, a class; Accept needs a
name and two picks, unspent bonus points are allowed (plan party-create's choice). A character starts with the item of each of its four
skills (skills.tsv's `start_item`; plan skill-starting-items): a staff for the staff skill, a round shield for shield, ...,
in the grid, never worn: the player puts them on (the user 2026-12-16). Nothing else: party_default.tsv's
`items` (a place's extras, kept whatever class is made there) are empty (the user 2026-12-16).

**Skills: a level and a rank**, MM's way. Skill points from character levels raise a skill's level; a trainer in a
town teaches the next rank (normal, expert, master, grandmaster) for gold once the level is high enough. Each class
has a maximum rank per skill (none: cannot learn it). Laumkiemis has three expert teachers: fire, air and alchemy
(the user, 2026-12-20; plan [rank-trainers](plan/solved/rank-trainers.feature.md)): Ugnė, Audrius and Žieda; the
rest are in the towns. A trainer's talk file has `trains SKILL RANK` lines, a tile each for the selected character:
"Expert Fire magic for 500". The price is the rank's (`skill_ranks.tsv`: expert 500, master 2000, grandmaster 5000),
fixed: no Merchant haggle, no tongue, no reputation makes it cheaper or dearer (the user, 2026-12-22); a guild teaches its members alone. A refused tile says why: the class's maximum, the skill
or the rank before missing, the level too low, the gold; master and above of a magic school wait for the path. A
skill the class cannot learn at all has no tile.
A new skill (none to normal) is learned from its trade's teacher, MM7's way, no skill guild (the user, 2026-12-21;
plan [skill-teachers](plan/solved/skill-teachers.feature.md)): a person whose talk file has `learn SKILL` lines, a
"Learn Mace for 100" tile each, for the selected character: level 1, normal rank, no skill points. A shop's keeper
without such lines teaches the weapon and armour skills of what it sells and no more. The price is a default per skill
(`skills.tsv`'s `learn_price`, 50 to 400 gold), haggled by the learner's Merchant skill as an item's; reputation
adjusts it too ([Reputation](#reputation)). In a guild, learning too needs the membership, the learner's own. A skill known already or too dear is
refused on its tile ([paid tiles](#people)). By trade: a magic guild its school and meditation; a smith and an armour merchant the
skills of their stock; a magic shop identify item and repair; a drill yard armsmaster and bodybuilding; a herb woman
alchemy; a trader identify item, never merchant; a church, a temple or a monastery merchant (the user, 2026-12-22),
meditation, learning and identify item; a žynys learning and perception; a hunter perception and identify monster; a
tavern disarm traps. Laumkiemis: Ugnė fire and meditation, Audrius air and meditation, Tautvydas the smith mace and
dagger only (the user, 2026-12-21), Eitvilas the hunter perception and identify monster, Žieda alchemy, Rimgailė the
tavern keeper disarm traps. Kernavė's Baltic trades (plan kernave-shops): the smith Kęstas sword and axe (two, so
that Trade stays on the first page), the trader Saulius identify item, the innkeeper Aldona disarm traps. Kernavė's districts (plan kernave-districts; the agent's choice, by the trades above):
Hartwig armsmaster and bodybuilding, the merchant Wendel and the fur trader Radko identify item, the church and the
temple of the old gods merchant, meditation, learning and identify item (plan church-temple). A skill the character's class cannot learn is not
listed at all. The skills:

* Weapons: dagger, sword, axe, spear, mace, staff, bow, crossbow. **Bow and crossbow** are two skills (the user,
  2026-12-22; plan [crossbow-skill](plan/solved/crossbow-skill.feature.md)); there are no slings. A crossbow hits harder and
  recovers slower (the crossbow 2d6 in 3.4 s, the bow 1d6 in 2 s; the steel crossbow 3d6 +2 in 3.2 s, the composite bow
  2d4 +2 in 1.8 s). Every class learns both: the Hunter to grandmaster, the Fighter to master, the Missionary crossbow to
  expert, the Sorcerer and Herbalist bow to expert, the rest normal. The Hunter's path favours one: the Warden of the
  Order crossbow +5, the Girinis bow +5. Crossbows are sold and taught only in the Order's town.
* Armour: light, medium, heavy, shield (by weight, not material: light is gambeson, padded linen, fur, leather;
  medium mail, lamellar, scale; heavy mail with plates, coat of plates; user 2026-12-13, plan character-skills-page).
* Magic: fire, air, water, earth (the elemental schools), spirit, mind, body (the self schools), light, dark (light
  and dark after the third promotion, by the path: [The path](#party)).
* Misc: alchemy, identify item, identify monster, repair, merchant, perception, disarm traps, bodybuilding (health), meditation (mana),
  learning (experience), armsmaster (all weapons). (Foraging is a knowledge: [Alchemy](#alchemy).)

A skill's effect comes with the plan that uses it; the table lists them all. What each skill, rank, spell, condition and
resistance does today, who teaches it and which plan fills the gap: [skills-audit.md](skills-audit.md).

**Who teaches which rank** (plan [skill-trainers](plan/solved/skill-trainers.feature.md); by trade, open to change). L
Laumkiemis, K Kernavė, M Medvėgalis, R Ritterburg, B Belozersk. New at normal: bow Eitvilas (L), staff Tarvydas (M), light
armour Radko (K). Fire, air, water and body at expert: their guilds; alchemy: Žieda (L), at master Milda (M).

| Skill | Expert | Master |
|---|---|---|
| sword | Kęstas K | Sieghard R |
| dagger | Tautvydas L | Lyubava B (boatmen's knives) |
| axe | Kuzma B | Tverdislav B |
| spear | Gailius M | Sieghard R |
| mace | Gailius M | Hartwig K |
| staff | Tarvydas M | Almantas M |
| bow | Radko K | Tikhon B |
| crossbow | Reinhold R | Reinhold R |
| light armour | Kęstas K | Tikhon B |
| medium armour | Kuzma B | Kęstas K |
| heavy armour | Reinhold R | Reinhold R |
| shield | Kuzma B | Sieghard R |
| earth | Visvaldas M | [by the path](#party) |
| spirit | Father Gerold R, Austėja M | by the path |
| mind | Brother Ludger R | by the path |
| identify item | Saulius K | Dieter R |
| identify monster | Radko K | Tikhon B |
| repair | Skaistė K | Gailius M |
| merchant | Father Savva B | Brother Ludger R |
| perception | Radko K | Tikhon B |
| disarm traps | Lyubava B | Kunigunde R |
| bodybuilding | Hartwig K | Tverdislav B |
| meditation | Morta K (members) | Almantas M |
| learning | Ambrosius R | Austėja M |
| armsmaster | Hartwig K | Sieghard R |

Master of a magic school is taught by the path (The path, above), grandmaster of any skill waits for the third tier. Every rank up to there has a
teacher in a house (`skill_trainers_test.cpp`): no walker, no one for hire.

**What the ranks of the weapon and armour skills do** (plan
[weapon-armour-ranks](plan/solved/weapon-armour-ranks.feature.md), after MM7; numbers open to change). L is the level
with the class's bonus. Normal: attack + L with the weapon, armour class + L with the armour worn. Each rank adds to the
ones before:

| Skill | Expert | Master | Grandmaster |
|---|---|---|---|
| sword | L speed points off the recovery | a second sword in the off hand | armour class + L |
| dagger | a dagger in the off hand | damage + L | damage + L again |
| axe | L speed points off | damage + L | pierces armour |
| spear | damage + L | the two-handed spear in one hand | armour class + L |
| mace | damage + L | pierces armour, stuns | damage + L again, holds |
| staff | armour class + L | damage + L, stuns | damage + L again |
| bow | L speed points off | two arrows a shot | damage + L |
| crossbow | L speed points off | damage + L | pierces armour |
| light armour | its L x 1.5 | x 2 | fire, air, water, earth resistance + L |
| medium armour | x 1.5 | x 2 | a third off physical damage |
| heavy armour | x 1.5 | x 1.5, a quarter off physical damage | half off physical damage |
| shield | x 1.5 | x 2 | half off a missile's damage |

A mace's and a staff's stun (plan [monster-conditions](plan/solved/monster-conditions.feature.md)): L % of the hits,
at most 30, for 2 seconds; a grandmaster's mace holds for 5 instead. The Stats page's damage box says the chance.

A speed point is 2% (as Armsmaster's), all of them never below 30% of the recovery. Piercing: 2% of the target's armour
class a level does not count, at most half. A weapon in the off hand adds its dice and its attack bonus, the recovery is
the slower weapon's; dropped on the paper doll it goes to the hand it is nearer to. The skill's text (Skills page, and a
right-click on a teacher's tile) says what each rank does.

Misc skill rules (the user, 2026-12-20), MM7's with its rank factor (normal 1, expert 2, master 3, grandmaster 5;
power = level x factor): Bodybuilding + power x the class's health gain, Meditation + power x its mana gain (maxima
only); Learning + (9 + power) % experience; Armsmaster, any weapon: normal attack + level, expert also shorter
recovery (the level in speed points off it), master also damage + level, grandmaster attack and damage + 2 x level;
the fist gets none; the maxima follow the skill at once, current health and mana stay; the Stats page shows all of it (plan
[passive-skills](plan/solved/passive-skills.feature.md)). Repair: some monsters' hits (and later spells) break
a worn item, which then gives nothing until mended; mended as Identify item identifies, or by a smith for a fee
(plan [repair-skill](plan/solved/repair-skill.feature.md); [Items](#items), Broken items).

**Knowledge** (the user, 2026-12-14; plan [knowledge](plan/solved/knowledge.feature.md); new to MM): what a
character knows without a level or rank: tongues, letters (reading), rune lore, cartography, foraging (a herbalist's
from birth: [Alchemy](#alchemy)). Each character's own,
MM3-5's way (the user, 2026-12-17; plan [knowledge-per-person](plan/solved/knowledge-per-person.feature.md)): the party can use
it while a conscious member knows it (conscious: not unconscious, dead, stoned or paralysed); reading is the reader's
own (plan [letters-runes](plan/solved/letters-runes.feature.md)): a book or letter in letters needs letters and its
tongue (Latin for the church's books and every spell book, Germanic for the Order's letters), a rune staff, painted
cloth or rune stone rune lore; the right-click shows the text only to one who reads it ("Eglė cannot read this: it
needs Letters and Latin"), a rune item's signs to anyone, and a spell is learned only from a book or stone its learner
reads.
Known from birth by homeland (`knowledge.tsv`'s `start`): every character the Olden tongue (placeholder, the ancients'
common tongue, never taught), a Balt the Baltic tongue and rune lore, a German the Germanic tongue and letters, a Slav
the Slavic tongue; by class, a Missionary Latin (the clergy's tongue: he reads his spell books) and a Herbalist foraging.
A new caster's first spell item is one it reads (the rune stone, else the book); reading neither (a Slavic Hunter's
air and earth), it knows that first spell from the start (plan letters-runes). No Balt in the party: no one speaks Baltic. Learned once from a teacher for gold
only, by one character (the selected one), no skill points; listed on that character's Awards page, not the Skills
page. Tongues: Baltic 100 gold, Slavic 150, Germanic 200, Latin 300 (the user, 2026-12-17). A tongue gates talk (plan
[languages](plan/solved/languages.feature.md): a person speaks the tongues of npcs.tsv's `speaks`, default Baltic;
the Order's people will speak only Germanic, taught outside their towns). With no conscious member who knows one, the
person's only words are "You don't understand Baltic." (their first tongue): no topics, quests or Learn tiles, the
Trade and Buy food tiles stay; trade without a shared tongue works at 30 % worse prices (buy x 1.3, sell x 0.7, on top
of the merchant skill's haggle, a grandmaster's too), the shop's heading says why. The first teacher of tongues:
Brother Anselm, a Germanic missionary in a lone house on the river road north of Laumkiemis (Olden, Baltic and
Germanic; teaches Baltic and Germanic, and letters and Latin: plan letters-runes): a party without a Balt learns Baltic
there, nothing forces it. Kernavė's teacher of tongues (plan kernave-districts; the agent's choice): Milena the
interpreter, in the Slavic district (Slavic, Germanic and Olden; teaches Germanic and Slavic). Rune lore: Audrius, the wind reader of Laumkiemis's Guild of Air (a seer; guild or not). Letters gate books and spell books (sold only in Christian towns and in Kernavė, which serves both faiths: the user, 2026-12-20), rune lore the
Baltic signs and rune stones (plan [letters-runes](plan/solved/letters-runes.feature.md)), cartography the map screen (M: the area the party is in, only what it has seen; plans
[cartography](plan/solved/cartography.feature.md), [map-screen](plan/solved/map-screen.feature.md); without it M shows only the world map, the minimap and compass stay for
everyone). The world map (the user, 2026-12-22; plan [world-map](plan/solved/world-map.feature.md)): a fixed picture of the
whole world in high abstraction, as the paper map in an old game's box: no clicks, travel, zoom or party mark, the same
from the start for every party, no cartography needed; a "World map" tile on the map screen opens it. It names
Pagirys with Laumkiemis, Kernavė, Medvėgalis, Ritterburg, Belozersk and Vilkakalnis (east of Pagirys) and the lands of
the Order, the free Balts and the Slavs; the far south-east is sand under a haze, without a name. Lore: [game-lore.md](game-lore.md#tongues-and-letters).
A teacher is a person whose talk file has a `teaches ID` line: their dialog offers it under the greeting ("I can teach
you Cartography for 500 gold.") and as a "Learn X" tile; the selected character takes it, the price from the purse, once (known
already or too little gold: the tile says so, greyed); not while unconscious (plan talk-tile-icons). Prices: 100 to 500 gold to start
(`knowledge.tsv`), letters and cartography dearer than a tongue. The first teacher: Eitvilas the hunter (cartography).

**Magic guilds** (the user, 2026-12-17; plan [magic-guilds](plan/solved/magic-guilds.feature.md)): a guild per
school (Guild of Fire, ...); membership per character, cheap (50 gold), flavour: only a member buys or learns
its spells. The guild is the magic shop itself (the user, 2026-12-19): its keeper sells its school's rune stones (books
in the Christian towns) to members only; a non-member is refused on the message line. A party without a member of the guild
gets only "Members only." from its keeper and can only leave: no topics, no Learn, no Trade (the user, 2026-12-19). Memberships are sold by other
villagers, never at the guild, and never by walkers (they can be killed): in Laumkiemis the elder sells the Guild of
Fire's, Butvilė the weaver the Guild of Air's; the selected character joins. Each guild has its own house (its own
model): Laumkiemis has the Guild of Fire and the Guild of Air; Kernavė (plan
[kernave-guilds](plan/solved/kernave-guilds.feature.md), the user, 2026-12-20) all but Light and Dark, each with a
highest rank (`shops.tsv` `rank`: no spell above it is sold, no rank above it taught): Fire, Air, Water, Body expert,
Earth, Spirit, Mind normal; its guilds sell rune stones and books, the expert spells too where the rank allows (spirit
and mind at expert only from Ambrosius's books, plan [magic-expert](plan/solved/magic-expert.feature.md)). Their keepers (names are the agent's choice): Gintarė fire,
Vėjas air, Rusnė water, Žygaudas earth, Hedwig body, Morta spirit, Lubomir mind; each teaches its school and meditation,
the expert guilds the expert rank. The memberships, 50 gold: the steward Daugirdas Fire and Air, Milena Water and Mind,
Skirgaudas Earth and Spirit, Father Dietmar Body; one bought in Laumkiemis counts here too. Self schools (spirit, mind, body) have guilds on both
sides, Baltic ones only in larger Baltic towns. The other path's guilds serve on after the path choice, at the
prices of the party's [reputation](#reputation). Membership shows on the Awards page, under Guilds.
Medvėgalis (plan [pagan-shops](plan/solved/pagan-shops.feature.md); the agent's choice) has the Guild of Earth, the school of
its proving grounds, its rank grandmaster (he teaches so far; its wares stay at expert): Visvaldas sells the Stone Skin and Tremor rune stones and rune sticks, no books; Gedvydė, in her
house by the green, sells the membership (the same one as Kernavė's).
Chief Skirmantas sits in his hall on the fort; the krivis Almantas and the vaidilutė Austėja in the sanctuary, an oak
temple behind the grove's eternal fire, where the young Rasa keeps the day watch (plan
[pagan-chief](plan/solved/pagan-chief.feature.md)). They speak Baltic, the krivis the Olden tongue too. The
sanctuary has no services yet: healing, donations and teaching come with later plans (the agent's choice).
Round the grove's ring of stones walks the vaidila Mintautas with a bowl, his goat near him (plan
[vaidila-walker](plan/solved/vaidila-walker.feature.md); the look after an old drawing): a straw wreath, a white knee-long
tunic with blue woven bands and tassels, bare legs, dark ankle wraps. A vaidila does the daily rites, the krivis the great
ones.

Belozersk's people (plan [slavic-prince](plan/solved/slavic-prince.feature.md); names the agent's, but Mstislav): the prince
Mstislav and his boyar Tverdislav in the terem; the groom Ratibor in the kremlin's yard; in the trading quarter the
market woman Dobrava, old Nekras, the carter Putyata and young Milava; the fisherman Gostomysl at the landing. They speak
only Slavic, the boyar the Olden tongue too: he tells a party without Slavic where to learn it.
In the kremlin's yard walks Father Iona (plan [orthodox-priest-walker](plan/solved/orthodox-priest-walker.feature.md)),
an Orthodox priest who goes to those who do not come to Father Savva's church: long dark hair and beard under a soft
cap, a dark blue-grey robe over a red-collared linen shirt, a wooden cross. He speaks Slavic and the Olden tongue.
Plan [belozersk-town-life](plan/solved/belozersk-town-life.feature.md) (the agent's choices, open to change) adds the
prince's **druzhina**: Vyshata and Radim at the kremlin's gate, Stanil before the terem (a pointed helm, mail over a red
kaftan, a long red shield with a pale sun, a spear; once attacked a `slav_guard`, as strong as a man-at-arms of the Order;
they stop nobody); Gostomysl's wife Nezhdana, the salt trader Gleb (the Olden tongue too), the carter Khoten, the boy Tretyak.
The town: a yard behind board fences for every house of the three streets, with one gap for the cart, fields behind rails,
the market with the prince's scales, two river boats at the landing. It stays without a wall.

Belozersk's trades (plan [slavic-shops](plan/solved/slavic-shops.feature.md); names and trades the agent's): in three izbas
round the square Zavid's stores, the tavern by the square (Lyubava) and Kuzma's forge; in the kremlin the church of five
domes, Orthodox, its priest Father Savva (bare-headed, a long beard, a black robe: no Latin monk). All speak Slavic,
the trader Zavid the Olden tongue too. No Sunday rest: no shop of any town has one yet (only the coaches).

**Levels at a training hall** (MM's way): experience piles up, a hall in a town trains the next level for gold (a hall
has a highest level it trains). A level brings skill points (5 + the new level / 10, MM6's; the user,
2026-12-20) and more health and mana (the current ones rise with the maxima). A hall is a master, a person whose talk
file has `trains MAX`; a level costs 50 gold times the level the character has (plan
[training-hall](plan/solved/training-hall.feature.md)). The master's tile says the next level's price, or why the
selected character cannot train: "1855 XP needed for level 4", "Can't train above level 10". Laumkiemis's: Gedgaudas, the old warrior in the elder's
house, trains up to level 10 (the user, 2026-12-20). Kernavė's: Hartwig, the master at arms in the Germanic
district's drill hall, up to level 20 (the agent's default; the user, shown it, did not object). Health: the class base plus,
per level, its gain and the endurance bonus (MM's). Mana: the same with the casting attribute (intellect, personality,
both for the Herbalist, none for the Fighter).

**Conditions**, several at once, the portrait shows the worst: good, weak, afraid, poisoned, diseased, cursed,
insane, paralysed, unconscious (health at 0 or below), dead (health at minus endurance or below), stoned. Monsters
give them (plan [party-conditions](plan/solved/party-conditions.feature.md)): a hit that lands, by the row's percent
(monsters.tsv `inflicts`) less the character's resistance to the condition's type (`conditions.tsv` `resist`: poison;
body for weak and diseased; mind, spirit: a character has none). The plague rat and the bog walker disease, the vampire
bat weakens, the bog ghost frightens, scorpion, cobra and spider poison. A monster's spell
has its own (`shot_inflicts`, [Combat](#combat)): the bog ghost's breath paralyses, the withered keeper's embers curse, the
thorn bush's thorns poison; no bite paralyses, nothing stones (too harsh; the agent's default). What they do (numbers in `conditions.tsv`; the agent's defaults):
poisoned loses 1 health every 10 game minutes, diseased 1 every 30, never the last point, so no rest or journey kills;
diseased gets no health from a rest; afraid strikes no blow (it still shoots and casts); cursed: 30 % of its blows,
shots and spells come to nothing, the recovery and mana gone; insane casts nothing and its blows land on any monster in
reach; paralysed, stoned: no action. Paralysis wears off by itself 120 game minutes (2 real ones) after it set in (`wears`,
plan [monster-spells](plan/solved/monster-spells.feature.md)). Cures: a rest for weak, afraid and paralysed, Free Limbs, Cure Weakness, Steady Mind, the Antidote; the herb
woman Žieda weak, poisoned and diseased for the whole party for 30 gold (`buildings.tsv` `cure`; her tile shows only
when needed); a church or temple everything. Weak: half damage, spells included (the user, 2026-12-22): every blow,
shot, weapon enchantment, oil (the Wasting oil's drain too) and damage spell is halved, rounded down, at least 1, each
part by itself and before the monster's resistance, by the condition as it leaves; healing, buffs, the hit chance,
recovery and mana are not; the Stats page shows the halved range in red (plan
[weak-half-damage](plan/solved/weak-half-damage.feature.md)). **Resistances**, six for a character: fire, air, water, earth,
poison, body (a class base, gear and spells add); mind, spirit, light and dark have none, but a
Light tier 3 class (Paladin, Magus, ...) has flat percentages: 50 mind, 20 spirit, 15 dark (the user, 2026-12-13; plan
[light-path-resistances](plan/solved/light-path-resistances.feature.md); classes.tsv), to which no gear or spell adds.
They cut that damage and, as the six do, the chance to catch a condition of the type (mind: afraid, insane, paralysed;
spirit: cursed); the Stats page shows them under the six for those who have them. Monsters keep one per damage type, in percent ([Combat](#combat)). Every hit on a character goes one way (plan fight-damage-paths): its resistance to the hit's damage type cuts it as a monster's percent does, 100 and up none; physical (bites, arrows) meets only what the worn armour's rank cuts. A point is one percent, always, no roll (MM rolls instead; ours stays without hidden luck: plan [monster-spells](plan/solved/monster-spells.feature.md)). **Age**: a starting age per character, shown
only, no ageing yet. **Current / base**: worn, identified items' enchantments raise attributes, health, mana, armour
and resistances (plan character-stats-page); attack and damage follow MM7's formulas ([Combat](#combat)).

**Inventory per character**, MM's way: each carries a grid of its own (the 64-pixel cells of [Items](#items)); items
move between characters. Gold is one party purse. The default party starts with its skills' items in its grids
(party_default.tsv's `items` are empty; see above). Food: a party count a rest uses ([Time](#time)).

### Hired help

Plan hirelings (the slots, the pay and the followers are the user's, 2026-12-20; the numbers and the rest the agent's,
open to change). `hirelings.tsv`: a profession's fee, share and work; a person works as it when their talk file has a
`hire PROFESSION` line. Rules: `src/rules/hirelings.h`.

| Profession | Fee | Share | Work |
| --- | --- | --- | --- |
| cook | 150 | 2% | a rest eats 1 food less, never below 1 |
| guide | 250 | 3% | a journey on foot takes 2 days less |
| craftsman | 250 | 3% | Repair +5 |
| scholar | 300 | 4% | Identify item +5, Learning +1 |
| trader | 350 | 4% | Merchant +5 |
| healer | 400 | 5% | Heal (level 5, expert) on the one worst hurt, once a day |

* **Hiring:** a tile in their talk, the fee and the share in the greeting. Refused with two hired or too little gold.
  They leave their place at once. Nobody who gives or ends a quest or keeps a shop is for hire (checked at the start).
* **Pay:** the fee once, then the share of the gold found on corpses, both slots' added, rounded up, never over half.
  Quest rewards and sales pay no share. The message line names it: "7 gold from the Rat, 1 of it to the hired help".
* **Work:** a skill's levels go to all four, also to one who does not know the skill (at normal rank). Two of a
  profession add up. A rest never eats less than 1 food, a journey never takes less than a day; a coach keeps its
  time.
* **The bar:** their portraits, the quest followers' after them (the user, 2026-12-28), smaller, left of the party's, the third and fourth a row higher; in a 4:3 window above the bar's left end, hidden while a
  screen is open. A click: the healer heals (greyed until the next day), another says what they do. A click on a follower talks to them, not with
  enemies near; they cannot be sent home. A right-click on a hired one asks whether to send them home; then they stand at their old place again. The fee is not paid back.
* **Quest followers:** in a talk file, right under a topic: `follow ID` makes a person join, `stays ID X Z` leaves them
  at that place of the map for good, `needs follower:ID` gates on them. "Following: ..." stands in the quest log
  (Awards page). A quest's `joins NPC` does the same from its reward on. First use: the steward Mantrimas
  ([Quests](#quests), The steward).

## Combat

Decided in a grill (the user, 2026-12-14; plans [monster-combat](plan/solved/monster-combat.feature.md),
[turn-mode](plan/solved/turn-mode.feature.md), [key-rebind](plan/solved/key-rebind.feature.md)). Real time by
default, a turn mode on Enter. The numbers are table data.

**Hit and damage: MM7's formulas** (the Stats page's): attack = the weapon's bonus + the accuracy bonus + the skill
level; a hit lands with the chance (5 + 2 x attack) / (5 + 2 x attack + the target's armour class), clamped to about
5 to 95 %; damage = the weapon's dice + the might bonus (melee). Monsters roll the same: their `attack` against a
character's armour class, their `damage` dice. No criticals (no luck: no hidden chance). **Monster resistances**
(plan [monster-resistances](plan/solved/monster-resistances.feature.md)): a percentage per damage type (physical,
fire, air, water, earth, poison, body, mind, spirit, light, dark), the share of that damage it ignores, always (no
roll): damage x (100 - resistance) / 100, rounded down. 50 % halves, 100 % takes none (the ooze; the message line
says "Ooze is immune to physical damage"). Below 0 it is a weakness (plan bog-dead): -50 takes half more, the line says "(weak to fire)". The party's blows and shots are physical; spells bring the other types.

**Recovery** (MM's): after an action a character waits its weapon's `recovery` (a weapon column; unarmed a default)
less the speed bonus, at least 30 % of it; no armour penalty. Its portrait greys while it recovers. A monster's comes
from its `speed`. A spell is an action with its own recovery ([Magic](#magic)).

**Attacking:** Q attacks the closest monster in view; a click on a monster attacks that one (not an animal: [Animals](#monsters); in free look the one under
the crosshair). The selected character acts if it is ready and can make the blow, else the next one after it in party
order (wrapping round) that is ready and can (plan [q-skips-archers](plan/solved/q-skips-archers.bug.md)); a click
on a portrait picks who acts next. In reach it melees; out of reach it shoots with its ranged slot (a visible missile
that can miss, about 30 m, no ammo, MM's); one without a ranged weapon is passed over and spends nothing. Nobody ready
can: nothing is spent, and the message line says the selected (else the first ready) one cannot reach it. Z casts the selected (or next ready) character's quick spell ([Magic](#magic)).
Monster magic: its own later plan.

**Monsters that shoot** (plan [village-guards](plan/solved/village-guards.feature.md); monsters.tsv `shot`, its dice, and
`shot_range`, metres): an archer hostile to the party and with a clear view of it shoots an arrow at one character while
the party is within the range and out of its reach, on its own recovery. Between shots it comes nearer; in reach it strikes
with its `damage`. The arrow flies as the party's do and rolls to hit when it lands. In turn mode it shoots in its turn.
**One that keeps away** (plan [bandits-thieves](plan/solved/bandits-thieves.feature.md); monsters.tsv `keep`, metres; so far the bandit archer, 9 m): with a clear shot
it comes no nearer but waits where it is, and backs off from a party nearer than that, stopping to shoot; so the party catches it, and
in reach it strikes. A shot may be another thing than an arrow (`missile`, a model of `media/models/items/`: the master thief's knives).

**Monsters that cast** (plan [monster-spells](plan/solved/monster-spells.feature.md); numbers the agent's, open to
change): a shot with a damage type (`shot_type`, `shot_name`) is a spell, by the archers' rules but for: it always lands,
armour class and a grandmaster's shield do not count, the resistance to its type does ("Bog ghost's Cold breath hits Eglė
for 7 (20 % resisted)"); it flies as a glowing ball of the type's colour (poison green), after the party when that walks on,
and a wall, a tree or a closed door stops it. Its condition and its chance to break gear are its own (`shot_inflicts`,
`shot_break`), not the bite's. A model without a ranged clip plays its bite's. Mind, spirit, light and dark come with the
devils.

| Monster | Spell | Type | Damage | Metres | Gives |
|---|---|---|---|---|---|
| bog walker | Lump of peat | earth | 2d4 | 9 | |
| bog ghost | Cold breath | water | 3d4 | 12 | paralysed 10 % |
| withered keeper | Handful of embers | fire | 3d4 | 12 | cursed 15 % |
| vampire bat | Shriek | air | 2d6 | 10 | |
| nykštukas wire-smith | Shower of sparks | fire | 4d4 | 13 | |
| ooze | Spittle | body | 1d8 | 6 | breaks gear 10 % |
| thorn bush | Volley of thorns | poison | 1d8 | 8 | poisoned 25 % |

The ooze and the thorn bush are hostile and see 9 m; the bush is rooted: from afar it only casts. They and a pair of
vampire bats live in Medvėgalis' bog, two thorn bushes in Pagirys' forest north of its bog, all well off the tracks.

**Free shot** (the user, 2026-12-18; plan [free-shot](plan/solved/free-shot.feature.md)): with nothing to attack, a
character with a ranged weapon still shoots. Q with no monster and no villager in view shoots straight along the view,
its pitch too (free look: at the crosshair). A click on the view with nothing under it to attack, loot, talk to or pick, and
nothing in reach that Space would use, shoots along the click's ray (free look: the crosshair's); what is in reach comes first.
It costs the recovery of any shot (in turn mode the character's turn; a click then shoots only in the party's attack
phase and never ends the walk). The arrow flies straight for 30 m, then falls. The first monster on its path takes the
roll to hit: a hit does a shot's damage, a miss angers it as any miss does and the arrow flies on, harming nobody
more. In a wall, a tree or the ground it sticks for 5 seconds, then it is gone (no pickup: no ammo); in water it
sinks. **A stray arrow never harms a villager nor turns one hostile: it passes them by** (only Q at one does). An
animal that crosses its path can be hit. A character without a ranged weapon is passed over for the next one that has
one; with no ready archer nothing happens.

**Monsters' temper** (`temper` column): `peaceful` never starts a fight; attacking one turns every monster of its kind
that sees it (within its sight) hostile (common rats). `territorial` attacks once the party comes within its reach (it
leaves a party that keeps away alone). `hostile` rushes the party once it notices it. **Nerve** (`nerve` column):
`reckless` fights to the death, `wary` flees below 25 % health, `coward` below 50 %; a fleeing monster runs until it
loses the party, then wanders. **Whatever walks outside can be killed, no exceptions** (user 2026-12-14): the
villagers too. `timid` (the animals) starts no fight, strikes back while at half its health or more, flees below, whatever its nerve
(Animals). Attacking one of the villagers (Q with a villager the nearest in view) turns all the region's walkers into monsters
(the monsters.tsv row their npcs.tsv `fights` names, default `villager`, with each one's name, model and size; a guard
is a `baltic_guard`, a Leitis at the duke's castle a `leitis_guard`, far above the first levels: plan
[leitis-guards](plan/solved/leitis-guards.feature.md); a man-at-arms of the Order an `order_guard`, a little below a Leitis), all hostile; the map remembers it, saved
(they come back hostile), their corpses as any monster's. A villager is a monster: its right-click shows
the monster info (plan monster-info), no tooltip of its own.

**Monsters against monsters** (plan monsters-fight-monsters; the user, 2026-12-26: different kinds can attack each other): a
monster has one target at a time, the party or another monster, and chases, bites, shoots and flees by the same rules. Whom it
goes for of itself: the families in its row's `enemies` (monsters.tsv; empty on every kind of the shipped maps so far, only the
test map test-foes has some; `hunts`, the prey a pack runs at only while the party looks on: Wolves), the nearest it sees; the party it noticed too goes first unless the enemy is 3 m nearer. It
keeps its target until that is dead or lost, or somebody else hits it: whoever does becomes the target. Its calm kin that see
the hit go for the attacker too (animals run). A blow rolls against the victim's `armour`, less its resistance. None of it turns
anybody on the party. **Experience: the last hit decides** (the user): the party's killing blow (a drain, a spark, an arrow too)
brings all of it, a monster's none, whoever hurt the victim before; the corpse and its loot are there either way, and only the
party's own kill costs it standing in a sacred forest. A fight within 40 m is heard, its deaths told when seen ("Wolf kills
Rat"); in turn mode those of them strike in the monsters' phase like the others, a fight farther off stands still. Monsters look for enemies
only within 80 m of the party. One can fight for the party for some seconds (`Monster::fightsFor`): it leaves the party alone and goes for
those that threaten it; no spell does it yet (Bound Will, plan [magic-grandmaster](plan/magic-grandmaster.feature.draft.opus.md)).

**Fences and walls** (plan creatures-fences): what stops the party stops every creature on foot: monster, animal, walker;
none is pushed through either. They go round by a gap (2 m is enough) or a gate; where there is none they come as near
as they can and stand: a hunter looks at the party and can be shot, an animal going home waits at the fence. One that
flees runs straight away while it can, else the way that gets it farthest; cornered it stands. Birds fly over.

**Monster behaviour:** it wanders near its place (a radius, 0 stays), notices the party within its `sight` (metres, line
of sight) or when hit (monsters near it join), chases over the walkable grid (water and steep slopes block), attacks in
reach on its own recovery, goes home after losing the party for about 10 s. It hits a random conscious character (no
rows). Bats fly: swoop to bite, rise again. Indoors (plan bat-cave) the same over the sectors' floors: the rock between
rooms blocks sight, walls stop the flyers too (they find their way as walkers do), and a flyer keeps under the ceiling.

**Death:** a dead monster plays its death clip, lies as a corpse (blocking nothing) until it is
looted, MM6's way: it stays when the party leaves the map and comes back (the user, 2026-12-14); a click on it takes
its gold and removes it (a `gold` dice column). **Loot** (plan [monster-loot](plan/solved/monster-loot.feature.md)): people and
the walking dead may carry an item too, MM's way: monsters.tsv `treasure` is a chance and a treasure level (1 to 6). It is
rolled at the kill and saved with the corpse: a weapon, an armour, a ring or amulet, a potion or a scroll of that level or
the one below (by its value, or its own `treasure`; 0 never: the duke's Leitis gear), often enchanted (10 % and 10 % more
a level; a ring or amulet always), then unidentified. Looting puts it into the selected member's pack, else the next with
room; no room: the gold is taken and the item stays on the corpse. Animals and vermin carry no item, but for a row's
`carries` (a fox its fur, plan forest-wildlife). **Experience**
(the user, 2026-12-26: "XP is NEVER divided"; plan kill-experience-minimum): each character able to act gets the monster's
whole `xp`, the Learning bonus on top; unconscious, dead, stoned or paralysed ones get none. Every living thing gives at
least 1. Killed monsters
stay dead (their map's state, saved) until their region's [reset](#reset), two years after the first visit; in a dungeon for the game. A character at 0 health or below
is unconscious, at minus endurance or below dead; monsters still hit the unconscious, not the dead. The whole party
down: fade out, all wake at the first village with 1 health each (the dead too), half the gold lost; healing and
raising otherwise with their own plans.

**Feedback:** the message line tells hits, misses, damage, deaths and experience ("Egle hits Giant rat for 5"); no
floating numbers, no health bars over the monsters. **Monster info** (plan
[monster-info](plan/solved/monster-info.feature.md), MM8's): the right button held on a monster, a corpse or a
villager shows its info box over the view until let go (the game runs on; elsewhere on the view a door, a plant or
a decor shows its name, plan [classic-mouse-mode](plan/solved/classic-mouse-mode.feature.md)): its name, its health bar, its model live in a dark square turning slowly, its effects (Dead,
Afraid), its numbers (hit points now / max, armour class, attack, damage, spell) and its resistances. Health and states need See Life ([Magic](#magic)); the rest
tells what the **active character's Identify monster rank** knows (plan
[identify-monster](plan/solved/identify-monster.feature.md), MM's; the user, 2026-12-21: the selected one's rank,
not the party's best), the rest "?": none the name and the health bar only; normal the hit points and the armour
class; expert the attack, the damage and the spell (its name, dice and type); master the resistances; grandmaster the effects too (See Life from
expert shows them as well; Dead always shows). Ranks by class (tier 1 / tier 2 / Light / Dark): Hunter expert / master
/ grandmaster / grandmaster, Herbalist expert / master / master / grandmaster, Sorcerer expert / master / master /
master, Fighter and Missionary normal / expert / expert / expert; the Hunter and the Herbalist may pick it at creation. The hurt face on damage; monster sounds from
dungeon-crawl's.

**As built** (plan monster-combat, 2026-12-14): a speed bonus point takes 2 % off a recovery; Q's target is the closest
living monster within 35 degrees of the look and 30 m; a blow reaches 2 m from the party to the monster's edge, or as
far as the monster bites; a monster stops at 90 % of its `reach` (so it stays in front of the view) and bites only
characters able to fight: the unconscious are spared, and with none left the party is down (the open point between
"a random conscious character" and "still hit the unconscious"). A corpse is looted by a click or Space within 3 m.
A hit monster flashes red (no hurt clip yet). The party wakes at the start of the map its map's `wake` line names
(every region: Pagirys, so at Pagirys's `start`; plan map-common). Indoor maps place monsters too (the bat
cave). Debug keys: K kills the nearest monster, F6 brings the map's back, H hurts the party.

**Turn mode** (Enter, anywhere: no limits; MM7's phases, the user 2026-12-16; plan
[turn-mode](plan/solved/turn-mode.feature.md)): a round has four phases. The party's attack phase: each character able to act
acts once, in party order (an attack, a spell, or B to let its turn pass: MM6-8's key); no walking. An attack the one
whose turn it is cannot make goes to the next that has not acted and can; those passed over keep their turn. The party's walk
phase: up to 5 steps of 1 m (pips under the banner show the steps left); it ends when they are used, on B, or on an
attack or a spell (which is not made). The monsters' attack phase: each monster in reach strikes once, one after
another. The monsters' walk phase: every monster that can walk does, for 1.25 s, no blows. Then a new round. Between
the phases the world stops (monsters, clock, clips); missiles fly on. Turning and looking round are always free. A
banner over the view names the phase and who acts; the acting character's portrait has a gold frame. Only Enter ends
it.

## Magic

The spells of the elemental (fire, air, water, earth) and self (spirit, mind, body) schools: the normal rank (plan
[magic-normal-spells](plan/solved/magic-normal-spells.feature.md); open question 1), then the expert one (below). One row per spell in
`content/tables/spells.tsv`: school, rank, mana, recovery, target and the per-rank amount, size and length. Names and
effects are our own.

| School | Spells |
|---|---|
| Fire | Torchlight (a light round the party), Fire Resistance, Fire Bolt |
| Air | Far Sight (monsters on the minimap), Feather Fall, Sparks (balls in a fan that bounce and lie as mines) |
| Water | Water Resistance, Water Jet, Life Water (maximum health up) |
| Earth | Stone Skin (armour class), Tremor (hurts the monsters on the ground near) |
| Spirit | See Life (the monsters' health and states in their info), Bless (attack), Turn Undead |
| Mind | Steady Mind (guards against fear), Mind Blast, Strong Mind (maximum mana up) |
| Body | First Aid, Cure Weakness (a recent one), Heal |

The expert rank (plans [magic-expert](plan/solved/magic-expert.feature.md) and
[magic-expert-effects](plan/solved/magic-expert-effects.feature.md); names and numbers the agent's, open to
change): learned and cast by an expert of the school and above.

| School | Spells |
|---|---|
| Fire | Bursting Flame (a bolt that burns everyone near where it hits), Circle of Flames (the ring), Burning Blade (fire on one's weapons), Quickening (haste) |
| Air | Air Resistance, Thunderbolt (the soonest ready again, the dearest), Wind Wall (half of every arrow) |
| Water | Ice Spear, Icy Breath (every monster ahead), Water Walk (over deep water, [Movement](#movement)) |
| Earth | Earth Resistance, Flying Stone (the hardest; hits flyers, as Tremor does not), Heavy Feet (slows), Knock Down (stuns) |
| Spirit | Lift Curse, Battle Song (the damage of every blow and shot), Held Soul (no blow kills) |
| Mind | Free Limbs (paralysis, the bog ghost's), Dread (frightens), Calm |
| Body | Body Resistance, Cure Poison, Blight, Slow Mending (health back every 10 minutes) |

* An expert bolt (Thunderbolt, Ice Spear, Flying Stone, Blight) does more damage a second than its school's normal one, at
  every rank, and less a point of mana: the normal one stays the choice of a long day. Not so Bursting Flame on one
  target: at skill 5 it does 6.1 a second against Fire Bolt's 6.7 and passes it from skill 7; its worth is the others near.
* The cures take off a condition set in at most an hour a level ago (a day at master, any age at grandmaster).
* Bursting Flame: 3 m round where it hits (4 at grandmaster), a wall too; whoever has something between is spared. No spell
  of the party's ever hurts the party (the ring: the user, 2026-12-22; the burst: the agent's choice).
* Circle of Flames: 6, 8, 10 m, flyers too, through every wall. Icy Breath: 8, 10, 12 m, 30 degrees to each side of the
  look, only what is in sight.
* Burning Blade is a weapon's coat, as an oil's ([Alchemy](#alchemy)): one takes the other's place.
* Quickening takes speed points off every recovery (blows, shots, spells). When it ends each one is weak, MM's price: a rest
  or Cure Weakness helps; one that ended a night ago on the road is slept off.
* Held Soul: health stops a point above the death; its end kills no one. Slow Mending works on the unconscious (they can
  wake), over a rest and a journey.
* **Conditions on a monster** (plan [monster-conditions](plan/solved/monster-conditions.feature.md); real seconds, not
  saved): slowed (a half, a quarter, an eighth of its speed by rank, twice as long between two blows; in turns it strikes
  every second round), stunned and held (it stands, no blow, no shot, no spell), frightened (it flees, then comes back or
  goes home; a hit ends it), calmed (it goes home and does not notice the party; a hit on it ends it, one on its kin does
  not). Calm alone does not anger. The resistance to the spell's type cuts the length, under a second it does not take;
  the undead resist mind. Calmed people stay provoked: when the calm ends they fight on.
* Each further stun, hold, fright or calm on the same monster lasts half the one before, each kind counted by itself,
  forgotten once it has been free of that kind for 60 seconds: no boss is held without end (a stun 3 + 1.5 seconds a
  minute). A slow does not wear off so: it still fights.
* Ice Spear and Icy Breath slow whom they hurt by half for 5 seconds.
* The master rank (plan [magic-master](plan/solved/magic-master.feature.md); names and numbers the agent's, open to change): learned
  from books only, no master stones (the user, 2026-12-27; plan [magic-master-teachers](plan/solved/magic-master-teachers.feature.md)), or cast
  from scrolls and rune sticks at level 7, master.

| School | Spells |
|---|---|
| Fire | Falling Fire (12 balls out of the open sky round a target), Sea of Flames (every monster in sight, inside alone), Burning Cloak (burns every enemy within 3 m, every 3 seconds) |
| Air | Crushing Air (one in sight, at once, past any tree), Unseen (no monster notices the party) |
| Water | Ice Burst (a burst that slows), Way Home (to a town's coach stop) |
| Earth | Stone Rain (a burst), Soften Stone (one turned to stone; nothing does that yet, nobody sells it) |
| Spirit | Call Back (one dead at most a day a level: 1 health, weak), Shared Bread (the party's health in one pot, some more on top, dealt out evenly), Soul Lash (one within 4 m, at once) |
| Mind | Clear Mind (one insane; nothing drives anyone so yet, nobody sells it), Great Dread (every enemy in sight runs), Mind Storm (a bolt) |
| Body | Cure Disease, Heavy Hand (a bolt), Ward of the Flesh (keeps ills off each one, one a level) |

* Falling Fire's balls fall within 8 m of the target, denser in the middle, one after another for 4 seconds; each burns all
  within 2 m of where it lands. A roof takes a ball: whoever is under it is spared. Never the party.
* Burning Cloak leaves alone whatever means no harm (beasts, guards, villagers) and the calmed. In turn mode once a round.
* Unseen: no monster comes, one that hid keeps hiding, a shy beast stays; the hated party is let be. A blow, a shot, a spell at
  a monster, a burn of the cloak or a chest opened ends it; refused while one is after the party. It hides from no trap, and
  a rest near enemies stays refused.
* Way Home asks which town: those of the regions the party has been to that have a coach stop, the one it is in too. No
  day, no food, no gold; out of a cave as well; helpers and followers come along. Refused with an enemy within 30 m (the
  rest's rule). No quest shuts the party in a place today; one that does must refuse this spell too.
* Spirit, mind and body (plan [magic-master-self](plan/solved/magic-master-self.feature.md)) have master scrolls only, no sticks.
* Call Back raises no one of stone and no one dead longer than its limit: they are the temple's. The dead keep the minute
  they died. With the whole party down nobody is left to cast it: it fades and wakes as after any fight.
* Shared Bread counts whoever lies unconscious (below 0) and wakes them; not the dead, not the stoned. With less than 1
  health for each it is refused.
* Ward of the Flesh keeps off weak, poisoned, diseased, paralysed and stoned, from monsters and traps; each ill kept off is
  one less, counted for each character alone. The haste's weakness still comes.
* Great Dread leaves out beasts, guards and villagers that mean no harm.
* Left out of MM's list on purpose: the great leap (a dungeon's way must stay the checker's) and recharging wands (none).
* Rune stones, up to expert: fire, air, earth, water and Cure Poison; each has a rune stick too. Books and scrolls: all. A
  master's book, under gilt bands, is sold by Ambrosius in Ritterburg and, for a party that would rather not go to the Order, by
  the merchant Wendel in Kernavė, one of each a week, whatever the party's path (the agent's choice); no shop has Soften
  Stone's and Clear Mind's while nothing turns to stone or insane. A book costs 40
  gold a mana, at least 160; a stone 15 % less; a scroll or a stick a third of the book or the stone. A master's scroll
  costs 13 gold a mana (Crushing Air and Stone Rain, bought as they can be, 20: a week's one must not fell the old bear
  cheaply), its stick 15 % less, and has a look of its own (gilt). The charm house in Kernavė has one each of Way Home, Sea of Flames, Crushing Air, Great Dread and the Stone Rain stick,
  the scriptorium in Ritterburg Call Back, Cure Disease and Shared Bread; the rest are found.

**Learning:** a spell book (`teaches` column) or a rune stone (`runes.tsv`: every school's normal spells, spirit, mind and body too, plan [self-runes](plan/solved/self-runes.feature.md))
dropped on a character's paper doll teaches its spell when the character has the school at the spell's rank; the item
is used up. Learning plays one generic sound for every school (a chime), no character voice: voices come later as a voice set per character, if ever (the user, 2026-12-21; plan [action-sounds](plan/solved/action-sounds.feature.md)). A spell book or rune stone takes **2 x 2 cells** of the inventory grid (the user, 2026-12-19). **One look per school and rank** (the user, 2026-12-16): every normal fire book looks the same, every
normal fire rune stone the same; expert fire books share another look, expert fire stones another, and so on for every
rank and every school. A book's or stone's picture never tells its spell (its name and info do). Each school a class starts with brings its first spell's book or stone in the grid. Reading (letters, rune
lore) is not checked yet (plan letters-runes).

**The spellbook** (the user, 2026-12-16; MM6's look, plan magic-normal-spells): a parchment page, one school shown at
a time. A 3 x 4 grid: the school's framed picture in the first cell, its spells in the other 11, each in a fixed slot
(the school's rows in spells.tsv's order); a square picture (no circles, no ovals) with the spell's name under it in a
small font; an unknown spell's slot is empty parchment. The hovered spell shows in full colour, the others in grey at
0.75 opacity. The known schools' bookmarks down the page's right edge: a picture only, the school's name in a tooltip
on hover. The right button held on a spell: MM6's info box (left the picture, the school, the mana; right the name,
what it does, a line per rank). Buttons along the bottom: Quick spell (then a click on a spell sets it; Z on a hovered
spell does too) and Close.
**Casting:** C opens the spellbook; Z sets the quick spell. A click casts: a monster spell aims (a click on a monster, Q the closest, Escape cancels), a
character spell asks whom (a portrait or 1 to 4), the others cast at once. Z casts the selected character's quick
spell (the next ready one's when it recovers): at the closest monster, on the caster for a character spell. A spell
costs its mana and its caster waits its recovery (less the speed bonus, as a blow). Bolts fly as glowing balls in the
school's colour, light round them; a wall, a tree or a building stops them. Damage is the school's type, resisted by
the monster's resistance.

**Walls** (the user, 2026-12-22): a spell that flies (the bolts, Sparks) is stopped by walls and the ground, or bounces
off them. A spell that hits all round the party (Tremor; the expert fire ring Circle of Flames) works through every wall: each monster in its radius is hit,
seen or not, and the party is not hurt.

**Buffs:** a spell that lasts is a buff with an end time in game minutes, on the party (Torchlight, Far Sight,
Feather Fall) or on characters (the resistances on each, Stone Skin, Bless, Life Water, ...). The party's show as
icons at the view's top left, a character's along its portrait's top; a hover tells the minutes left. A cast again
renews, never stacks. The message line says when one ends.

**As built** (plan magic-normal-spells, the implementer's choices, open to change):
* Without See Life a monster's info hides its health ("? / max", an empty bar) and, below expert, its states.
* The minimap shows monsters only under Far Sight: every living one as a red dot; the corpses (their loot) from
  expert; the peaceful ones in yellow from master; at grandmaster armed traps (red) and shut secret doors (white) too.
* Torchlight's radius by rank: 15, 20, 25, 30 m (the lantern of every night outdoors: 10 m, weaker; Time). Feather Fall prevents a fall's damage (Movement,
  Falling).
* Turn Undead (the `undead` column of monsters.tsv): the undead in sight within 30 m flee for its length; at normal
  only the unhurt; any hit ends it.
* Steady Mind refuses a new fear while it lasts (nothing frightens yet).
* Sparks (the user, 2026-12-16; MM6-8's): thrown in a fan, they fall and bounce off the ground and walls, then lie
  glowing on the ground for 4 seconds of real time (4 game minutes), like mines: the first monster that comes near
  (0.8 m past its edge) or that one meets in flight takes a spark's damage; unused ones fade.

**Spell scrolls** (the user, 2026-12-20; plan [spell-scrolls](plan/solved/spell-scrolls.feature.md)): a spell
cast once from an item, by anyone, no mana. The Christian form a scroll (2 x 1 cells), the Baltic one a rune stick (1 x 2,
read with rune lore), the same otherwise. Dungeons whose puzzles need a spell (the Sorcerer's proving grounds:
plan [sorcerer-proofs](plan/sorcerer-proofs.feature.draft.opus.md); the first, the fire proving grounds in Pagirys,
needs Fire Bolt; the other three in the three regions of the duke's errand: water Belozersk, earth Medvėgalis, air Ritterburg) have a magic shop in their town that sells the scrolls.
As built (the implementer's choices, open to change):
* Every normal spell has both, `scroll_<spell>` and `rune_stick_<spell>` (`items/scrolls.tsv`), cast at level 5,
  normal rank (an expert spell at expert, a stick only where it has a stone); one look per school. The price: about a third of the book's or the stone's.
* Cast by dropping it on the paper doll of who reads it (as a potion is drunk): the screen closes, an aimed spell is
  aimed as from the spellbook. It is gone only once cast: Escape, or no monster in view, keeps it.
* A scroll needs Letters and Latin (as the spell books), a rune stick rune lore: a Baltic Fighter reads sticks, not
  scrolls. The insane, and who cannot act or is still recovering, cannot; a cursed one's fumble loses it.
* The Guild of Fire in Laumkiemis sells sticks of Fire Bolt and Torchlight, the Guild of Air all three air ones, to
  members as their other wares. Every guild buys scrolls. Kernavė's guilds sell none yet (the magic shop's plan).

**Magic shop** (the user, 2026-12-21; plan [magic-shop](plan/solved/magic-shop.feature.md)): open to all, not a
guild; sells scrolls or rune sticks, rings, amulets, belts, boots, gloves and cloaks, some enchanted, some plain. Shops
never sell unidentified items. It teaches identify item and repair. Most towns have one; Pagirys does not.
As built (the implementer's choices, open to change): the first is Kernavė's, Skaistė's charm house in the Baltic
district by the square. The town serves both faiths, so it sells scrolls and rune sticks. Six enchanted pieces lie beside
the plain stock, rolled on its rings, amulets, belts, gloves, boots and cloaks from `enchantments.tsv` (treasure level 1 to 3, the great Might, Intellect, Personality and Accuracy among them),
one of each, dearer by the enchantment's price factor. The roll hangs on the party's names and the week: other pieces
each First Day ([Trade](#trade), Restocking). It buys and identifies scrolls, jewellery and armour. With none in Pagirys, the sticks of Fire Bolt for the
fire proving grounds come from Laumkiemis' Guild of Fire (its members), or from Kernavė by coach.
Skaistė also has two Potions of the falcon and two of oak bark ([The master potions](#alchemy); plan alchemy-master).

## Movement

Smooth, as MM6-8: a free position and facing, slopes, no grid, indoors and outdoors alike. Footsteps sound by the
surface walked on (grass, stone, wood, water, ...), so every walkable surface in a map has a surface kind.

Two camera modes, switched by a key: free look (the mouse turns the view, as a shooter) and fixed, MM6's classic mouse
(the view keeps its pitch and turns by the keys only, the mouse is a pointer: click a portrait for the inventory, click
the world to interact; the right button held on the world shows the info box of what is under the pointer: a monster's
or a villager's, a door's (where it leads), a plant's or a decor's name; nothing there, no box. Plan
[classic-mouse-mode](plan/solved/classic-mouse-mode.feature.md), the user 2026-12-14).

Keys (plan first-person-movement; changed by plan [key-rebind](plan/solved/key-rebind.feature.md), the user
2026-12-14): W S or up and down walk, left and right turn, A D strafe, Shift runs, X jumps, Page Up and Page Down look,
End looks ahead, Tab switches the camera mode, I opens the character screen, R rests, 1 to 4 select a character, Escape opens the menu, F5 quick saves and F9 quick loads, Z casts the quick spell, C opens the spellbook, Space (or F) uses a door, talks to a walker or takes an item (plan map-links; in the fixed mode a
click on the view too), Q attacks, M opens the map screen (the area with cartography, else the world map; plans [map-screen](plan/solved/map-screen.feature.md), [cartography](plan/solved/cartography.feature.md)), Enter switches the turn mode ([Combat](#combat)); F does what Space does (plans village-npcs,
village-walkers: "F at the door"), B lets a character's turn pass in the turn mode, E is free. Walking 4 m
a second, running 7 (Options' Always run, off by default, swaps it: the party runs and Shift walks; plan always-run); a jump takes off at most at walking speed, so the longest is 3 m (The body).

Falling (plan fall-damage, the implementer's choices, open to change): a landing from 6 m or more (from the top of the
jump or the edge walked off) without Feather Fall takes 10 % of each one's maximum health, rounded up, for every full
metre above 5 (6 m: 10 %, 10 m: 50 %, 15 m: all), from all but the dead and stoned. No armour or resistance cuts it.
It leaves at least minus endurance + 1: unconscious, never dead; the whole party down fades and wakes as after a fight.
Landing in water at least 0.5 m deep halves it. A save made in the air falls only from where it was made. Monsters
and villagers take none.

Water (plan first-person-movement, the implementer's choice, open to change): the party wades in water up to 1 m deep
(its footsteps splash); deeper water stops it as a shore does. No swimming yet; drowning, if ever, is its own plan.
Under Water Walk (plan [water-walk](plan/solved/water-walk.feature.md)) the party walks on the water, its soles 0.15 m under the
surface, from where it is that deep; monsters still stop at the shore. 10 game minutes before the end, out over deep water, the
message line warns. When it ends there the water carries the party back to where it last stood on the ground of this map
(saved; else the nearest shore), also from the foot of a bank too steep to climb: a short fade, a tenth of everyone's maximum health lost, never the last point.
Water walking comes as the expert water spell Water Walk (the user, 2026-12-15).

Blocking (the user, 2026-12-11): trees, decor and living monsters block the party, which goes around them. Each has
a collision box (footprint and height, turned with the object); the party steps onto a box within its step, jumps over
one its jump clears, and is stopped by a taller one (plan object-collision). A tree blocks with its trunk only (the spruce with its low boughs' middle; reeds and ferns block nothing, the hazel bush only low, plan forest-flora). A building blocks with its walls (a box or several: the smithy's open front lets the party in, the gate's way is free; a porch floor and a pier's deck are a step up, plan village-buildings). A
monster is never stood on: it blocks a walk however low it is, a low one is jumped over; a dead one blocks nothing.

## UI

Decided in a refine (2026-12-11; plan party-ui). The 3D view fills the window; one framed party bar across the bottom:
four portraits (health and mana bars, the worst condition as the face and an icon, an info box with the numbers on a right-click), the
selected character (keys 1 to 4 or a click), a message line above it, a compass and a north-up minimap with a party
arrow in its right end, a spellbook button (key C). Every screen (the character's, the spellbook, a building's) takes the whole window above the bar, no world around it; only small prompts stay boxes over the view (plan [full-screen-screens](plan/solved/full-screen-screens.feature.md)). The look: dark oak and iron (the user's pick at the play-test, 2026-12-11), with dark stained wood fields and light
bone text since plan [dark-character-screen](plan/solved/dark-character-screen.feature.md) (the user, 2026-12-13: darker, like
MM6-8); the inventory grid granite setts, a cut stone a cell (marble was rare in the Baltic lands; granite paved the old
town streets). Granite, dark wood and iron is the UI's main design (the user, 2026-12-13): buttons are granite blocks,
the primary one red granite; panels framed in iron with rivets; the birch skin (birch bark, linen, Baltic woven ornament
bands in red and white) stays as `--ui-skin birch`. The pictures are PNGs, repainted without a rebuild ([ui.md](ui.md)). Portraits (plan [portraits](plan/solved/portraits.feature.md)): 24 faces of our own, 12 men and 12 women (`portraits.tsv`): 8 Baltic, 4 Germanic, 4 Slavic and 8 variety faces ([Looks of the peoples](#looks-of-the-peoples)),
tied to no class, any member any one (all four the same too); the portrait sets the sex, read-only on the creation
screen (plan [portrait-sex-name](plan/solved/portrait-sex-name.bug.md)), rendered from the paper doll's figures (the user's word,
2026-12-12: `tools/portraits.py`, a brushed finish). Faces by people (the user, 2026-12-17): Baltic, Slavic and Germanic faces, a homeland's first on the creation screen, Baltic the default party's and the villagers'; the 8 faces of today stay for variety, not the default (plans [baltic-faces](plan/solved/baltic-faces.feature.md), [slavic-faces](plan/solved/slavic-faces.feature.md), [germanic-faces](plan/solved/germanic-faces.feature.md)). Each has 7
expressions: neutral, hurt, afraid, sick, unconscious, dead, stoned; the face is the worst condition's (weak, poisoned,
diseased sick; afraid, insane, paralysed afraid; cursed neutral), and the hurt face for 0.7 s after any loss of
health while the character is awake. The portraits live (plan [living-portraits](plan/solved/living-portraits.feature.md); the
user, 2026-12-21): a neutral face on the party bar blinks every 2 to 6 s (at times twice), and every 8 to 25 s does something else: mostly
a glance (the whole head turns left, right, up, down or up aside for about a second), rarely a head roll or a yawn
(more yawns from 22:00 to 5:00). Each member has its own random times. They live on in turn mode and behind a screen, while
the world waits. No other face moves (hurt, sick, afraid, unconscious, dead, stoned), and a hit cuts an act short.
The village's people and the creation screen's faces stay still.

Main menu (plan main-menu; the user, 2026-12-18): the game starts on it, MM's way: New game, Load, Save, Options,
Credits, Exit, as granite buttons under the game's name over a still of the village (Pagirys at evening). Escape in
the game (no screen open) opens it over the paused, darkened view (the clock stops), Resume first; the party bar hidden.
Arrows, Enter and Escape (back a page) or the mouse. New game: the party's creation (Escape there: the menu again),
then the first region's start; in the game New game, Exit and Load ask first ("Unsaved progress is lost", No focused)
only when there is unsaved progress (more than 3 s of play since the last save or load). Load and Save (plan
[save-load](plan/solved/save-load.feature.md); the user, 2026-12-18): ten slots and a quick save (F5 saves at once, F9 loads it, no question),
kept in the user's data dir (`~/.local/share/magic-sword-rpg/saves/`). Load (at the title and in the game) lists the
used slots newest first, Save (in the game, not while the party is down) all ten in order; each row its name, the
chosen one's picture of the view when saved, its map, game day and clock, play time, date saved and the party's
faces. Save asks the save's name (default the map and the date, or the slot's old name) and asks before overwriting a
used slot; after it the menu's main page again (Exit asks nothing). A broken file shows "Can't load" and can't be
chosen. Credits (plan [credits](plan/solved/credits.feature.md)): a page of `content/credits.txt` (the team,
"inspired by Might and Magic", the assets from others with their authors and licences, the tools, the notice that names
and story are fictional), scrolled with Up, Down or the wheel; Enter, Escape or a click goes back. A plan that adds an
asset from someone else adds its line there.
Options (plan [graphics-options](plan/solved/graphics-options.feature.md)) has three tabs, by a click, Q and E or Tab: Graphics (full
screen, resolution, brightness, UI scale, VSync, texture filtering off to 8x: the ground and walls seen aslant, Show
FPS: the frames a second in the view's top right corner, off by default, F3 in the game too), Sound (sound and music
volume), Controls (mouse sensitivity in free look, invert mouse, always run). Every quality setting to come gets
its row on Graphics. Apply takes the changes of all tabs, at once, and keeps the page open, Back drops what was not
applied; kept in
`~/.config/magic-sword-rpg/settings.ini`, command-line flags win. The UI scale (plan
[ui-scale](plan/solved/ui-scale.feature.md)), 70% to 130%: the party bar, its messages and the buffs smaller or
larger. The screens get smaller with it; at 100% they fill the window's height already, so above that the bar grows and
they keep what is left over it (a little smaller, never over the bar). The menu, the creation and the loading screen
are never larger than at 100%.

The character's screen (plan inventory-screen; rework decided with the user 2026-12-12): a click on the selected character's portrait (or key I) opens it over the whole view, no world around it (MM's way; the user,
2026-12-14, plan [full-screen-screens](plan/solved/full-screen-screens.feature.md)), the bar stays. MM7's layout: the grid on the left, a tall
paper doll panel on the right (a rendered room behind the figure), buttons under the grid: Stats, Skills, Inventory,
Exit. Info shows on a right-click only, MM6-8's way: no hover tooltips; the info box shows while the right button is held and goes on release (user 2026-12-13, plan
right-click-info). The paper doll is MM6's: no slot wells, a figure per portrait (8, the head matching the face), items drawn on
the body; armour looks the same on every figure (one base body, pose and proportions; not MM7's per-sex armour). The
bodies, items and room are rendered in Blender from one camera so the layers line up (`tools/paper_doll.py`). Drawn
back to front: the cloak and the ranged weapon (slung on the back), the figure, body armour, boots, gloves, belt,
amulet, helm, shield, the main-hand weapon held upright in the right fist (the fist drawn again over it); the figure stands relaxed, MM8's way (arms down, turned a little, the weight on one leg); rings are
too small for the body and stand in a column at the panel's right edge (MM shows none). Items drag with the pointer
(taken by the cell clicked) within the grid, onto the doll anywhere (to the item's slot; a ring to the first free
ring), off the doll by the topmost picture under the pointer (its pixel, not its box), onto a portrait (that
character's first free cell). A refused drop puts the item back and the message line says why (no skill, the rank too
low, the wrong slot, no room). A worn item dropped on a taken slot swaps (the user, 2026-12-14, plan
[inventory-ux](plan/solved/inventory-ux.feature.md)): what is in the way (a two-handed weapon takes off the sword and the shield; a shield the
two-handed weapon) goes into that character's grid, first free cell each, not onto the pointer; no room for all of them:
refused, nothing changes. A potion dropped on the doll is drunk by that character (its effect, the potions table's
`effect` and `amount`: heal, cure_poison; might and resist for a time, [Alchemy](#alchemy)), even when it does nothing now (MM's way); on
a portrait it goes into that character's pack. The dead cannot drink. Stats and Skills show their page in the grid's place (plans
character-stats-page, character-skills-page). A portrait shows that character. An Awards page (plan [awards-page](plan/solved/awards-page.feature.md), MM's; the fourth button, key A): the character's
own knowledge (plan knowledge-per-person), the party's path (plan path-choice), promotions and quests done, a heading per kind, each in the order earned; a
right-click on a row its longer text; a long list scrolls with the wheel. A quest done is awarded to all four, a
promotion to the one promoted (`content/tables/awards.tsv`; granted by the quest and promotion code; `honorary_*` to all four of a party without the class).

The Skills page (plan character-skills-page, MM6's look; user 2026-12-13): "Skills for Name" and the skill points in
a header, two panels: Weapons then Magic left, Armour then Misc right; each group a heading with "Level", then only the
skills the character knows (MM's way: unlearned ones hidden; a group with none its heading alone), the rank after the
name (none for normal), the level right. MM7's rule spends the points: a skill from level N to N+1 costs N+1 points, no
level cap (a rank caps only what a trainer teaches); a skill the points can raise now shows green, a click raises it,
else the message line says why ("Needs 5 skill points"). A right-click: what it does (skills.tsv's text), its level
and rank, the next rank and its level, the class's highest rank, the next level's cost.

## World

Units: metres, Y up (`BodyTuning::EYE_HEIGHT` in `src/world/body.h`). The world is outdoor regions and indoor maps, in our own
line-based text format ([Maps](#maps)).

## Maps

Decided in a grill session (2026-12-11); the plans that build it, in order: map-outdoor, map-tools, map-indoor,
first-person-movement, map-links, map-movers, map-check (`tools/plan.py find map`).

**Files.** Our own line format: one keyword per line, one entity per line, `#` comments, metres; parsed at the boundary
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

**Header** (plan map-common). Both kinds start with the same lines, read by one parser (`readHeaderLine`,
`src/world/map_lines.h`), each once: `region NAME` / `indoor NAME`; `title WORDS...` (the name shown: travel prompt, loading
screen, arrival, map screen; plan kernave-city); `faction ID` (plan reputation); `music FILE` (plan map-music); `ambience ID` (plan nature-ambience); `wake MAP`:
where the whole party wakes after it went down, at that map's start (a region's `start`, an indoor map's first
entrance); without one, at this map's own start. An indoor map without a `faction`, `music`, `ambience` or `wake` line
takes the one of the region its first `exit` leads to; `none` as the value says none and stops that (a house with no
birdsong). The checker wants a `wake` map that is there; the faction must be a factions.tsv id; the `music`
track a file in `media/sounds/music/`; the ambience `nature` for a region, a file in `media/sounds/nature/` for an indoor
map (`checkAmbience`). A region's alone:
`hostile [until QUEST]` (plan food-as-days): a rest there eats 2 food, from the quest's end 1; without `until` always.
An unknown quest is a map error; an indoor map takes no such line (a rest there eats 3). In the game every map has a `MapCommon` (`src/game/world_scene.h`: its name, header, decor boxes and looks),
`common(world)`.

**Outdoor regions.** A heightmap (16-bit grey PNG) and a surface map (indexed PNG, one surface kind per cell, its
legend in the map file) on a grid of 2 m cells, 256 x 256 per region (512 m square); one water height per region; the
placed things (models, monsters, NPCs, doors, triggers) as text. The surface kind drives the ground texture, the
footstep sound and walkability (deep water). Regions load whole, no streaming.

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
A region's `monster` line may end in `once` (after its `id KEY`): killed, it stays dead ([Reset](#reset)); indoors an error.

`sound KIND X Z [radius METRES] [path X,Z;X,Z...]` (plan nature-ambience): a `river`, `lake` or `bog` heard in full
within the radius of its point, or of the line on through the path. The checker wants water (moss for a bog) within the
radius of each point.

`item ID X Z [yaw DEG] [id KEY]` (indoors `X Y Z`; plan promotion-quests) lays a quest item on the ground, drawn as
the decor row its `lies` cell names (`items/quest.tsv`): picked up once, by anyone, with the use key or a click within
2.5 m, into the selected one's grid or the next one's with room; with room nowhere it stays ("No room for the ...").
It lies there whether its quest is given or not.

**Indoor maps.** Sectors, as Doom and Build: 2D polygons with a floor and a ceiling height (slopes allowed), walls
between them. Sectors may overlap in plan view when their height ranges do not (a gallery over a hall, a bridge over a
chasm); two sectors join through a shared edge where their heights meet; intersecting volumes are an error. The game
builds the mesh at load. Real 3D shapes (railings, statues) are placed MD3 models with a collision box (in the model
table; Movement, Blocking).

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

**Looks.** A sector names its floor, ceiling and wall textures; a `wall` line overrides one edge. Textures map in
world metres (2 x 2 m by default, a scale and offset per face). Every surface texture has a normal map (`<name>_n.png`,
as dungeon-crawl's surfaces), indoors and on the terrain, generated by Python texture tools; a texture table names
each one's surface kind. Lights: `light` entities and light-carrying decor models, an ambient level per map; the 16
nearest are drawn (`MAX_LIGHTS`), the checker warns where more meet. Baked lightmaps maybe later.

**Moving parts.** A mover moves a sector's floor or ceiling between two heights (a door lifts its ceiling, a lift its
floor, a secret wall is a door with a wall texture), triggered by use, a switch, stepping on a sector or a key item.
Doors and lifts first; traps and secret finding are their own plans.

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

**Chests** (plan dungeon-chests, 2026-12-24; the agent's choices, open to change; after MM). `chest ID X Z level N [yaw DEG]
[gold DICE] [items N] [key ITEM] [trap KIND DIFFICULTY] [holds ITEM...]` (indoors `X Y Z`; `holds` last), its front to the south at yaw 0.
Opened once with the use key or a click, from 2 m and in sight: gold into the purse (LEVEL d20 x 5 without its own dice; hired
help takes its share), then N items (1) of the treasure level N (1 to 6, or the one below, as a corpse's; always so many)
and those it `holds` into the selected one's pack, else the next one's with room. What finds no room stays, and is tried
again. `key`: some member must carry it. Rolled at the opening, not before. The save keeps what is opened and what was
left; no new screen, nothing on the map screen. Placed: the bat cave's nook (level 1); the bog cave's dry nook (2) and peat
bank (3, a healing potion); the fire proving grounds' east nook (3, a potion of fire resistance) and the hall of the
bowls (2). The checker: on a dry floor or ground, in reach.

**Traps and secret doors** (plan traps-secret-doors, 2026-12-26; the agent's choices, open to change). A thing has a
difficulty, 1 to 20; a skill's power is its level x 1, 2, 3 by rank, a grandmaster's enough for anything (as Identify
item). Enough or not: no roll. **Perception** is the party's best conscious member's and works by itself, in sight, from
4 m (a chest) or 5 m; **disarm traps** is the selected character's.
* The traps ([traps.tsv](../content/tables/traps.tsv)): poisoned needle (2d6 poison and poisoned, who opens only), flame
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
* Far Sight at grandmaster: armed traps red, shut secret doors white on the minimap, in its radius, perceived or not.
* The save keeps what is seen and spent. The checker: a trap's sector and kind, what a secret door hides is reachable, and
  no monster, lying item, mark or exit (what a quest may need) only behind one.
* Placed: the bat cave's chest (needle 2); the bog cave's nook (needle 4), peat bank (foul air 8), narrow way (stones 6),
  a small peat room off the root chamber's east side (door 6, a chest of level 3); the fire proving grounds' east nook
  (flame 8), way east (flame 5), a keeper's cell west of the hall of the first fire (door 8, a chest of level 3).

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

**Links.** A door's target is a building screen (`screen <building-id>`: a picture of its inside with buttons and text; houses, shops, temples, guilds, taverns have no 3D interior, MM's way) or an indoor map (`map <name>
entrance <id>`). Indoor maps have named entrances, and their exits lead back. A region names its neighbour on each edge
and the travel days; walking off the edge asks to travel. Stables and boats are building-screen services (in the
building data, not the map).

**Church and temple** (the user, 2026-12-20; plan [church-temple](plan/solved/church-temple.feature.md)): both faiths
alike, a building screen with two paid tiles, each at the building's fixed price
(`buildings.tsv` `heal`, `donate`; no haggle, no membership, no shared tongue needed). Heal: the whole party back to full
health with no condition, the dead and the stoned too (MM's temple; the agent's choice), mana not; greyed when nobody
needs it. Donate: 20 to 100 gold, a thanks; it raises the party's
name in that land ([Reputation](#reputation)).
Kernavė: the church (Father Dietmar) and, across the square by the oak, the temple of the old gods (Skirgaudas the
žynys, who also teaches rune lore), 50 gold for either service; both teach merchant, meditation, learning and identify
item. Belozersk's church (Father Savva) is the same: 50 gold for either, the same four skills.
In Kernavė's temple sits a second person, Girstautas, with the four proofs and no service: a building's services are those of
the first of its people in npcs.tsv (plan proofs-giver).
Laumkiemis: the grove's temple (Girdvainis the vaidila), the same service and lessons, 40 gold to heal, 20 to donate.

**Bathhouse** (the user, 2026-12-19 and 2026-12-22; plan [pirtis](plan/solved/pirtis.feature.md)): our own service, not
MM's. A building screen with one paid tile, a steam bath for the whole party at the building's fixed price (`buildings.tsv`
`steam`; no haggle, no shared tongue needed): two hours pass, everyone gets their health back and is no longer weak (the
agent's choices). Mana stays a rest's, poison and disease the herb woman's, the rest the church's; no help for the dead or
the stoned, the diseased only wake. Greyed when nobody needs it. The Baltic one is the pirtis, a smoke bath without a
chimney, its bath whisks (vantos) drying under the eave: Kernavė's on the river bank by the north road (Žygintas, 15 gold),
Medvėgalis' by the bog track (Daugailė, who speaks only Baltic, 10 gold). The Slavic one is the banya (plan
[banya](plan/solved/banya.feature.md)): the same rule, a bright log house with a whitewashed stove chimney, a blue and white carved
gable and green whisks on its porch: Belozersk's on the bank between the landing and the lake (Bratila, who speaks only
Slavic, 15 gold).

**Walking and the coach** (the user, 2026-12-20 and 2026-12-22, plan [coach](plan/solved/coach.feature.md)). The
nearest place is 5 days away on foot, 1 or 2 only by coach: that is the coach's appeal. Pagirys - Kernavė 5 on foot, 1 by
coach; Kernavė - Medvėgalis 7 on foot, 2 by coach (the user, 2026-12-22; plan
[coach-medvegalis](plan/solved/coach-medvegalis.feature.md)). Every coach from Kernavė costs 20 gold a day (the user, the same day and
plan: Pagirys 20, Medvėgalis 40); Kernavė - Ritterburg 7 on foot, 2 by coach, 40 gold (plan order-town); Kernavė - Belozersk
the same (plan [slavic-town](plan/solved/slavic-town.feature.md)). Walking costs food: each day eats 1 (plan food-as-days), the
prompt says so ("Travel to Kernavė? It takes 5 days and 5 food."). Short of it (the agent's choice): never refused; the
prompt warns, the food goes to 0 and everyone who eats arrives weak. A
stable's coach rides from stable to stable, for gold (from Laumkiemis 30 the party, from Medvėgalis 40), with no food
and no danger on the road (once there is any).

**Coach schedules** (the user, 2026-12-22; plan [coach-schedules](plan/solved/coach-schedules.feature.md)). One
stable a town, its destination changing with the day of the week, one a day at most. **The schedule is listed nowhere**:
no text, tile or note names the days or another destination; the player finds it out by coming back (Items,
Unidentified items: the game keeps small secrets). The building screen has one tile, today's ("Coach to Kernavė: 1 day,
30 gold"), greyed with the fare in red for a short purse; a day with none has no tile and the text is "No coach leaves
today." The party gets out in front of the other stable's door. The days (the agent's):

| Stable | To | Weekdays |
|---|---|---|
| Kernavė | Pagirys | 1, 5 |
| Kernavė | Medvėgalis | 2, 4 |
| Kernavė | Ritterburg | 3, 6 |
| Kernavė | Belozersk | 7 |
| Laumkiemis | Kernavė | 1, 3, 5, 7 |
| Medvėgalis | Kernavė | 2, 4, 6, 7 |
| Ritterburg | Kernavė | 2, 4, 6 |
| Belozersk | Kernavė | 2, 4, 6 |

The seventh day is a day off for the coaches of Slavic and Germanic towns (the user, 2026-12-22); the Baltic
stables, Kernavė's among them, run. `bin/mapcheck` refuses such a ride out of a `slavic` or `germanic` region. The routes are building data: buildings.tsv's `coach`, `REGION
STABLE DAYS GOLD WEEKDAYS` (digits 1 to 7), several apart by `;`; the checker wants each region there, its door to that
stable and a coach back on some day. The agent's choices: no stable keeper to talk to (no tongue is needed), the coach
leaves at any hour.

**Locked ways** (the user, 2026-12-22; plan [travel-locks](plan/solved/travel-locks.feature.md)): travel that is not
granted yet is not offered. An edge (`edge SIDE REGION DAYS needs QUEST`) or a coach route (`REGION STABLE DAYS GOLD
WEEKDAYS needs QUEST`) names the quest that opens it: until that quest is done there is no prompt, no name on the map, no tile
and no message, as if there were no neighbour. Opened, it stays open (the quests done are saved). First use: the way to
Vilkakalnis, the party's own land (`steward_roof`): Pagirys' east edge. Behind `needs`, an edge can ask for company
(plan fort-steward): `with NPC` following and `carrying ITEM` in the packs, `until QUEST` is done; else that person (or
the message line, when they are not there) says what is missing, and nobody leaves.

**Plots and stages** (plan map-stages; the user, 2026-12-26: the party builds a village and a fort at Vilkakalnis, a building
takes 5 to 30 days, a raid can burn it). Map content that follows the story, on regions only:

* `plot ID X Z yaw DEG [fixed BUILDING]`: a place for a building, 13 x 13 m, level (half a metre at most), nothing else on it, its front to the
  south at yaw 0. It is a `ruin` until a building is ordered, a `scaffold` until its day comes, then `built`: its door, keeper and picture are the
  building's (buildings.tsv). It can burn (`burnt`) and be built again. Which buildings, their models and days:
  [plot_buildings.tsv](../content/tables/plot_buildings.tsv); one of each on a map; a `fixed` plot takes its own alone. A craftsman set for the
  building is the only one inside; none set: whoever npcs.tsv puts there.
* `from QUEST` and `until QUEST` at the end of a `decor`, `monster`, `walker` or `door` line: there once the quest is done, until it is done.
* `camp MODEL screen BUILDING from QUEST` at the end of a `plot` line (plan fort-steward): an old fire pit lies before the plot; from that quest on the decor model, its door to that building's screen, stands there in the ruin's
  place, a camp, until a building is ordered: the plot stays free for it. By a camp the party rests and waits, enemies near or not.
* What stands changes when the party arrives or has let time pass (a rest, a wait, a night at an inn), never before its eyes: the map is then
  loaded anew round it, so the boxes, the walk grid and the monsters' ways follow. Orders and raids come with the fort's plans; the rules are
  `orderBuilding` and `burnPlot` (`src/world/map_stages.h`).
* `bin/mapcheck` checks such a region twice: as a new game finds it (ruins, no quest done), and with every quest done and a house as large as the
  plot on every plot, its front in reach. The table's check holds each building to that: its boxes on the plot, the way to its door free.
* The save keeps each plot's building, craftsman, day and fire (`plot`); an older save has ruins.

**Vilkakalnis** (plan [vilkakalnis-region](plan/solved/vilkakalnis-region.feature.md); the user, 2026-12-26 and 2026-12-27; the layout and numbers
the agent's, open to change): the party's own land, east of Pagirys, 5 days on foot, no coach. Its story: [game-lore.md](game-lore.md#vilkakalnis).

* **The road.** Old, from the ford of Pagirys round the bog to its east edge. Until the duke's errand is done young trees stand on it (`until`)
  and nothing is offered; then stumps and stacked wood lie beside it (`from`), and Rimvydas and Butrimas speak of it.
* **The place.** A stream (Vilkupis, waded knee-deep), old fields under young birches, the burnt village round its green, the hill 32 m above it
  with a burnt palisade on its rampart, one ramp along its south flank (9 degrees; walked, never jumped) to one gate, the old hall on top. Burnt
  35 years ago: black beams, moss, birches inside the houses, no ash.
* **Plots** (all empty now, the ground level and kept clear by `decor.py`): `village_west`, `village_road`, `village_north`, `village_east`, `fort_west`,
  `fort_south`, `fort_east` for any building; `dwelling` on the hilltop; `church` by the village, on the burnt holy building's place. The steward's tent stands on `dwelling` until it is built.
  `fixed` is added to `dwelling` and `church` by the plans that bring their buildings.
* **Who holds it.** The village (easy at level 9): rats, bats, three diggers. The ramp, the gate, the yard and the hall (fair, a rest between two
  fights): diggers, fighters, smiths, the headman. By the mine's mouth two diggers and a fighter. Wolves in the north-east. Every enemy has a key that begins
  with `village_`, `fort_` or `mine_`: a quest that wants a place cleared asks for the keys, since the same kinds live in all three.
* **Clues of the scouts**, no name to them: a fire a year or two old in the wood behind the hill, by it a foreign buckle; a scroll in an unknown
  tongue in the headman's hoard.
* **The mine's mouth**: a plank door in the hill's north side (330 118), open from the first day (Monsters, The old mine).

**Link details** (plan map-links). Maps name each other by their directory in `content/maps/`. Outdoors `door X Z
screen ID [yaw DEG]` or `door X Z map NAME entrance ID [yaw DEG]`: the yaw is the way out, the party coming back out
stands 2 m in front of the door that way, looking that way. Indoors on a sector's wall: `door SECTOR EDGE screen ID`,
`door SECTOR EDGE map NAME entrance ID` (another indoor map), and `exit SECTOR EDGE map REGION [entrance ID]` back out,
to the region's door that leads to this map (to that entrance, if named; else the first). A door is used within 2.5 m
of it (a wall door from its sector's side and floor), within 60 degrees of the way the party looks; its name shows on
the message line when it comes in reach. Walking to within 0.6 m of an edge with a neighbour asks once; after a no it
asks again once the party went 3 m from it. Yes arrives 2 m inside the neighbour's opposite edge, as far along it,
looking the same way. Every arrival moves to the nearest walkable ground (a footing, no wall or box, no water deeper
than it wades). The travel days pass on the clock ([Time](#time)); on foot they eat food. The building screen shows the building's people ([People](#people)).
A `walker ID X Z [radius R] [path X,Z;X,Z...] [yaw D] [practice X,Z]` line places a villager in a region's street (plan village-walkers;
`yaw`: the way one that only stands looks, plan leitis-guards):
an npcs.tsv row with a model; the checker wants its place and path points within reach of the party.

**The body.** The party is one cylinder, radius 0.4 m, height 1.8 m, eyes at 1.6 m; it steps up 0.5 m, walks slopes
up to 40 degrees, jumps about 1 m up and 3 m across, takes fall damage from 6 m. One tuning header in the GL-free
library holds these (`src/world/body.h`); the movement and the checker both read it.

**Checks.** `bin/mapcheck`: no warnings on any shipped map. Errors: an unreachable door, entrance, spawn, forage spot or treasure; a
link without its way back; an arrival on unwalkable ground; intersecting sector volumes; a key behind its own door;
a walker's path that a fence shuts with no gap, a walker or a monster placed in a wall (plan creatures-fences).
A path that needs a jump is reported, not failed; a one-way drop needs another way back or an `intended` mark. A bare
unreachable area is fine.

**Check details** (plan map-check; the agent's choices, open to change). `bin/mapcheck [-v] MAPDIR...` moves the body
with the movement itself (`moveBody`, body.h, the decor's boxes; monsters move, they block no way): from every arrival
(a region's start, the fronts of its map doors, every 8 m along an edge with a neighbour; an indoor map's entrances) it
walks a grid's step (indoors 0.5 m, outdoors a 2 m cell) eight ways from every place reached, and jumps where a walk is
stopped or drops. Movers start at FROM; one is free once its trigger is in reach (a `use` face or standing in it, a
`step` on its floor, a switch naming it): a door then stands open, a lift at either end (the party rides it). A key
counts as carried: no map places items yet, so "a key behind its own door" and "an unreachable treasure" wait for the
plan that places them. Errors: a door, exit, switch, mover's trigger or monster (within 3 m) out of reach; an arrival
with no walkable ground within 2 m; a link to a map that is not there, an entrance it lacks, or with no way back (a
region door and the map's exit to it, two indoor maps' doors, two regions' opposite edges); a place reached with no
way back to a way out (an exit, a map door, an edge with a neighbour, the region's start), once per such area, at the
one-way drop, slope, jump or arrival into it. Warning: more lights than the game draws (16) reaching one place. Notes
(`-v`): the places reached, those only a jump reaches, the sectors never stood in. Errors and warnings fail `make
check`. No map needs an `intended` mark yet; it comes with the first one-way drop meant so.

**Tools.** No graphical editor yet: agents write the text, the user reviews pictures. A top-down render of any map
(outdoor: shaded heights, contours, surfaces, labelled marks; indoor: sectors by floor height, walls, doors, a height
filter). `tools/map/region_gen.py` makes a region's first draft from a seed; from then on its PNGs are the source,
edited with `tools/map/terrain.py` (raise, flatten, smooth, paint), never generated again. Its decor: `tools/map/decor.py`
scatters trees and bushes by surface and area and places a set of decor (a farmstead) at a spot, each run in a marked
block of region.map that a rerun replaces (plan decor-tool); hand-placed lines stay. `tools/map/dungeon_gen.py` makes an
indoor map's first draft from a short text of rooms and the ways between them (passage, slope, stairs, door, secret door, crawl;
plan dungeon-draft): run once too, then `indoor.map` is the source; the monsters, chests and decor are the author's. `bin/game --map PATH --at X Z`
(with `--shot`) shows a place at ground level.

## Items

Decided in a grill (2026-12-11; plan data-tables). Tables in `content/tables/` as TSV, opened in a spreadsheet for
balancing. Items a file per kind in `content/tables/items/` (melee, ranged, armour, jewellery, reagents, potions,
quest, books, runes, scrolls, misc), one id space. No weight: the inventory grid is the limit. Unidentified items show as "Unknown"
and their type ("Unknown sword"); their magic (bonuses, effects) does not work until identified (user, 2026-12-11; plan
unidentified-items). Combat numbers as MM's:
a weapon's skill, damage dice, attack bonus, two-handed; armour's skill (light_armour, medium_armour, heavy_armour,
shield; plan character-skills-page) and armour value; any rank of the skill uses an item, unless its table gives an
optional rank requirement (user, 2026-12-11; plan item-skill-ranks). Every weapon and armour skill has at least one item
of the normal rank (the user, 2026-12-13; plan [mail-armour-item](plan/solved/mail-armour-item.feature.md)):
medium armour's is the mail hauberk (armour 10, 120 gold), its starting item too, sold by the smiths Reinhold and
Kuzma; Kuzma alone teaches the skill (with spear; Reinhold's three lessons fill his tiles).

**Readable items** (plan [invitation-letter](plan/solved/invitation-letter.feature.md)): a book or quest item names a
`text`, `content/texts/<group>/<id>.txt` (plain lines, a blank line between paragraphs, `#` comments); its right-click
info box shows the text after the description, a gap before each paragraph, the long lines wrapped. The duke's letter of
invitation (a quest item, 1 x 2 cells, `tools/textures/letters.py`) is in the first character's grid at every new game.

**The item info box** (the user, 2026-12-21; plan [item-info-box](plan/solved/item-info-box.feature.md)), the classic MM
look ([ui.md](ui.md)): the picture, the name in gold, `Type: Light armour`, a line a number (`Damage: 3d3`, `Armour: +6`,
`Special: Might +3`), a description, `Value: 40` (0 for a quest item) and a red state: "Broken", "Not identified". Every item row has a `description`,
one to three sentences in our own world's voice (dry, concrete, Baltic; nothing from MM's texts): a reagent's ends with how
to use it, a quest item's starts "Quest item:". The Type comes from the skill, the slot or the kind; a `type` column
overrides it (a key, a letter). An unidentified item shows no description and `Value: ?`: both would tell what it is.

**Pictures and the paper doll**, MM6-8's way: one flat picture per item, the same size in the inventory grid (its grid
cells from its pixel size) and on the paper doll. A worn item is modelled on the doll's one base body and rendered
there (`tools/paper_doll.py`): its picture is its doll layer cropped to whole cells, its row's `doll_offset` that
picture's top left on the doll's picture; an item without one is centred on its slot's place. Weapons stand upright
in the hand, blade up, their pictures tight in MM's cells (a dagger 1 x 2, a sword 1 x 4, a staff 1 x 5, a spear the
grid's 9 rows): long ones are shorter on the doll than in the world. A helm, boots, gloves, a belt and a cloak
need no skill (MM's way); body armour and shields do. Slots: main hand (a two-handed weapon
takes the off hand too), off hand, ranged (its own slot: everyone shoots and swings without a swap), head, body,
cloak, belt, hands, feet, neck, six rings. A piece may cover several slots (armour with boots: `covers body feet`).
**Folded items** (plan [foldable-items](plan/solved/foldable-items.feature.md)), MM6-8's way: a foldable item lies
folded in a grid (a character's, a shop's) and while dragged, and shows whole on the doll and in its info box. It is
foldable when `<picture>_folded.png` lies beside its picture; its cells come from that one. The only one now: the cloak,
2 x 1.
The pictures are `media/textures/inventory/<id>.png`, 64 pixels a grid cell; the worn items' by `tools/paper_doll.py`,
the others rendered flat from the item's model by `tools/item_pictures.py` (a placeholder tile where no model exists
yet).

**Leitis gear** (plan [leitis-gear](plan/solved/leitis-gear.feature.md)): the duke's guards' mail coat with the red surcoat,
pavise, conical helm and long spear, the best of their kind short of relics, for anyone with the skill at master (the helm
needs none). The spear is one-handed, so that it goes with the shield. Nobody sells or drops them yet.

**Enchantments**, MM's random bonuses on a base item ("Long sword of Fire"): one table (`enchantments.tsv`); each
applies to weapons, worn items (armour and jewellery: the protections) or any, and every effect has at least one row
(plan repair-identify-in-use, numbers open to change). The attributes, hit points, spell points and armour come small at
treasure levels 1 to 4 or 5 (1d5, ×1.5 price); Might, Intellect, Personality and Accuracy have a great form at levels 3 to
6 (2d5+5, ×3), armour at 4 to 6 ("of Stone Walls", 2d4+5, ×4); the six resistances and the four weapon damages (fire,
frost, air, earth) start at level 2. The lowest level is the Identify item power needed, so the great ones need more.

**Broken items** (plan [repair-skill](plan/solved/repair-skill.feature.md), MM's). A monster's `break` column
(monsters.tsv, a percent: the ooze 10, the old bear 8, the withered keeper 6, the Order's
and the Leitis guards 5, the drowned walker 4; other beasts none) is the chance that a hit of it that lands breaks one of
the victim's worn items, picked at random among the unbroken ones (weapons, armour, rings, amulets): "Ooze bites
Darius for 4; Darius's Sword breaks!". A broken item (`Item::broken`, saved) stays worn but gives nothing: no armour,
no damage (a broken weapon fights as the fist), no enchantment; it is drawn red in the grid, on the doll and in a
shop, its info box says "Broken" and the Repair power it needs; it sells for a quarter. Mending: an item's
difficulty is its value over 30 gold, rounded up (a sword 4, plate armour 10, an enchanted ring by its enchanted
value); a character's Repair power is the skill's level times its rank's factor, as Identify item's (normal 1, expert
2, master 3), grandmaster mends anything. A right-click on a broken item on the character's screen: the party's
best conscious repairer tries; a refusal says what it needs ("The Plate armour needs Repair 10: best is Darius with
4"). Shops mend for a share of the value (shops.tsv `repair`, 20 % at the smith and the herb woman), haggled as
prices; the smith mends the kinds he buys (weapons, armour), the herb woman rings and amulets (`mends jewellery`).
Worn items are mended in a shop once taken off (the shop page shows the pack). A hardened item breaks at one of five such
hits only ([Alchemy](#alchemy), The master potions).

**Unidentified items** (plan unidentified-items, 2026-12-11). An item the party has is its row, the enchantment on it
(with its rolled amount) and whether it is identified (`Item`, `src/rules/item.h`: plain values, saved as they are).
Found unidentified: every enchanted item, and a row whose `identify` column is above 0 (potions; plain gear is known).
Until identified it shows as "Unknown" and its type (a weapon's skill, armour's slot, ring, amulet, potion: "Unknown
ring") with a `?` mark on its picture; its plain numbers (damage, armour) work, its magic does not, and its value is
hidden. Identifying: the Identify item skill, MM's way. An item needs a power (its difficulty): the larger of its row's
`identify` and its enchantment's lowest treasure level (1 to 6); a character's power is the skill's level times its
rank's factor (normal 1, expert 2, master 3), grandmaster identifies anything. A right-click on an item on the
character's screen: that character tries; a refusal says only that it failed ("Eglė cannot identify the Unknown potion"),
neither it nor the info box what power it takes: the player finds out (the user, 2026-12-22: the game keeps small secrets, it
does not push them in the player's face; plan identify-no-hint). Once identified, it stays so. An unidentified potion can be drunk (MM's way): its effect applies,
the message names it "Unknown potion" (plan inventory-ux). Later (their plans): picking an item up in the world tries the best
identifier in the party; a scroll or spell may identify one. Shop price (the shops' plan,
MM's "sold cheap"): a shop buys an unidentified item for its base row's sale price alone, no enchantment factor, and
halved; an identified one at its value (`itemValue`: the row's value times the enchantment's price factor).

## Monsters

**No hidden monsters** (the user, 2026-12-20): every monster of a map is there at any time of day; only a special
event makes one appear. A monster may look hidden (under water, in the grass, still as a stone) but attacks once the
party comes in range, day or night.

**By the time of day** (plan [monster-time-of-day](plan/solved/monster-time-of-day.feature.md); the user, 2026-12-27: wolves and
the dead stronger at night, bats weaker by day, the dead weaker in full daylight, mild numbers; the numbers and hours the
agent's, open to change). When: the columns `stronger` and `weaker` of monsters.tsv; how much:
[monster_hours.tsv](../content/tables/monster_hours.tsv), the same steps for all.

| | Sight | Attack | Damage | Who |
|---|---|---|---|---|
| stronger | +30 % | +20 % | +15 % | wolves and the dead (the bog's, the withered) at night |
| weaker | -25 % | -20 % | -15 % | bats by day, the dead in daylight |

Night is the clock's (45 minutes after sunset to 45 before sunrise), day the sun fully up; at dawn and dusk everyone is as the
table's row says. Indoors night and day count by the clock too (a bat sleeps in its cave by day, the dead of the bog cave are stronger
at night), but there is no daylight: the dead are never weaker there. Sight also moves how near the party comes before
one that lies hidden stands up (`rise`). Damage: that share of the average, rounded, as a bonus on the dice (a wolf's 2d4 is 2d4+1 at
night), for shots and spells too. Speed, health, armour and resistances do not change. An empty column: the same at any hour. The
hour is read from the clock at each look and each blow, nothing is saved. The monster info box shows the hour's attack and
damage and, from expert Identify monster as they are, "Stronger: at night", "Weaker: in daylight".

Tables (plan data-tables): one row per tier, MM's families of three (`rat`, `rat_giant`, `rat_plague`); ids stay
fixed, names may change; maps name monsters and decor by id. A row: model, texture, size (largest dimension, metres),
facing, clip list, and MM's combat numbers (hp, armour, attack, damage dice, speed, xp, a resistance in percent per
damage type, [Combat](#combat)). Rat and bat have their three tiers (the plague rat's texture a tint of the giant rat's);
the desert animals below have theirs too.

Reused from dungeon-crawl (`media/models/monsters/`, textures and sounds alongside): rat, bat, the thorn bush (`plant`), the ooze
(the egg cluster's model), the chest mimics (mimic, cursed), and the desert animals: the wildlife of the devil
worshippers' south-east land ([game-lore.md](game-lore.md#the-south-east-land)), on no map yet but the test region:
scorpion (giant, queen), camel spider (small, grown, mother) and its egg cluster, cobra (giant, red), sand worm (ringed),
baboon (its king), the water lily. A family's boss texture is its third tier. The rest of that game (its gods, tomb dead, tomb
furniture and expedition people) went (the user, 2026-12-20; plan
[dungeon-crawl-cleanup](plan/solved/dungeon-crawl-cleanup.tooling.md)).

**Animals** (plan village-animals, 2026-12-17; the agent's choices, open to change): the village's cows, a bull, goats, dogs and
hens, hooded crows and sparrows are monsters of temper `timid` (monsters.tsv; models `farm_animals.py`, `birds.py`,
`animal_set.py` (the cow from the ready-made set since plan cows-from-set), clip set `animal`: walk, idle, die, a bird's fly, `run` when it flees, `att`). They never start a fight and never turn
hostile. **Struck, an animal fights back while it has half its health or more left** (the user, 2026-12-26, plan
animals-fight-back): it comes at the party and butts, bites or pecks, weakly (1 to 6 damage; the bull 2 to 8); below half it flees and does not turn
to fight again until it is calm at its place. Only the one struck fights: its kind that sees it flees. It gives up and goes home when it
loses the party. A crow or a sparrow fights on the wing. (A farm animal that fled goes home, its `monster` line's `wander R` its home area: a yard, a
meadow, a pen). A click on one (free look's crosshair too) does not attack it: the message line says "Cow can't talk"; Q
still attacks the closest monster, animals too, and an aimed spell still aims at one, and a free shot ([Combat](#combat)) hits one on its path (the user, 2026-12-18, plan
[animal-click-no-attack](plan/solved/animal-click-no-attack.feature.md)). Within a row's `shy` metres the hens scatter from the
party and the birds take wing, then land where they lost it, on open ground. Like all that walks outside they can be
killed: a little experience, no gold, no reaction of the villagers, but in a sacred
forest ([Reputation](#reputation)). Dogs neither bark at the party nor follow it.
**Voices** (plan animal-sounds): while calm each kind calls now and then, one of all of it on the map at a time: hens and
sparrows every few seconds, crows, goats and dogs a few times a minute, cows and horses (a snort, a whinny) less, a donkey
about once a minute; the birds by day only. Heard by distance and side (25 m a hen, 40 m a cow, 60 m a crow or a donkey);
in a house and in turn mode's pauses silent. One that takes to flight cries once (a squawk, a whimper, a neigh, the birds'
wings), of a flock only one. Wolves howl far off at night, minutes apart, heard for 400 m. Gaps, hours and distances: the
column `voice` of monsters.tsv. Cows and donkeys have no cry of flight.
Two kinds of dog (plan animal-models, the user 2026-12-23), alike but for looks: the red-brown **village spitz** (`dog`)
and the bigger wolf-grey **laika** (`dog_laika`), a northern hunting dog; mixed in every town, more laikas in the Slavic
north. No husky masks, no Shiba white: dogs of this land. A **bull** (`bull`, plan bull; the user, 2026-12-26: just a flavour)
grazes with one herd of each of the five regions: dark chestnut, near black in front, a crest over the shoulders; the strongest of the
farm animals. **Donkeys** are rare here: one by a carter's cart in Kernavė,
one by the traders' carts in Belozersk.

**The forest's game** (plan forest-wildlife, 2026-12-26; numbers, places and coats the agent's, open to change): in the
woods of all five regions, away from roads, doors and wolves, one or two herds each, a **stag** (1.3 m at the withers, dark, a
shaggy neck, antlers) with two to four **deer** (hinds, 1.1 m), and lone **foxes** (0.4 m). One herd lives in the sacred grove of
Medvėgalis, where a kill costs the party its good name. Timid as the farm animals, with a wide `shy` (14, 10 and 9 m) and faster than
the party walks: they are game for a bow. A herd runs together: one that takes flight, or is struck, takes all of it within 20 m
along (`pack` on timid rows), but for the one struck, which fights as every animal does: a stag's antlers do 2 to 8. They wander at a
walk of their own (`walk` in monsters.tsv), then gallop. A fox carries its fur in 4 kills of 10 (`carries ITEM PERCENT%`, one fixed item
instead of a `treasure`); deer carry nothing. Silent so far.

**Horses and coaches** (plan town-horses, the user 2026-12-23; the agent's choices, open to change): the forest horse of
these lands, small (1.35 m at the withers), sturdy, full of mane, a dun (`horse`) or a bay (`horse_bay`); the Order's is
dark and taller (`horse_dark`, 1.55 m). `horse_harnessed` (a bay; `_dun`, `_dark`) wears a collar, traces and a bridle and
stands before a covered wagon, decor `coach` or the Slavic `coach_bow` with its shaft bow and bells: 3.15 m out of the
wagon's front, its yaw the wagon's + 180. All are timid animals: nobody rides or buys one. A horse hurt below half its health bolts (above, it fights: Animals), the wagon
stays with its shafts on their props, and once the party is gone the horse walks back between them. A stable has one
coach ready and a horse or two at its rail, clear of its door and of the road. The coach does not drive on the roads.

**Wolves** (plan wolves, 2026-12-23; the agent's choices, open to change): the first wild monster of this world's forests, a
family of three on one model (`animal_set.py`; the coats `tools/textures/wolves.py`): the **wolf**, the bigger, darker
**grey wolf**, the frost-pale **pack leader**, who never flees. They hunt as a pack (`pack` in monsters.tsv): the first to
notice the party howls, once, and all its kin within 25 m come along. Faster than a walk, slower than a run. They carry
nothing (a pelt: later). In Pagirys deep in the forest only, out of sight of every road, door, forage spot and walker: a
pair in the east (a new party's match), three and a grey one north-east of the bog (level 6), three, a grey one and the
leader in the south-east corner (level 10). By Kernavė, three and a grey one in the forest east of the broken bell: the pack
that scattered the merchant's horses. Eitvilas in Laumkiemis' tavern tells of them.

**Wolves hunt deer** (plan wolves-hunt-deer; the user, 2026-12-26: a small flavour, never outside the party's sight; the
numbers the agent's, open to change). A calm wolf that sees a deer (`hunts` in monsters.tsv: `deer` only, no stag, no farm
animal) runs at it with its calm kin within 25 m, if the party can see both: within 60 m, a clear line from its eye,
whichever way it looks. The herd flees when a wolf is 7 m off; in a quarter of the hunts it notices only the first bite. A bite
halves the deer's speed for 6 s, else it outruns the wolves: about one hunt in four kills. A hunt ends with the kill,
after 15 s (a bite adds up to 4), once the deer is out of sight for 1 s, or once the party has seen neither for 3 s: nothing dies
unseen. The pack goes home and rests 3 minutes. The party comes first: within 8 m, or when it hits one, the wolves turn on
it. A deer they kill brings no experience and costs no standing. A hunt is not saved. One herd stands near the north-eastern
pack in Pagirys, one near the pack by Kernavė; the other herds keep away from wolves.

**The bog cave** (plan bog-cave, 2026-12-23; the agent's choices, open to change): the dead's lair,
`content/maps/dungeons/bog-cave/`, its plank door in a hummock at the south shore of Raganų raistas' deepest pool. A dry
mouth, a wet room, a nook, a flooded passage, the root chamber, a narrow way, the last chamber with two ghosts over a
peat bank: 9 drowned men, 4 bog walkers, 3 ghosts, about 2500 experience for each, what they carry and two chests the find.
For a party around level 10 that brings fire, healing and Turn Undead.

**The fire proving grounds** (plan fire-proving-grounds, 2026-12-23; the agent's choices, open to change): the old fire
keepers' halls, where they proved their young, `content/maps/dungeons/fire-proving-grounds/`, a plank door at the south foot
of Ąžuolkalnis between two keepers' posts. Fieldstone and red clay under smoked beams, sun signs, an eternal fire. The
hall of the first fire; its way north shut by dry roots; the root chamber; the hall of the three cold bowls, which open
the stone door; the sanctum, the Proof of fire on its stone. Four Fire Bolts, a fifth for a side nook; rune sticks or
scrolls do. In it the withered (the bog's dead's models dried out, `withered.py`), who lie as heaps until the party is near:
12 withered men, 4 withered keepers (their blow may weaken), about 2000 experience for each. Fire hurts them in full; weapons do two
thirds, air, water and earth a quarter. For a party around level 10: with a Sorcerer a rest or two; without one they have to
be shot while falling back (they are slow), for in the root chamber five come at once.

**The bog's dead** (plan [bog-dead](plan/solved/bog-dead.feature.md), 2026-12-22; the numbers and looks the agent's, open to
change): the first undead, a family of three in Raganų raistas (models `bog_dead.py`): the drowned man (rust-red hair,
rags, a rope round his neck), the bog walker (big, overgrown with moss and roots), the bog ghost (a pale woman in a
torn shift, see-through, over the water). `undead` (Turn Undead), poison and mind resisted 75, 90, 100 %, the ghost half
of the physical too; **weak to fire**: a resistance below 0 is a weakness, -50 % takes half more. A row's `rise` metres (clip set
`rising`): it lies in the mud under the water, hidden from Q and Turn Undead (a click on one you see still aims at it),
blocking nothing, until the party is that near or hits it; it stands up in 2.4 seconds, then comes, slowly; it lies
down again where it lay once it lost the party. Killed in the water, its body floats up, to be searched. `hover`: a flyer that floats that high over ground and water, no swoop; `opacity`:
see-through, with a pale light (the "lights over the bog" at night) and no shadow.

**The nykštukai** (plan [nykstukai](plan/solved/nykstukai.feature.md), 2026-12-27; the numbers and looks the agent's, open to change):
the little people who hold Vilkakalnis ([game-lore.md](game-lore.md#vilkakalnis)), 1.1 m tall, broad, long-bearded, in felt and leather. A
family of three for a party of level 8 to 12, a digger between a drowned man and a bog walker, a fighter and a smith between a bog walker and a bog ghost. All
hostile; the wounded flee, the digger at half his health, the others at a quarter. Slower than the party walks.

| | Looks | Fights | Carries |
|---|---|---|---|
| digger | pointed felt cap, a sack, a pick | the weakest, comes near | rough garnet 25 % |
| fighter | iron cap, scales, a fur, a black and ochre round shield, an axe | hard to hit, hits hardest | foreign coins 40 % |
| wire-smith | bald, pale grey beard, leather apron, a coil of copper wire, a hammer, a pan of embers | flings a Shower of sparks from 13 m | polished garnet 40 % |

One model for all (`nykstukai.py`): it wears the gear of all three, and a tier's texture leaves the others' gear clear, so the alpha
test cuts it away. They hold Vilkakalnis (Maps, Vilkakalnis).

Their **headman** (plan vilkakalnis-region; `nykstukas_headman`, a family of his own) sits in the old hall of the fort: the fighter's model
with a face and colours of his own, 120 hit points, armour 18, never flees, a treasure of the third tier for certain.

**The old mine** (plan [vilkakalnis-mine](plan/solved/vilkakalnis-mine.feature.md); the user, 2026-12-26: hard for level 10 to 12, about 5000 gold, traps, a
secret door, the shut gate; the layout, the mix, the names and the numbers the agent's, open to change): `content/maps/dungeons/vilkakalnis-mine/`, behind the plank
door in the hill's north foot. The villagers' galleries under oak logs (the watch, an old face full of vermin, the stores, a landing with a hollow wall: what
the villagers hid), the nykštukai's workshop with its draw-benches and their quarters in dressed stone, the crater of the black stone, the granite hall before the
**gate of their city: shut, no key, no way in** (plan [nykstukai-city](plan/nykstukai-city.feature.draft.opus.md)). Two ways lead down, by the crater and by the workshop.
* 9 diggers, 10 fighters, 7 smiths, 3 plague rats, 2 vampire bats and the **mine-master** (`nykstukas_headman_mine`, the headman's looks, 160 hit points, never flees) at the
  gate: about 7400 experience each, three to four times the wear of the bog cave: a rest or two on the way, or the steward's tent. As every dungeon it never resets.
* Gold: about 3200 in five chests (four trapped), 1000 in purses, 800 of coins, garnets, amber and lumps of black iron to sell; what the chests roll comes on top.
* **The clues are things** and none lies behind the secret door: a notched stick (fourteen loads, all paid, the account closed), black wire half drawn, foreign cloth in the
  hoard, foreign coins, a small black cube on the stone's husk. It is plain that somebody bought here and has all of it; no text says who.

**Bandits and thieves** (plan [bandits-thieves](plan/solved/bandits-thieves.feature.md), 2026-12-28; the numbers and looks the agent's, open to change): the first
human enemies, two families of three for a party of level 4 to 9. People of no land and no faction: killing them moves no
reputation, no guard minds. **Thieves do not take gold away from the party** (the user, 2026-12-28); what they carry is ordinary loot.

| | Level | Looks | Fights | Gold, item |
|---|---|---|---|---|
| bandit | 4 | red beard, pale sheepskin, a spiked club | comes near | 4d10, 15 % of level 1 |
| bandit archer | 6 | moss-green hood, bow, quiver | shoots from 22 m, keeps away, an axe when caught | 8d10, 25 % of level 2 |
| bandit captain | 9 | rusty kettle hat, scales, torn red cloak, sword, shield; the tallest | never flees; one a lair | 15d10, 60 % of level 3 |
| thief | 5 | dun hood, grey tunic, a knife | quick; flees at half his health | 3d10, 15 % of level 1 |
| cutthroat | 7 | black, his face covered, green vials, a long knife | quick; 25 % poisoned | 7d10, 25 % of level 2 |
| master thief | 9 | wide hat, long blue cloak, a strap of knives | throws knives from 14 m, comes nearer; one a lair | 12d10, 60 % of level 3 |

Bandits stand upright and broad and are slower than the party walks; thieves go bent, about as fast as it walks, and strike more often.
But for the captain the wounded flee. The first of a family to see the party shouts (`shout` in monsters.tsv, one of its lines, in the
message line), a bandit with a "hey", a thief with a whistle; they have no talk screen. One model for each family (`outlaws.py`), the gear picked by the texture as the nykštukai's. On the
test map test-outlaws; their lairs are plans of their own.

NPCs and villagers are MPFB humans like the party's (`doll_body.py` presets).
Items (`media/models/items/`): weapons, missiles, potions, chests, rings, amulets.

## People

Plans village-npcs and village-walkers (2026-12-14; the agent's choices, open to change). MM's people: the ones inside
a building show on its screen, walkers go about a region's street. Names Lithuanian in sound and our own (the elder
Vaidotas, the herb woman Žieda, the smith Tautvydas, the tavern keeper Rimgailė, ...; [game-lore.md](game-lore.md#the-first-village)).

**Tables.** `buildings.tsv` (id: a door's `screen`, its name, the text before anyone is picked, all that shows with
nobody inside: the granary) and `npcs.tsv` (id, name, role, the right-click's info, portrait, building or none, talk,
and a walker's model, texture, height, facing and pace). What a person says: `content/talk/<talk>.txt`, plain lines:
`greeting`, `line` (a pool, one at random: the nameless villagers share one file) and `topic ID TITLE`, each followed
by its text; quests and shops add their tiles there. A `needs` line right under a greeting or a topic gates it (plan
talk-options): `needs quest:ID` (given), `quest:ID:done` (rewarded), `item:ID` (a member carries it), `follower:ID` (the person follows the party); a gated greeting
replaces the plain one while it holds (the first that holds). `admit GATE...` lines (plan kernave-duke) put a person
behind a door keeper: they show on their building's screen only while every gate of one `admit` line holds (the duke
Vytenis: `admit item:invitation_letter`, `admit quest:answer_call:done`; his steward Daugirdas, alone on the screen
otherwise, turns the party away).

A door in reach names its building on the message line: "The prince's terem: Space to enter" (plan
[door-prompt-names](plan/solved/door-prompt-names.bug.md)); the held right-click too: "Door to the prince's terem".

**The building screen** (full screen; the user, 2026-12-26; plan [building-screen](plan/solved/building-screen.feature.md)). Left a rendered
picture of the building's inside (`buildings.tsv` `picture`), from the window's edge to the action bar and down to the
party bar; nobody is in it, the portraits say who is there. Right the action bar behind an iron band: the building's name, its people's
portraits side by side, their names under them, the buttons one below the other, Leave always at the bottom.

**The insides** (plan [building-pictures](plan/solved/building-pictures.feature.md); the list and the grouping are the
agent's choice): 37 pictures, a trade's told from another's at a glance, and the people by how they build. The user,
2026-12-26: Balts and Slavs are equally well off, both above poverty, the Germans may be a bit richer. The higher the status, the
better the room and its floor: clay in the common people's homes, of every people, and in every stable (tiles or boards there never: the horses would not like them); tiles or boards may lie in shops;
boards, tiles or brick in the halls of the duke, the prince and the chief; tiles or brick in churches. It is a fantasy game, not a history lesson: colour and mood come first.

| Kind | Pictures (`buildings.tsv` `picture`) |
|---|---|
| Homes, and every house with no picture of its own | `home_baltic` (brown logs, open hearth), `home_germanic` (dark timbers and lime, brick fireplace), `home_slavic` (yellow logs, whitewashed stove) |
| Trades, one a people | `stable_`, `tavern_`, `smithy_`, `store_` with `baltic`, `germanic`, `slavic` |
| Churches, temple, baths | `church_planks` (Kernavė), `church_brick` (Ritterburg), `church_domes` (Belozersk); `temple_baltic`; `pirtis`, `banya` |
| Guilds, both of a school share one | `guild_fire`, `guild_air`, `guild_water`, `guild_earth`, `guild_body`, `guild_spirit`, `guild_mind` |
| Halls | `hall_duke`, `hall_chief`, `terem`, `hall_commander` |
| Of their own | `granary`, `herb_house`, `charm_house`, `scriptorium`, `drill_hall` |

The first person inside is picked, and nobody speaks by themselves, but for a refusal ("You don't understand Baltic.",
"Members only.") and those with more than one greeting in their talk file (the rulers and the duke's steward: it tells
what follows from what the party did). A click on a portrait picks that person and shows their greeting. What is said stands in a box
over the picture at its bottom left, as large as the text needs, at most 60 % of its width and half its height, then the
wheel scrolls it. Nobody inside: "Nobody seems to be home."; a stable with no ride today: "No coach leaves today."; the
Laumkiemis granary has a text of its own. A right-click on a portrait: who they are.

The buttons, in one order for everyone:

1. the paid services: food, a room, Trade, cure, heal, donate, a steam bath, training, ranks, a guild's membership,
   hire, a coach;
2. **Learn skills**, where a skill, a tongue or a knowledge is taught: a submenu with the lessons the selected character
   does not have and their class can learn. Never greyed: with none left the person says "I have nothing more to teach you.";
3. quests, the finished ones last;
4. topics; then Leave.

A submenu (Learn skills, Trade) shows its own buttons alone, Back right above Leave. Escape, Space, Enter or F: Back in a submenu,
else Leave. Too many buttons get slimmer, then go on pages: "More (1/2)" under the list turns the page (the last back to
the first), the wheel over the bar too; Back and Leave are on every page. The page stays while its buttons are taken;
another person starts at the first.

The walker's talk box keeps its own layout, with the same buttons in the same order: four slots to a row, a title too long for one takes
two (to the next row when its row has one left), at most two rows, then pages (plan talk-tiles-fit).

Icons (the user, 2026-12-20; plan [talk-tile-icons](plan/solved/talk-tile-icons.feature.md)): a quest's tile has a
sealed scroll, the same at every step, done too; a tile that takes gold on the click (Learn, Join, a rank, Train, Buy
food) a gold coin and its price ("Learn Cartography for 500"). A paid tile follows the selected character and can be clicked
only when it can be paid now; else it is greyed and does nothing: short of gold alone, the coin stays and the price is
red; for any other reason no coin, and the title is the reason ("Egle is a member", "Egle is not a member", "Egle cannot
learn now"). Topics, Learn skills, Trade, Back, Leave, More and a shop page's tiles have no icon.

Kernavė's Baltic district (plan kernave-shops; names the agent's choice): the innkeeper Aldona, the trader Saulius,
the smith Kęstas; in the lanes Ramunė, the boatman Tauras and old Jūratė.

Kernavė's districts (plan [kernave-districts](plan/solved/kernave-districts.feature.md); names and trades are the
agent's choice): the Germans Wendel (merchant), Hartwig (master at arms), the cooper Jost and the baker Mechtild; the
Slavs Radko (fur trader), Milena (interpreter), the miller Zhdan and young Zlata. The townsfolk and the two traders speak
only their district's tongue (a trader knows the Olden tongue's basics: trade at 30 % worse prices, no talk); Hartwig and
Milena speak the Olden tongue too. The church has its priest, Father Dietmar
(Links, Church and temple).

**Portraits** of the people: `media/textures/npcs/<id>.png`, the party portraits' look (MPFB busts from
`tools/blender/models/villagers.py`, `tools/portraits.py --npcs`), villagers' clothes: the men in white linen shirts.

**Walkers** (plan village-walkers): MPFB villagers (`tools/blender/models/villager.py`) with a walk and an idle
clip. Each walks to a random point within its radius of its place (or along its path's points, there and back) over
the walkable grid (the monsters': no deep water, no steep slope, round the houses), stands 4 to 8 s, walks again. The
party or another walker within 0.6 m in front of it stops it; after 3 s waiting it gives up that goal. It blocks the
party (a box, never stood on). Space or F within 2.5 m (and 60 degrees of the look), or a click on one in reach, opens
its talk box over the view (its portrait, name, greeting, topics); it turns to the party. Attacked, they all turn
monster (Combat, Monsters' temper); clips `att` and `die` for it. Not yet: day and night (plan time-of-day), walkers
fleeing monsters, hiring.

**Village guards** (plan [village-guards](plan/solved/village-guards.feature.md); the user, 2026-12-20: a Baltic village's are
hunters with a bow, an axe and fur armour): in Laumkiemis Norbutas stands on the west road, Dargis on the track east,
Gintaras walks the street. Walkers like the others, one talk file for the three. Attacked, they shoot, come nearer and strike
with the axe: stronger than the party at the start. They do not help against monsters yet.
Two more keep the hill fort Ąžuolkalnis (plan [fort-guards](plan/solved/fort-guards.feature.md)): Skomantas walks from the fort to
the village well and back, the archer Vykintas stands in the fort by his target; a tent there is theirs. **Practice** (plan archer-practice, the user 2026-12-26: "sometimes attacks it,
sometimes stops"; numbers the agent's): his `walker` line names the target (`practice X,Z`: a decor there, a clear line of flight, an archer
by his npcs.tsv `fights`; the checker looks). He shoots 3 to 6 arrows, 1.5 to 4 s apart, stands easy 20 to 40 s, and again. The arrows stick in
the face for 20 s; they are for the eye and the ear alone, harm nobody and are not saved. He holds his shot while the party or a
walker is within 1.2 m of the line, lowers the bow when talked to, and attacked fights as the other guards do. Other work at one's place
(a smith at the anvil, a wood chopper, guards sparring) can follow with the same state (`WalkerState::Act`); each needs its clip.
Medvėgalis has seven, the chief's warriors (plan [medvegalis-fort-life](plan/solved/medvegalis-fort-life.feature.md)): two at the
fort's gate, one walking along its wall, two before the hall, one at each gate of the bailey. They speak Baltic, let everybody pass as the
chief told them, and fight as Laumkiemis' guards do.

## Quests

Plan village-quests (2026-12-15; the agent's choices, open to change). `content/tables/quests.tsv`: a row per quest
(`tools/quest_graph.py` prints what unlocks what and the dead ends),
its giver (an npcs.tsv person), its tile's title, its award, its goal, its rewards and what is said. The giver shows a
tile per quest before all others, a finished one after the topics (plan talk-tiles-order); a click goes it a step on: not given, it is given (the offer; the message
line "New quest: ..."); given, its goal not met: the waiting text; met: the reward (the done text, "Quest done: 60
gold, 150 experience each, Healing potion"); done: the done text again, nothing more. Goals: `bring ITEM N...` (the
grids hold them; taken at the reward) or `kill MAP [MONSTER...]` (no monster of those ids, none named: any, lives on
that map while the party is there; met once, it stays met, even before the quest is given: "Quest goal met: back to
Vaidotas"). Plan fort-steward adds: `clear MAP KEY* [MONSTER...]`, a `kill` for the monsters whose key in region.map begins so (one
place of a map); `show ITEM N...`, a `bring` that takes nothing; `raise ITEM MAP PLOT`, the item put up on that plot with Space, which pays at once. Rewards: gold to the purse, experience to each member not dead (MM's, no split), an item to the selected
one's grid or the next one's with room (none anywhere: refused, nothing taken: "No room for the Bow: make room
first"), the award to all four. The log: "Current quests" on top of the Awards page, the quests given and not done,
their log line; a right-click its offer. Done ones move to the page's Quests group (their award).

Quest rules for a longer errand (plan [quest-deliver](plan/solved/quest-deliver.feature.md); the agent's choices): a
delivery is `bring ITEM N` with a `to` person, no goal kind of its own: the item is handed to `to`, who shows the
tile once the quest is given. `needs QUEST...`: the giver shows no tile until all of those are done (a circle of
needs is an error). `advance N`: that much gold to the purse when the quest is taken, once ("New quest: ... (50 gold in
advance)").

**Stages** (the user, 2026-12-23; a rule for every long quest, promotion quests included). A quest of several steps is
built, paid and tested step by step (plan [promotion-quests](plan/solved/promotion-quests.feature.md)). In `quests.tsv`:
parts are rows tied by `needs`; pieces are one row with a goal `pieces NAME WHAT | NAME WHAT...` (the forms in the
table's header; `later` for a piece the game does not have), its `part` text said when one is taken.
* Why: the player gets something early, not only at the end; and a stage can be built and play-tested before the others
  exist, which is how this game is built.
* Parts in order: the next opens when the one before is done (the Missionary's: the broken bell, then the craftsmen and
  the church).
* Pieces in any order, one by one or all at once: an item each (the Sorcerer's four proofs) or a group of items each (the
  Herbalist's: reagents, normal, expert, master potions).
* Each stage pays its share of the experience; the promotion, the award and the gold come with the last.
* The log says what is brought and what is missing.
* A stage whose place, person or system does not exist yet waits as a draft of its own; the stages before it ship.
  The giver's words must not promise a next step the game cannot give yet.
* Asked again, the giver takes every missing piece the party holds whole, and nothing of one it holds in part.

**Promotions** to the second tier (the user, 2026-12-20 and 2026-12-23; plan promotion-quests): the reward `promote
CLASS_ROW` moves every party member of the class at once (MM's), counts health and mana back over the levels and gives
the award "Promoted to ..."; a party with no member of the class can do the quest too and gets "Honorary ..." (all four).
A whole quest pays 8000 experience each, about what a party of level 10 needs for its next.
* Fighter to Champion, "Proof of bravery": Sieghard, the master of arms in the commander's hall in Ritterburg; every dead of
  the bog cave in Pagirys; 1000 gold.
* Hunter to Tracker, "The old bear": Tikhon, a hunter in the forest over the ford from Belozersk, neutral: for neither
  the Order nor the Balts; one old giant bear (`bear_old`) among the rocks west of his glade; 1000 gold. Best with arrows.
* Missionary to Cleric, in parts: Father Dietmar in Kernavė. Part one, "The broken bell": a church bell of 7 x 8 cells
  by the north road, beside a broken cart, picked up once, there from the first day; 2000 experience. The church in the party's
  fort and the promotion are part two, plan [fort-church](plan/fort-church.feature.draft.opus.md); Dietmar does not speak of it.
* Sorcerer to Elementalist, "The four proofs", a quarter each: Girstautas, an old sorcerer in Kernavė's temple of the old
  gods, who does nothing else there (the user, 2026-12-28; plan proofs-giver). Only the Proof of fire can be had so far, and
  only it has a hint topic; the others: plan [sorcerer-proofs](plan/sorcerer-proofs.feature.draft.opus.md).
* Herbalist to Alchemist, "Spirit of Alchemy", a quarter each: Milda, the žiniuonė of Medvėgalis. A reagent of each of the five
  colours; five different normal potions; one of every expert potion; two different master potions,
  bought from Skaistė in Kernavė (plan [alchemy-master](plan/solved/alchemy-master.feature.md)), who is no master
  yet. Promoted, they learn the master's rank from Milda.

**Promotions** to the third tier: the reward `promote CLASS path` (a tier 2 class; plan path-choice) moves its members on
to the tier 3 row of the party's path, with that row's awards; it is offered only once the party has a path. The
quests and their givers: plan [third-promotions](plan/third-promotions.feature.draft.opus.md).

The first map's: the herb woman Žieda, 5 chanterelles and 5 bilberries (60 gold, 150 experience, a healing potion);
the elder Vaidotas, the rats round the granary and the barns (150 gold, 300 experience); the hunter Eitvilas, every
bat in the bat cave (200 gold, 500 experience, his bow).

A quest with no giver is the party's from a new game, with no tile (plan
[invitation-letter](plan/solved/invitation-letter.feature.md)): "Answer the duke's call", its bring goal's item (the
duke's letter) in the first character's grid; it stays current until the duke takes the letter. A quest's `to` person
(plan kernave-duke) shows its tile once it is given, its giver before (none: the giver throughout): the duke Vytenis in
his hall in Kernavė's castle shows "Answer the duke's call", takes the letter (1000 experience each, no gold) and thanks
the party with a hint of a task: his errand.

**The duke's errand** (the user, 2026-12-19; plan [dukes-errand](plan/solved/dukes-errand.feature.md)): after the call the
duke's one tile, "The errand", gives three letters and 300 gold for the road, and four quests: a letter to
Skirmantas in Medvėgalis, to Konrad in Ritterburg and to Mstislav in Belozersk, in any order, and their answers to the
duke. Each lord understands only his own tongue; he takes his letter, gives a sealed answer, 1500 experience each and
+3 reputation with his people. The three answers bring 1500 more and the deed of Vilkakalnis (a quest item to read), no
gold: the land is the reward. The way there opens with it: Laumkiemis' woodcutters have cut the old
road free (plan vilkakalnis-region). With each letter goes something the lord wants (plan [errand-gifts](plan/solved/errand-gifts.feature.md)); without it he
asks for it and answers nothing, and the letter stays with the party: Konrad a piece of amber (60 gold at Rimtautas', the trader
of Medvėgalis), Mstislav a sable fur (Radko in Kernavė); the log and the duke say so before the party leaves. Skirmantas
wants no gift but a favour, asked on the spot: his clay pot to Vaidotas in Laumkiemis for embers from the oak's altar and
back (a stage of its own, 500 experience, +1 with the Balts). In `quests.tsv`: `during QUEST`: offered only while that quest is
given and not done; `with
QUEST`: taken together with that quest, no tile of its own before; `gives ITEM...`: handed over when it is taken (no
room for all of it: not taken, "No room for the Letter to Skirmantas: make room first").

**The steward** (the user, 2026-12-26 and 2026-12-28; plan [fort-steward](plan/solved/fort-steward.feature.md); his name, the words and the
numbers are the agent's). Mantrimas, a dry, proud townsman, stands in the duke's hall from the errand on. With the deed he is the party's, and asks:
* "A roof for the steward": a folded tent, shown, kept by the party (Saulius in Kernavė, 200 gold, one at a time; not for sale, not thrown away).
  500 experience, and he follows: no share, no hireling's slot. The road to Vilkakalnis opens, only with him and the tent until it stands.
* "The way up", given on arrival (he speaks up himself): every `fort_*` enemy dead. 500 gold, 2000 experience.
* "The tent": put up by the old fire pit on the hilltop, on the plot `dwelling`. 500 experience; the road is open for good. He lives inside it from then on
  (`moves` in npcs.tsv: a building and the quest that moves a person there): a person the game needs is never a walker, who could be killed (the user, 2026-12-28).
* "The village", asked for in the tent: every nykštukas of `village_*` dead, not the rats and bats. 300 gold, 1500 experience; a rest on the land eats
  1 food from then on.

* "The old mine", after the village (plan [vilkakalnis-mine](plan/solved/vilkakalnis-mine.feature.md)): every nykštukas in the mine dead, not the vermin. 300 gold, 2000 experience.
* "What was carried out": the four clues of the mine, which he keeps: he says what he makes of each and does not guess who bought. 400 gold, 2500 experience. This one done is "the mine
  is done" for the raid.

A place cleared before it is asked for is paid at once. His next quests (engineers, guards, buildings) are plan
[fort-buildings](plan/fort-buildings.feature.draft.opus.md); he does not speak of them. A follower offers a map's quest only on that map.

## Reputation

Plan [reputation](plan/solved/reputation.feature.md) (the user, 2026-12-17 and 2026-12-22; what is marked so is the agent's choice, open to
change). The party has one number per faction, from -50 to 50 (the limit: the agent's choice), 0 at the start, shared by
all lands of that faction; it is the whole party's, a character's homeland does not matter. The factions
(`content/tables/factions.tsv`): the Balts, the Slavs, the Order (`germanic`) and the duke. The devil worshippers are none.

| Band | Reputation |
|---|---|
| Liked | 25 or above |
| Friendly | 6 to 24 |
| Neutral | -5 to 5 |
| Unfriendly | -24 to -6 |
| Hated | -25 or below |

**Whose land.** A region's `faction` line; an indoor map has its exit region's unless it names its own. The agent's
choice: Pagirys and Medvėgalis the Balts', Kernavė the duke's (his city). The fort Ąžuolkalnis lies on Pagirys' map and is
the Balts' (the party's own is Vilkakalnis).

**What moves it** (the sizes: the agent's choices):

* A quest: its row's `reputation` (quests.tsv, `baltic:+3,germanic:-5`); an empty cell is +3 with the faction of the land
  it was given in. A quest that lowers one hints at it in its offer, without the number.
* Donations at a temple or church, for the faction of the land it stands in: at most +10 per 91 days, which start with
  the first donation; point N costs 2^N donations more (2, 6, 14, 30 ... 2046 in all). A Hated party donates as any other.
* An attack on a villager or a guard: -20, once per incident (they all turn at once).
* An animal killed in a sacred forest: -10 with the Balts. Only a kill, and never of a beast that attacked first. A
  forest is a `sacred X Z RADIUS NAME...` line of region.map, its name shown on entering; `animal` in monsters.tsv says what
  counts as one. So far: the grove of Medvėgalis, with three crows (the agent's choice).
* The path (`choosePath`, `pathChosen`; plan [path-choice](plan/solved/path-choice.feature.md)): Christian +20
  with the Order and -20 with the Balts, pagan the other way round. Whether the refused side turns hostile follows from
  this number alone, no rule of its own (the user, 2026-12-28): from 0 it falls to Unfriendly, from -5 or below to Hated.

**What it does.** Prices: 1 % a point, at most 25 %, on buying, selling, repairs and a new skill's fee, on top of the
haggle and the tongue's 30 %; a shop never buys for more than it asks. Everything with a fixed price stays (a rank
trainer, healing, donations, identifying, food, beds, a guild's fee). At Hated the faction's walkers and guards attack on
sight; keepers behind a door still serve. They calm on the party's next arrival once it is Hated no more, but a
village the party attacked stays hostile (Combat, Monsters' temper).

**Where it shows.** The Stats page's Reputation line (band and faction, of the land the party is in), and a message
when it moves: "Reputation with the Balts falls: Unfriendly".

## Trade

Plan [village-shops](plan/solved/village-shops.feature.md) (2026-12-17; the agent's choices, open to change).
`content/tables/shops.tsv`: a row per shop, its keeper (an npcs.tsv person, one shop each), its stock (`ITEM N...`, whole
again each First Day: Restocking, below), the item kinds it buys and identifies (the files of items/), its identify fee and
its fill price. On the building screen the keeper has a **Trade** button; it opens the shop's page (plan building-screen):
the action bar shows Buy, Sell, Identify (with a fee), Repair, those the shop has, Back and Leave; a field over the picture
holds a grid in the inventory's cells. Buy: the wares on the shelf (16 x 9 cells; more than fit lie on a next shelf: Buy again or the wheel, the heading says so), one picture per item with its
count, the pointed one's price and stock in the heading; a click buys one into the selected character's grid
(identified: the keeper says what it is), refused without the gold, the room or the stock. Sell and Identify: the
selected character's pack (14 x 9, the doll's items stay on); what the shop does not buy (or cannot identify) is dim; a
click sells it for its price, or identifies it for the fee. 1 to 4 or a click on a party bar portrait picks who trades.
Escape goes back to the talk. A keeper with a fill price sells food (below). The message line says each trade or why not ("Not enough gold: the Sword costs 100", "No room in Egle's pack
for the Sword", "Tautvydas does not buy the Healing potion").

Prices: a shop asks the item's value and pays 30 % of it (`itemValue`; an unidentified one its base row's value alone,
halved: [Items](#items)), at least 1 gold. The trader's Merchant skill haggles: its power (the level times the rank's
factor, normal 1, expert 2, master 3, as Identify item's) up to 30 takes that many percent off the price and adds as
many to the share; grandmaster the full 30 (buys at 70 %, sells at 60 %: never a profit). The first map's: the smith
Tautvydas (weapons and armour; buys and identifies melee, ranged and armour for 20 gold), the herb woman Žieda (healing
potions, antidotes and three herbs; buys and identifies potions and reagents for 10), the tavern keeper Rimgailė (food,
5 gold for 7 days). Without a shared tongue with the keeper the prices are 30 % worse ([Party](#party), Knowledge; plan
[languages](plan/solved/languages.feature.md)); the party's [reputation](#reputation) moves them up to 25 % either way. Kernavė's (plan kernave-districts; the agent's choice): the Germanic
merchant Wendel (swords, maces, helmets, shields, plate, jewellery, prayer books, the master's spell books; buys and identifies those kinds for 25 gold)
and the Slavic fur trader Radko (sable furs at 80 gold, a gift for plan
[errand-gifts](plan/solved/errand-gifts.feature.md); leather and wool, a composite bow; buys and identifies armour,
ranged and misc for 20). The smith and the herb woman mend broken items for 20 % of their value (a
Repair tile; plan [repair-skill](plan/solved/repair-skill.feature.md)): the smith weapons and armour, the herb
woman rings and amulets. Kernavė's Baltic trades (plan
[kernave-shops](plan/solved/kernave-shops.feature.md); the agent's choice): the innkeeper Aldona (food, 10 gold for 10 days), the trader Saulius (healing and mana potions, antidotes, bottles, cloaks, boots, belts, rings, an amulet,
knives; buys and identifies all but books, runes and scrolls for 20) and the smith Kęstas (more of the
village smith's arms and armour, a composite bow and plate; buys and identifies melee, ranged and armour, repairs at
20 %). Medvėgalis' (plan [pagan-shops](plan/solved/pagan-shops.feature.md); the agent's choice),
a village's: the tavern keeper Ringailė (food, 7 gold for 10 days; a bed, 5), the trader Rimtautas, who speaks the Olden tongue too
(healing potions, antidotes, bottles, herbs, cloaks, boots, belts, knives, a ring; buys and identifies all but
books, runes and scrolls for 20), the smith Gailius (the village smith's kind of arms and leather, no plate; repairs at
20 %) and Visvaldas of the Guild of Earth (below). Belozersk's (plan
[slavic-shops](plan/solved/slavic-shops.feature.md); the agent's choice): the trader Zavid (sable furs 80 gold, fox furs 30,
beeswax 12, honey 8, potions, antidotes, bottles, cloaks, boots, belts, knives; buys and identifies all but books,
runes and scrolls for 20), the smith Kuzma (Kernavė's kind of arms, a composite bow, leather and fur armour, a mail
hauberk, no plate or crossbow; repairs at 20 %) and the tavern keeper Lyubava (food, 10 gold for 10 days; a bed, 8).

Restocking (plan [quest-goods-sold-out](plan/solved/quest-goods-sold-out.bug.md), 2026-12-24; after MM's, confirmed by the user, 2026-12-26): on each First Day every shop has
its whole stock again, and other enchanted pieces. The shelf changes when Trade is taken; what the party sold is not put
on it. So nothing a quest needs from a shop runs out for longer than a week.

Food (the user, 2026-12-26 and 2026-12-28; plans tavern-food-days, food-as-days): a tavern has a number of `days`
and a `fill_price`, the gold for filling the party's food from 0 up to them. Buy food fills it **up to** that many days
and never stacks: "Buy 4 days of food for 3 coins" is the days missing and their price, their share of the fill price
rounded up (at least 1 coin). A party with as much or more sees the tile greyed, "You have food enough", and keeps what
it has. Too little gold for the whole fill: refused, no part is sold. The price is fixed: no haggling, tongue or
reputation moves it. Laumkiemis' tavern fills 7 days for 5 coins (the user: food is cheap). The others are the agent's
choice, open to change: Kernavė, Ritterburg and Belozersk 10 days for 10, Medvėgalis 10 days for 7. The tile and its
messages say coins; the rest of the game says gold. No tavern has fewer days than the longest road on foot out of its
region takes (a unit test).

A keeper with a `bed` price has a **Rent a room for N** tile after Buy food (plan
[tavern-bed](plan/solved/tavern-bed.feature.md); the agent's choices): the gold, then a night as a rest gives it
(health, mana, the conditions a rest cures) with no food eaten and no look for enemies. It takes 8 hours, or on until dawn
when that is 8 to 12 hours off: gone to bed in the evening, the party wakes at dawn. Rimgailė asks 5 gold for the
whole party; Aldona in Kernavė 8.

## Time

Decided 2026-12-15 (plan [calendar](plan/solved/calendar.feature.md); the clock and the sun: plan
[time-of-day](plan/solved/time-of-day.feature.md)). Every party tells the time roughly: the month and its part
(early, middle, late), no day and no year; the part of the day (dawn, morning, noon, evening, dusk, night), no hours.
The knowledge calendar (the Christian reckoning, taught by monks) shows the day, the month, the year and hh:mm.
Months bear Lithuanian names in English ("Of Dryness", "Of Linden"). Four seasons; sunrise and sunset follow the date
(about 55° N). The sundial by the minimap shows the time; it or R opens the rest screen: Rest (8 hours, health and
mana back, costs food; only where no enemy is near) for all, Wait 1 hour and Wait until dawn only with calendar.

Weekdays (the user, 2026-12-22; plan weekdays): seven, in an unbroken row over months and years, named as the
Lithuanian ones in English: First Day (pirmadienis, Monday) to Seventh Day. Day 1, 25 May 1250, is a Third Day (a
Wednesday). Only the calendar's exact date has them ("Third Day, 25 Of Cuckoos 1250, 17:42"); the rough time has none.

Implemented 2026-12-15 (plan calendar): day 1 is 25 May 1250; the real months, no leap years. The sun at 55° N: its
highest at 12:20 at midwinter, 13:20 at midsummer (a smooth turn between, the user's clock: up 4:38 to 22:01 at
midsummer, 8:45 to 15:54 at midwinter). Dawn and dusk: 45 minutes either side of sunrise and sunset; noon an hour
either side of the sun's highest. The party's food is days (the user, 2026-12-28; plan food-as-days), whoever eats:
a day on foot eats 1, a rest 1 in a region, 2 in a hostile one (`hostile`, [Maps](#maps): Vilkakalnis until its village is cleared), 3 in an
indoor map; a hired cook makes a rest eat 1 less, never below 1. A new party has 5. A tavern fills the store up to its
days ([Trade](#trade)). A rest heals every one of them to full health and mana and clears weak, afraid and unconscious; no rest or wait with a
hostile monster within 30 m or any chasing the party. The rest screen runs the clock at 160 game minutes a real second
(8 hours in 3 s). Calendar is taught by Vaidotas until monks come (plan languages).

The clock (plan time-of-day, implemented 2026-12-15): one game minute per real second (a day is 24 real minutes, MM's),
held while a screen is open (the character's, the spellbook, a building or a talk); travel adds its days. A new game
starts on day 1 at 9:00. The sun's path follows the date (plan calendar, above). Dawn and dusk: a warm, low sun and a red-orange horizon. Night: a dark blue sky
with stars and a moon across the sky from the sun, whose cold light casts; never black, the terrain near by still
shows. Indoors nothing changes but the clock. The party bar shows the sundial right of the minimap (a stone dial seen
aslant, the style's shadow on the hour, none at night; hh:mm on its edge with calendar; its info box the time told).

Lights of the night (plan night-lights, the implementer's choices, open to change), all following the sun under the horizon:
* The party carries a lantern outdoors, always on in the dark, for free: weak, 10 m, no shadows. Torchlight takes its
  place, brighter from its first rank and 15 m or more; indoors there is no lantern, a dark dungeon stays Torchlight's.
* Windows glow in the houses of every people (`windows` in decor.tsv): homes from dusk to a bedtime of their own between
  22:30 and 0:30, and again before a dark dawn; taverns, guilds, halls and the watch all night; churches and temples
  dimly all night; barns, stores and mills never.
* Outdoor fires (an altar, a brazier) light half as strongly again and half as far again at night.

Weather (the user, 2026-12-17; plan [weather-sunlight](plan/solved/weather-sunlight.feature.md)): visual only, no
effect on play; the simplest calculations. Looking at the sun fills the view with white glare. Clouds drift and dim the
sun as they cross it, no cloud shadows. Skies: clear, few clouds, cloudy, and overcast (a full grey sky, common in the
Baltics, but not the default: a fantasy world wants blue sky most days). Rain: plan rain, morning mist: plan morning-mist (both below).
Morning mist (plan morning-mist): half the autumn mornings, two in five in spring, one in five in summer, one in seven in
winter, picked by the date's hash; it gathers over the hour before sunrise, is full till an hour after it and gone two
hours after it; rain and snow wash it out. A white layer over the water and the low ground (every region's water lies at
0 m), its density falling by e every 6 m of height: a lake sits in it, a village 8 m higher has a thin veil, a hilltop is
clear. Nothing within 12 m of the eye is misty, and at 30 m, where monsters notice the party, it hides less than half.
Built: a sky state per 3 game hours, hashed from the date and hour (clear 35%, few 35%, cloudy 20%, overcast 10%),
faded into the next over 10 game minutes. Clouds: soft puffs on a flat field over the eye, drifting with one wind per
day, lit by the day (orange at dusk, dark at night); one over the sun leaves `1 - 0.7 * cover` of its light, shadows
fading with it, the ambient kept. Overcast: a flat grey sky of the day's light, no sun, moon or stars, 0.3 of the sun,
the haze greyer and nearer. Glare: a sun-coloured wash over the view, 0 beyond 35° off the view's axis, steep towards
the sun, weak when it is low, none when a hill, a house or a tree hides it (the depth round its point), under overcast,
indoors or at night; eased over ~0.3 s. Runs and shots keep a clear sky; `--weather` and a script's `weather` force
one. Rain (plan [rain](plan/solved/rain.feature.md)): 60% of the overcast hours fall, as snow in the winter months
(December to February): streaks (rain) or slowly swinging flakes (snow) in a box round the eye, drifting with the day's
wind, hidden by roofs and walls, none indoors; the haze nearer while they fall. Rain sounds outdoors (a synthesized
loop, its level by how much falls); snow is silent. No snow on the ground.
Action sounds (plan [action-sounds](plan/solved/action-sounds.feature.md), `game/action_sounds.*`): the party's own
actions outside the fight are heard, one short sound each, not placed in the world: a potion drunk (one sound for every
colour), a mix brewed, a mix that explodes (louder by its tier), a spell learned (one chime for every school), an item
picked up, put down, put on (cloth or metal), the spellbook opened. A drop that is refused (a spell not learned, an item
not worn, no room) says a dull no; a cast refused (mana, not ready, no target) fizzles. All synthesized
(`tools/audio/actions.py`), at the fight's level or below it, a strong explosion above it.
Soundscape (plan [soundscape](plan/solved/soundscape.tooling.md), `game/soundscape.*`): the map's `music` track and
looped ambience layers, each on a channel of its own so they add up, not replace each other. A sound at a place (an
animal: [Monsters](#monsters)) is heard by distance (full within 3 m, silent past 40 m or its own reach) and panned by its side; at
most 4 play at once.
Nature (plan nature-ambience): a region with `ambience nature` sounds by where the party stands, the hour and the
season. By day the birds of the open land, in the wood (by the share of forest floor round the party) a denser song and
leaves; at night crickets and now and then a tawny owl; one passes into the other over dawn and dusk, by the sun's real
hours. A height over the land (a hill fort's top) stands in the wind. A river murmurs, a lake laps, a bog's frogs croak
(loudest at night) by the distance to it (`sound` lines), silent 45 m past it. Rain lies over it all and hushes the birds
and crickets by up to 0.8. Spring is the loudest; in autumn few birds and crickets, in winter none, nor frogs: a breeze
is left. The caves have a bed of their own: `cave` (drips, a draught; the bat and the bog cave), `cave_dry` (the draught
alone; the fire proving grounds). In a house (a building's screen) nature is silent. Everything fades over 2.5 s. The
ambience has the effects' volume, no slider of its own.
Music (plan map-music): one looped track per map, calm and half ambient, no tavern jigs, by the people of the land:
`baltic_1` Pagirys, `baltic_2` Kernavė and Medvėgalis, `medieval_1` Ritterburg, `slavic_1` Belozersk (a medieval
stand-in until a Slavic one is found), `dungeon_1` the bat cave, `dungeon_2` the bog cave, `dungeon_3` the fire proving
grounds; `medieval_2` and `slavic_2` wait for new maps. `menu` plays on the title and in the party's creation; the main
menu over a game keeps the map's track, a house its region's. Tracks fade into each other (1.5 s). A map without a line:
`medieval_1` outdoors, its exit region's or `dungeon_1` indoors; `music none`: silence (the test maps). A missing file:
`medieval_1`, one line in the log. Only CC0 tracks.

### Reset

A region's monsters, animals and plants come back every two years (the user, 2026-12-28; plan region-monster-reset):
730 days on the clock, counted from the first visit to the map. An arrival in a later period than the last one's brings
them back, once however many periods went by; never under the party's eyes, and with no message. Each stands at its place, at full
health; the old corpses and what was on them are gone. **Only villagers, guards and chests do not come back** (the user).
Lying quest items, doors, traps, the explored map and buildings stay as they are. Dungeons never reset. Story monsters stay dead by their
line's `once` ([Maps](#maps)): Vilkakalnis' nykštukai and vermin, or they would overrun the rebuilt fort, and Belozersk's old bear.
A kill goal once met stays met; one not met starts over with the monsters. A load is no arrival; in a save from before this the
two years start at the next arrival.

## Open questions

1. Magic: schools of magic and spell books as MM, or our own system? (The schools a class learns: [Party](#party).)
   Decided so far (the user, 2026-12-15): spells are learned from two sources. The Christian towns sell spell books
   (letters and a tongue to read them). The Baltic magic shops sell **rune stones** (rune lore to read them) for
   fire, air, water and earth at normal and expert rank, for the normal spells of spirit, mind and body (the user,
   2026-12-20) and for Cure Poison (an expert spell, the user 2026-12-15). Done: plan magic-expert.
   Mind, spirit and body from expert rank up (Cure Poison aside) come only from the Christian books; the master spells
   of every school come from books only, no stones (the user, 2026-12-27). Grandmaster ranks and Light / Dark follow the
   party's path ([The path](#party)). Magic starts with the normal-rank spells of the elemental and self schools
   (the user, 2026-12-15; plan [magic-normal-spells](plan/solved/magic-normal-spells.feature.md)); Light and Dark come
   late in the game and are not refined yet. The first spells: [Magic](#magic) (each magic school a class starts with brings its cheapest
   normal spell's rune stone, or book where no stone teaches it).
2. Time: how food is found or bought beyond the tavern; the seasons' look (snow, bare trees).
3. Story: the main quest, the tone of the pagan and Christian conflict; the proposals in [game-lore.md](game-lore.md).
   Decided so far (the user, 2026-12-17): the opening is the duke's letter of invitation (freedom of faith, land,
   trade, arms) to his city, the main quest's place, with an abandoned hill fort as the prize: restoring it over
   several quests is the main line's first part, the devil worshippers' first hints; their raids on the restored fort
   push the party to pick an ally, which is the path choice; the duke Vytenis (placeholder); the party starts on the road, in Laumkiemis
   ([game-lore.md](game-lore.md#the-invitation)); the world roughly the Baltic map, travel between areas taking days
   ([game-lore.md](game-lore.md#the-world)). The devil worshippers of Saturn, enemies of both sides, not mentioned at the
   beginning, met later, fought midgame, their devils the late game's focus ([game-lore.md](game-lore.md#the-devil-worshippers)). Classes take
   names by their homeland ([game-lore.md](game-lore.md#classes-and-homelands)). The fort's arc up to the path choice is decided
   (the user, 2026-12-26; [game-lore.md](game-lore.md#vilkakalnis)); open: what follows it, but for the late game's magic sword
   (the user, 2026-12-28; [game-lore.md](game-lore.md#the-magic-sword)). After the path choice the other
   side feels betrayed; it turns hostile only by its [reputation](#reputation) (the user, 2026-12-28)
   ([game-lore.md](game-lore.md#the-path-and-betrayal)).
4. Alchemy: the mixing rules. Decided so far (the user, 2026-12-20): [Alchemy](#alchemy) (five basic colours, white
   and dark, the elements, grey, the table). Built since: the master and the grey
   mixes. Open: what grey + yellow and grey + the elements make (they explode now), the grandmaster's rare rows (plan
   alchemy-grandmaster).
