# Glossary

The words used in the game, the code and the docs, and what they mean. One row per term, so a grep returns the whole
entry: `grep -i '| party ' docs/glossary.md`.

* **In game:** the word the player sees, empty for dev-only terms.
* **Code:** where the term lives (type, constant, function, file).
* A term with more than one meaning says so in its row.
* New term, or unsure of one: grep here first, add a row when you name a new thing.

Sections: [World](#world), [Party](#party), [Items](#items), [Models](#models), [Tooling](#tooling).

## World

| Term | In game | Meaning | Code |
|---|---|---|---|
| outdoor map | | an open region of the world: heightmap terrain, water, roads and placed models ([design.md](design.md#world)) | |
| indoor map | | a dungeon, cave, castle or house, entered through a door from an outdoor map ([design.md](design.md#world)) | |
| metre | | the world's unit: 1 GL unit is 1 metre, Y up; x east, z south | `BodyTuning::EYE_HEIGHT`, `CELL_METRES` |
| region | | an outdoor map: `content/maps/<name>/` with `region.map`, a heightmap and a surface map, 256 x 256 cells of 2 m (plan map-outdoor, [design.md](design.md#maps)) | `Region`, `world/region.h` |
| region.map | | a region's text: one keyword a line (`region`, `heights`, `surfaces`, `surface`, `water`, `edge`, `start`, `decor`, `monster`, `door`), `#` comments, metres; `decor` and `monster` name table rows | `parseRegionText`, `world/map_lines.h` |
| heightmap | | a region's 16-bit grey PNG: a height sample per cell corner, metres = base + grey x scale | `Region::heights`, `heightAt` |
| region draft | | a region's first heightmap, surface map and skeleton region.map, generated once from a seed (flat spots, lakes, rivers, roads); its PNGs are then edited, never generated again (plan map-tools) | `tools/map/region_gen.py`, `tools/map/terrain.py` |
| surface map | | a region's indexed PNG: a surface kind per cell through the `surface N kind` legend | `Region::surfaces`, `readIndexedPng` |
| surface kind | | what the ground is: grass, dirt, sand, road, rock, lakebed, field (ploughed earth), forest (its floor), moss (a bog's); a region cell's or an indoor texture's (textures.tsv); drives the ground texture and the footsteps | `SurfaceKind`, `SURFACE_NAMES`, `world/surface.h` |
| lakebed | | the surface kind under water | `SurfaceKind::Lakebed` |
| Pagirys | Pagirys | the first region, where the new game starts (plan village-map): `content/maps/regions/pagirys/`, the game's default map | `main.cpp` (default `--map`) |
| Laumkiemis | Laumkiemis | the village of Pagirys: log houses round a yard with a sweep well, the elder's, the tavern, the smithy, the herb woman's (plan village-map) | `content/maps/regions/pagirys/region.map` |
| Laumežeris | Laumežeris | the lake south-west of Laumkiemis, "the laumės' lake"; the pier on its north-east shore | `content/maps/regions/pagirys/region.map` |
| Juodupis | Juodupis | the river of Pagirys, "black river", from the north edge into Laumežeris; a ford where the forest track crosses it | `content/maps/regions/pagirys/region.map` |
| Ąžuolkalnis | Ąžuolkalnis | the hill fort north-west of Laumkiemis, "oak hill": a palisade round its flat top, a ramp road; the bat cave's outcrop at its foot | `content/maps/regions/pagirys/region.map` |
| Raganų raistas | Raganų raistas | the bog in Pagirys's forest, "the witches' bog": moss, pools shallow enough to wade | `content/maps/regions/pagirys/region.map` |
| placed thing | | what a map places by position: a decor model, a monster group, a door, the start | `PlacedDecor`, `PlacedMonster`, `RegionDoor`, `RegionStart` |
| decor model | | a static model placed on a map (trees), in metres: a row of `content/tables/decor.tsv` (`tree_oak`), its model in `media/models/decor/` | `DecorRow`, `PlacedDecor` |
| indoor.map | | an indoor map's text: one keyword a line (`indoor`, `textures`, `ambient`, `sector`, `wall`, `light`, `decor`, `entrance`, `door`, `exit`, `mover`, `switch`), `#` comments, metres; textures and decor name table rows (plan map-indoor) | `parseIndoorText`, `checkIndoor`, `world/indoor.h` |
| sector | | an indoor map's room piece: a clockwise polygon in plan with a floor and a ceiling height, each may slope; sectors overlap in plan only one above the other (Doom's, Build's) | `Sector`, `world/indoor.h` |
| join | | two sectors meet through an edge both have (the same end points, the other way round): the opening runs from the higher floor to the lower ceiling, the rest of the edge is wall | `wallPieces`, `world/indoor_mesh.h` |
| wall piece | | what is left of a sector's edge as wall once the openings into its joined sectors are cut out | `WallPiece` |
| entrance | | a named spot in an indoor map where the party comes in (`entrance ID X Y Z [yaw DEG]`); `bin/game --map` starts at the first | `Entrance`, `--entrance` |
| mover | | a moving part of an indoor map: a sector's floor or ceiling between two heights, triggered by use, step or a switch, maybe locked with a key item; a door (ceiling), a lift (floor), a secret wall (plan map-movers) | `IndoorMover`, `MapMovers`, `world/movers.h` |
| switch | | a wall of an indoor map that triggers movers when used (`switch SECTOR wall EDGE moves SECTOR...`, plan map-movers) | `IndoorSwitch`, `switchInReach` |
| key item | | a quest item a locked mover asks for (`key ITEM`): some member carries it, in the grid or on the doll (plan map-movers) | `carries`, `--without` |
| door | | a link a map places: outdoors at a point (`door X Z screen ID` or `map NAME entrance ID`, `[yaw DEG]` the way out), indoors on a sector's wall (`door SECTOR EDGE ...`); used within reach and in view with F, Enter or a click (plan map-links) | `RegionDoor`, `IndoorDoor`, `doorInReach`, `world/links.h` |
| exit | | an indoor wall door back out to a region: `exit SECTOR EDGE map REGION [entrance ID]`; the party comes out in front of the region's door that leads in (plan map-links) | `IndoorDoor::exit`, `tripThrough` |
| building screen | Leave | the screen a building's door opens instead of a 3D interior (MM's way): its name (buildings.tsv), its people's portraits; a click on one shows their greeting and topic tiles, a topic its text (plan village-npcs) | `LinkScreens::openBuilding`, `ui::buildingLayout`, `game/link_screens.h` |
| person, NPC | | someone of the world who is not in the party: inside a building (its screen shows them) or a walker in a region's street; a row of npcs.tsv: name, role, portrait, talk (plans village-npcs, village-walkers) | `NpcRow`, `Tables::npc`, `content/tables/npcs.tsv` |
| talk, topic, greeting | | what a person says: content/talk/<id>.txt, a greeting (or a pool of `line`s, one at random) and topics, each a tile with a title and its text | `Talk`, `Topic`, `parseTalk`, `world/talk.h` |
| devil worshippers | devil worshippers | the third faction (the user, 2026-12-17): a foreign people from the south and east who serve the devils of Saturn, foes of the tribes and the orders; their tongue cannot be learned ([game-lore.md](game-lore.md#the-devil-worshippers)) | |
| Saturn | Saturn | the devils' world; their nameless leader is "the great one", their sign a black cube ([game-lore.md](game-lore.md#the-devil-worshippers)) | |
| animal | Cow, Goat, Dog, Hen, Hooded crow, Sparrow | the village's farm animals and birds: timid monsters (`animal` clip set) placed by `monster` lines, a line's `wander R` their home area (plan village-animals) | `ANIMAL_CLIPS`, `tools/blender/models/farm_animals.py`, `birds.py` |
| animal pen | | the fenced pasture north of Pagirys's barns, a gate gap on its east side; the cows and goats graze inside (plan animal-pen) | `content/maps/regions/pagirys/region.map` |
| walker | | a villager walking a region: wanders a radius round their place or walks a path there and back, waits for the party in the way, turns to it when talked to; `walker ID X Z [radius R] [path X,Z;...]` in region.map (plan village-walkers) | `Walkers`, `world/walkers.h`, `Villagers`, `game/villagers.h` |
| talk box | | a walker's talk: their portrait, name, greeting and topics in a box over the view (the building screen's parts) | `LinkScreens::openTalk`, `ui::talkBoxLayout` |
| trip | | a journey to another map through a door, an exit or a region's edge, and the arrival it names (an entrance, the door to where it came from, the opposite edge); taken between frames | `Trip`, `TakeTrip`, `arrivalIn`, `standNear` |
| travel prompt | Travel to X? It takes N days. | the question at a region's edge with a neighbour; asked once, again after leaving the edge (`EDGE_REARM`) | `EdgeWatch`, `LinkScreens::askTravel` |
| dialog page | | a framed page with a title, an optional picture, a text field and a row of option tiles on the 160 x 100 canvas: the building screen and the travel prompt | `ui::dialogLayout`, `core/dialog_layout.h` |
| texture table | | `content/tables/textures.tsv`: the indoor textures by id, their picture (and `_n` normal map) and surface kind | `TextureRow`, `Tables::texture` |
| flame | | the fire a decor model carries (decor.tsv `fire`: torch, brazier, lamp, at `fire_at`): fire particles and a light where it stands | `FlameKind`, `DecorRow::fire`, `Flame` (game/main.cpp) |
| fire particles | | camera-facing sprites rising from a flame, yellow to red to smoke, stateless (dungeon-crawl's) | `Fire::draw`, `render/fire.h` |
| daylight | | the light outdoors: the sun (a directional light, no falloff), the sky's ambient, the sky's gradient and the haze into the horizon; the hour picks it (plans outdoor-lighting, time-of-day); `fairDay` the fixed afternoon (14:20) of tests and shots | `Daylight`, `dayAt`, `fairDay`, `world/daylight.h` |
| sun | | the directional light of the daylight: from `sunDir` (compass bearing and height), no wrap, so the far side of a model gets the sky's ambient alone; at night the moon's light takes its place (plan time-of-day) | `Daylight::sunDir`, `sunDirection`, `sunElevation`, `Lighting::Atmosphere::sun` |
| weather | sky state | the sky of a few game hours (plan weather-sunlight): clear, few clouds, cloudy or overcast, hashed from the date and hour (the same day the same sky), faded into the next; visual only; `--weather` or a script's `weather` forces one, runs and shots clear | `SkyKind`, `Weather`, `weatherAt`, `world/weather.h` |
| sunlight | cover | the sun's share the weather leaves: `1 - 0.7 * cover` (a cloud over the sun), times 0.3 under overcast; the scene's sun scaled by it | `Clouds::sunlight`, `sunCover`, `sunlightOf`, `expect sunlight` |
| glare | | the sun-coloured wash over the 3D view when looking at a sun in the open: steep by the angle to it, by its height, by what the clouds leave; eased over ~0.3 s; none indoors, at night or overcast | `glareOf`, `glareLeft`, `SunOpen`, `PartyHudFrame::glare` |
| puff | cloud | a soft disc of cloud on the sky dome; a cloud is a few of them, drifting with the day's wind on a flat field over the eye | `Puff`, `puffsOf`, `Sky::draw` |
| precipitation | rain, snow | what falls from an overcast sky (plan rain): on part of its hours, snow in winter; streaks or flakes in a box round the eye, anchored to the world, drifting with the day's wind; visual only, the rain's loop heard outdoors | `SkyKind::Rain`, `SkyKind::Snow`, `Weather::falling`, `Precipitation::draw` |
| game clock | | the game's time: minutes since day 1's midnight, a game minute per real second, held while a screen is open, travel adds its days (plan time-of-day) | `GameTime`, `world/game_time.h`, `time HH:MM`, `--time` |
| shadow map | | what a light's shadows are read from (plan realistic-shadows, always on): a cube map of distances round each of the 6 nearest lamps with a caster in reach (`LightDef::shadow`), the sun's cascades outdoors | `ShadowMaps`, `render/shadow_maps.*` |
| caster | | what throws a shadow: the models and monsters within 160 m of the party (also behind it), outdoors the ground's chunks for the sun alone; a lamp's own model casts none in its light | `ShadowMaps::Caster`, `CaptureCasters`, `Fight::castShadows`, `TerrainView::castShadows` |
| cascade | | one of the sun's 3 shadow maps over the view's depth (to 12, 40, 120 m; the last fades out), each fit to its slice's sphere and snapped to whole texels so the shadows stay put | `SunShadow::fit`, `render/sun_shadow.*` |
| sky dome | | the gradient drawn round the eye before an outdoor map: the horizon's colour at and below it, the zenith's above | `Sky::draw`, `render/sky.h`, `skyColour` |
| haze | | distance fog: clear to `fogStart`, then towards the fog colour (outdoors the horizon's) by `1 - exp(-density x distance)`; outdoors the far clip lies in it | `hazeAt`, `hazeDensity`, `Lighting::Atmosphere::fog` |
| chunk | | 32 x 32 cells of terrain drawn as one mesh, a pass per surface kind | `TerrainView`, `game/terrain_view.*` |
| temper | | how a monster takes the party: peaceful (never starts a fight; attacking one turns its kind that sees it), territorial (bites a party within its reach), hostile (rushes the party once it sees it), timid (never fights: flees a hit or a party within its shy distance; the animals, plan village-animals) (plan monster-combat) | `Temper`, `temper` column |
| timid, shy | | a monster that never fights (the farm animals and birds, plan village-animals): a hit, or the party within its `shy` metres in sight, makes it flee; a farm animal then goes home, a bird takes wing and lands where it lost the party | `Temper::Timid`, `MonsterRow::shy`, `shy` column |
| aloft | | a flyer on the wing: a bat always, a bird while it flees and until it lands; shows the fly clip (plan village-animals) | `Monster::aloft`, `ModelState::Fly` |
| nerve | | when a monster flees: reckless never, wary below 25 % health, coward below 50 % | `Nerve`, `flees` |
| walk grid | | the region's 2 m cells a monster walks: dry or wading water, no decor box, the slope to a neighbour walkable; its chase path is searched on it. Indoors (plan bat-cave) half-metre cells over the sectors' floors (the lowest where rooms overlap), a step or a walkable slope between two | `WalkGrid` |
| monster ground | | the map the monsters live on, a region's ground or an indoor map's sectors: the floor under a point, the room's top, the line of sight, the placed monsters (plan bat-cave) | `MonsterGround` |
| corpse | | a dead monster after its death clip: blocks nothing, lies until looted (a click or Space takes its gold), remembered per map for the session | `Monster::corpse`, `Fight::loot` |
| reach | | metres a monster's bite reaches, from its edge to the party's; a territorial one's trigger; the party's blow reaches as far | `MonsterRow::reach` |

## Party

| Term | In game | Meaning | Code |
|---|---|---|---|
| party | | the four characters the player leads, in first person ([design.md](design.md#party)) | `Party` (`rules/character.h`) |
| character | | one of the party: name, portrait, sex, class row, attributes, level, skills, health, mana, conditions, resistances, the doll and the inventory grid (plan party-stats) | `Character` |
| body | | the party in the world: one cylinder (radius 0.4 m, height 1.8 m, eyes at 1.6 m) that walks, steps, jumps and falls; its numbers in one header (plan first-person-movement) | `Body`, `BodyTuning`, `world/body.h` |
| ground | | what the body moves on: a region's terrain or an indoor map's sectors, both behind one interface | `Ground`, `OutdoorGround`, `IndoorGround` |
| footing | | the floor the body can stand on at a point: the highest within reach (a step, in the air a hair) with the body's height of room above and not too steep | `Ground::footing`, `Footing` |
| wall (movement) | | an edge whose far side has no footing for the body (indoors: an edge of the sector the body is in, with no footing past it in a sector that joins it); the body is pushed out of it and slides along | `IndoorGround::pushOut` |
| collision box | | what a placed decor model or monster blocks: a footprint turned with it and a height; the `box` column of decor.tsv and monsters.tsv (`W D H [X Z]` metres, several split by `;`, `none`), else the box round its model's frame 0 (plan object-collision; several: plan village-buildings) | `CollisionBox`, `BoxColumn`, `boxOfExtents` |
| obstacle | | a collision box placed in the world: within the step a floor (stepped onto, landed on), taller a wall; a monster's is never stood on, a dead one's blocks nothing | `Obstacle`, `ObstacleGround` (`world/collision.h`) |
| village building | Log house, Smithy, Tavern, Granary, Barn | a decor model of the village (plan village-buildings): log walls, thatch or shingles, MM's way (a solid outside, its door on the front opens a building screen, no interior); faces +z, its door at X 0 on the front of its first box | `tools/blender/models/village.py` |
| klėtis | Granary | the granary: a log storehouse raised on stones, a gallery along its front (decor `granary`) | `village.py` `build_granary` |
| karčema | Tavern | the village tavern, a long log house with a wide door (decor `tavern`) | `village.py` `build_tavern` |
| svirtis | Sweep well | a sweep well: a forked post, a long pole on it, a stone on its short end, the bucket on a rod over the well (decor `well_sweep`) | `village.py` `build_well_sweep` |
| aukuras | Fire altar | the stone fire altar of a sacred grove, a mound of stacked stones with a fire on top (decor `altar`) | `village.py` `build_altar` |
| smock mill | Windmill | the Baltic windmill (olandiškas malūnas): a tapered octagonal tower clad in shingles on a fieldstone base, a cap on top that turns the four lattice sails to the wind (decor `windmill`, plan village-props; its sails stand still) | `village.py` `build_windmill` |
| post mill | Windmill | stulpinis malūnas: a windmill whose whole plank body turns on one thick post over a trestle, the sails on its front, the tail pole and ladder at its back; Slavic or Germanic villages' (decor `windmill_post`) | `village.py` `build_windmill_post` |
| stable | Stable | a long low log house for horses, a wide double door, a hay rack and a hitching rail in front (decor `stable`); decor until a travel plan gives it a door for horse travel | `village.py` `build_stable` |
| flower bed | Flower bed | a farmyard bed of peonies, marigolds, lilies and rue by a house front: round in stones (`flower_bed`) or long in a wattle (`flower_bed_long`); jumped over, not walked through | `village.py` `build_flower_bed`, `flower` |
| cart | Cart, Hay cart | a two-wheeled farm cart, its shafts resting on the ground; `cart_hay` loaded with hay | `village.py` `cart` |
| barrel | Beer barrel, Beer barrels | a stave beer barrel with iron hoops, standing (`barrel`) or three on their sides on chocks (`barrel_stack`) | `village.py` `barrel` |
| prieangis | | a porch with its own small gable roof in front of a door (the elder's house) | `village.py` `build_log_house_elder` |
| žirgeliai | | the carved horse heads where a roof's wind boards cross above the gable | `village.py` `HORSE`, `gable_roof` |
| field decor | | the low and tall things of the outdoor region to walk round, step onto or jump over: stump, flat rock, boulder, standing stone, fence | `tools/blender/models/field.py` |
| wade | | walk in water up to 1 m deep (`WADE_DEPTH`); deeper water stops the party as a shore does | `OutdoorGround::footing` |
| tread | | what the feet are on, for the footstep sound: a surface kind, or water when wading | `Tread`, `treadOutdoors`, `treadIndoors` |
| free look | | the camera mode where the mouse turns the view (a shooter's); Tab switches it with fixed | `Camera::freeLook` (game/main.cpp) |
| fixed camera | classic mouse | the camera mode where the view keeps its pitch and turns by the keys only, the mouse a pointer; the right button held shows the info box of what is under it (plan classic-mouse-mode) | `Camera::freeLook` |
| turn mode | | combat in rounds, MM7's: the party's attack phase (each character once, B passes), its walk phase (5 steps at most), then the monsters' attack and walk phases; the world stops between them; Enter switches it on and off (plan turn-mode) ([design.md](design.md#combat)) | `TurnMode`, `TurnPhase` (rules/turn_mode.h) |
| recovery | | the wait after an action before a character or monster acts again: a weapon's `recovery` less the speed bonus, a monster's from its speed (plan monster-combat) | |
| temper | | when a monster starts a fight: peaceful (only when its kind is attacked), territorial (the party within its reach), hostile (once it notices the party) (plan monster-combat) | `temper` column, `monsters.tsv` |
| nerve | | when a monster flees: reckless (never), wary (below 25 % health), coward (below 50 %) (plan monster-combat) | `nerve` column, `monsters.tsv` |
| class | Fighter, Hunter, Missionary, Sorcerer, Herbalist | what a character is: base attributes, health and mana growth, the skills it may learn and their maximum rank, its homeland; two promotions ([design.md](design.md#party), plans party-stats, class-homelands) | `ClassRow`, `classes.tsv`, `className` |
| promotion tier | | a class's step: 1 at the start, 2 by a quest (Champion, Tracker, Cleric, Elementalist, Alchemist), 3 by the party's path, Light (Christian: the Order's name) or Dark (Pagan: a Baltic name); a row each in classes.tsv, a promoted row's empty cells its class's | `ClassRow::tier`, `ClassRow::from`, `Path` |
| homeland | Baltic, Germanic, Slavic | where a character comes from: its class's, the Fighter's picked; sets its names and starting knowledge (plans class-homelands, knowledge-per-person); shown on the Stats page | `Homeland`, `homelandOf`, `ClassRow::homeland`, `Character::homeland`, classes.tsv's and names.tsv's `homeland`, knowledge.tsv's `start` |
| Olden tongue | the Olden tongue (placeholder) | the ancients' common tongue: every party member speaks it, teachers and travellers too, traders its basics, villagers not; id `olden` (plans knowledge-per-person, languages) | |
| guild | Guild of Fire, ... | a magic school's guild: a shop of its school's rune stones and books (shops.tsv `guild`) that sells only to its members; membership per character, a knowledge row with a guild award (`AwardKind::Guild`), sold by a villager (`teaches guild_fire`), never at the guild; on the Awards page under Guilds (plan magic-guilds) | `ShopRow::guild`, `buy`, `content/tables/shops.tsv` |
| award | Awards | a row on a character's Awards page: a quest done, a promotion or a knowledge, each the character's own (plans awards-page, knowledge-per-person) | `AwardRow`, `Character::awards`, `grant`, `awardsOf`, `rules/awards.h`, `content/tables/awards.tsv` |
| quest | Current quests | a task a person gives (quests.tsv: giver, goal `bring` or `kill`, rewards, texts), a tile beside their topics; given, waiting, ready, done; the given ones in the Awards page's log, a done one an award (plan village-quests) | `QuestRow`, `QuestGoal`, `QuestProgress`, `Party::quests`, `questStep`, `talkQuest`, `markKills`, `rules/quests.h`, `content/tables/quests.tsv` |
| shop | Trade, Buy, Sell, Identify, Buy food | a person's trade (shops.tsv: keeper, stock, kinds bought, identify fee, meal price): the Trade tile opens its page, the wares on the shelf or the selected one's pack to sell from or have identified; prices by value, haggled by Merchant (plan village-shops) | `ShopRow`, `Party::bought`, `shelf`, `buy`, `sell`, `identifyFor`, `buyFood`, `haggle`, `rules/shops.h`, `content/tables/shops.tsv` |
| shelf | | a shop's wares on its page: a 16 x 9 grid of the inventory's cells, one picture per item with its count (plan village-shops) | `SHELF_WIDTH`, `Ware`, `shelf`, `ui::fieldGrid` |
| knowledge | | what a character knows without level or rank (a tongue: Olden, Baltic, Slavic, Germanic, Latin; letters, rune lore, cartography), from birth by its homeland or bought once from a teacher for gold by one character, an award on its own page; the party uses it while a conscious member knows it (plans knowledge, knowledge-per-person) | `KnowledgeRow`, `knows`, `conscious`, `knows`, `learn`, `rules/knowledge.h`, `content/tables/knowledge.tsv`, `teaches ID` (talk files) |
| rough time | | the time every party sees: the month and its part (early, middle, late), the part of the day (dawn, morning, noon, evening, dusk, night); the knowledge calendar shows the exact date and hh:mm (plan calendar) | `timeText`, `roughDate`, `exactDate`, `dayPart`, `monthPart`, `world/calendar.h` |
| sundial | sundial | the bar's time dial by the minimap: a stone dial seen aslant, the style's shadow on its hour lines (solar time), none at night; hh:mm on its edge with calendar; a click opens the rest screen (plan calendar) | `PartyBarLayout::dial`, `PartyHud::sundial`, `sundialShadow`, `hourLineDeg` |
| counts | | the bar's food and gold rows above the sundial: an icon and the number; a right-click shows the info box (plan hud-food-gold) | `PartyBarLayout::food`, `gold`, `PartyHud::counts`, `ui::countText` |
| rest | Rest | 8 hours on the rest screen (R): health and mana back, food used, only with no enemy near; waiting (1 hour, until dawn) needs calendar (plan calendar) | `RestScreen`, `canRest`, `rested`, `rules/rest.h`, `game/rest_screen.*` |
| calendar | | the knowledge of the Christian reckoning (taught by monks; for now by Vaidotas): the exact date and hh:mm, the wait buttons. The calendar's dates: day 1 is 25 May 1250, the real months, no leap years, month names from months.tsv (plan calendar) | `dateOf`, `gameDayOf`, `Date`, `MonthRow`, `world/calendar.h`, `content/tables/months.tsv`, `date D M Y` |
| food | Food | the party's count of meals (12 to start); a rest eats one for each character not dead or stoned (plan calendar) | `Party::food`, `START_FOOD`, `restFood`, `food N` |
| attribute | might, intellect, personality, endurance, accuracy, speed | the six base numbers of a character (no luck); a bonus from MM's stepped table | `Attribute`, `attributeBonus`, `attribute_bonus.tsv` |
| skill level | | a skill's number, raised with skill points from character levels; 0: not known | `SkillLevel::level` |
| skill points | | spent on the Skills page to raise a skill's level: from N to N+1 costs N+1 (MM7's rule), no level cap (plan character-skills-page) | `Character::skillPoints`, `skillRaiseCost`, `raiseSkill` |
| armour skill | light, medium, heavy, shield | armour by weight, not material: light (gambeson, padded linen, fur, leather), medium (mail, lamellar, scale), heavy (mail with plates, coat of plates); ids `light_armour`, `medium_armour`, `heavy_armour` (plan character-skills-page) | `Skill::LightArmour`, `Skill::MediumArmour`, `Skill::HeavyArmour` |
| skill rank | normal, expert, master, grandmaster | a skill's mastery, taught by a town trainer once its level is high enough, up to the class maximum (skills.tsv's column per class row); the level each needs in skill_ranks.tsv | `Rank`, `canRaiseRank`, `ClassRow::maxRank` |
| condition | good, weak, afraid, poisoned, diseased, cursed, insane, paralysed, unconscious, dead, stoned | a character's state, several at once; the portrait shows the worst (the highest severity) | `Condition`, `worstCondition`, `conditions.tsv` |
| party bar | | the framed band across the bottom of the screen: four portraits with health and mana bars and the worst condition, the spellbook button, the compass and the minimap (plan party-ui) | `ui::partyBar`, `PartyHud`, `game/party_hud.*` |
| selected character | | the one who acts (casts, opens the inventory); keys 1 to 4 or a click; one who is unconscious or worse passes it on | `selectMember`, `keepSelection`, `canAct` |
| message line | | one line of text above the party bar (on a full screen's ground while one is open) for an event; a new one replaces the old, it fades after a few seconds | `ui::message`, `ui::messageLine` |
| full screen | | a screen (the character's, the spellbook, a building's) that takes the whole window above the party bar, no 3D view drawn, its 160 x 100 content centred on the panel ground (plan full-screen-screens) | `ui::screenArea`, `ui::screenGround` |
| info box | | a label on the skin's field (linen in birch, dark wood in wood-iron) with the pointed element's info (a portrait, an item, a button), shown only while the right button is held on it, gone on release; nothing shows on hover, MM6-8's way (plan right-click-info) | `ui::info`, `ui::drawInfo`, `ui::holdInfo`, `InfoHold` |
| skin palette | | what goes on a skin's field: its inks (text, dim, red, green), the hover mark, the lines, an info box's rim; birch's dark brown on linen, wood-iron's light bone on dark stained wood (plan dark-character-screen) | `ui::Palette`, `ui::palette`, `ui::paletteOf`, `ui::hoverFill` |
| sett | | one cut granite paving stone of the inventory grid in the wood-iron skin, a stone a cell (granite, not MM's marble: Baltic old-town streets; plan dark-character-screen) | `media/textures/ui/wood-iron/grid.png`, `ui::gridPicture`, `tools/textures/ui.py` `sett_grid` |
| granite block | | a button (tile) in the wood-iron skin: one cut granite stone with chamfered edges; the primary button red granite (plan dark-character-screen) | `ui::tile`, `stone.png`, `stone-red.png`, `STONE_TILE` |
| minimap | | the bar's north-up square of the map around the party (48 m), surfaces or floors as colours, decor and monsters as dots, the party an arrow | `MinimapArea`, `minimapTones`, `MinimapView` |
| explored grid | | per map, the cells the party has come within sight of (30 m outdoors, 6 m indoors; walls do not block it), kept for the whole game, filled for every party; the map screen shows only those (plan map-screen) | `ExploredGrid`, `MapMemory`, `GameState::maps`, `world/explored.h` |
| map screen | Map | M: the full screen of the map the party is on, only its explored cells, its doors and exits seen, the party's arrow; refused without cartography ("No one can read a map"; plans map-screen, cartography) | `MapScreen`, `mapScreenLayout`, `readsMaps`, `rules/map_screen.h`, `game/map_view.*` |
| training hall | | a town building that trains a character to the next level for gold | |
| default party | | the four characters the creation screen starts with (its preset), and the game when a play flag skips the screen: Fighter (Baltic), Herbalist, Missionary, Sorcerer; 200 gold (`START_GOLD`) | `defaultParty`, `party_default.tsv` |
| creation screen | party creation | the screen before the game where the four characters are made: portrait, name, sex, class, bonus points, two picks; Accept starts the game (plan party-create) | `PartyCreation`, `PartyCreateView`, `rules/party_create.h` |
| people (of a face) | | the people a face belongs to: Baltic (8 to 15), Slavic, Germanic, or none (a variety face, 0 to 7); its race mix and face targets (`PEOPLES`), its colouring and dress ([design.md](design.md#looks-of-the-peoples)); a character's homeland's faces come first on the creation screen (plan baltic-faces) | `PortraitRow::people`, `portraitOrder`, `PEOPLES` in `tools/blender/models/doll_body.py` |
| portrait | | one of the 16 faces (`PORTRAITS`), 8 men and 8 women (`portraits.tsv`): it sets the character's sex, a step draws a name of it (`names.tsv`); tied to no class; a character's is its number, 0 to 15: 0 to 7 the variety faces, 8 to 15 the Baltic ones (plans portraits, portrait-sex-name, baltic-faces) | `Character::portrait`, `PORTRAITS`, `tools/portraits.py` |
| expression | face | a portrait's face: neutral, hurt, afraid, sick, unconscious, dead, stoned; the worst condition's, the hurt face for a moment after a loss of health (plan portraits) | `Expression`, `expressionOf`, `HurtFaces`, `rules/portrait.h` |
| creation rule | | a new character: a tier 1 class, its bonus points spread over the attributes within their ranges, its two fixed skills and two picked from its list | `creationErrors`, `pointsLeft`, `createCharacter`, `CreationChoice` |
| resistance | fire, air, water, earth, poison, body | a character's defence against one of six damage kinds, 0 to 200: the class's base, gear and spells add (plan character-stats-page); see monster resistance | `Character::resist`, `Resistance`, `currentResistance`, `resist_*` in classes.tsv |
| monster info | info box | the box the right button held on a monster, a corpse or a villager shows: name, health, its model live, effects, numbers, resistances (plan monster-info) | `MonsterInfo`, `monsterInfo`, `ui::monsterInfoLayout`, `MonsterInfoView` |
| monster resistance | immune | the percentage of one damage type's damage a monster ignores, always: 50 halves, 100 (immune) takes none (plan monster-resistances, design.md Combat) | `MonsterRow::resist`, `IMMUNE`, `resistedDamage`, `immune`, `resist_*` in monsters.tsv |
| damage type | physical, fire, air, water, earth, poison, body, mind, spirit, light, dark | what a hit does damage with; the party's blows and shots are physical (plan monster-resistances) | `DamageType`, `DAMAGE_TYPE_NAMES` |
| casting attribute | | the attribute whose bonus feeds mana: intellect, personality, both (their mean, the Herbalist) or none (the Fighter) | `Casting`, `maxMana` |
| purse | | the party's gold, one for all four | `Party::gold` |
| inventory grid | | each character's own grid of 64-pixel cells (14 x 9, MM7's); an item takes the cells of its picture, none overlap | `InventoryGrid`, `moveItem`, `rules/inventory.h` |
| doll position | | a place on the paper doll: a slot each, six for the rings; a two-handed weapon or a long piece covers others | `DOLL_POSITIONS`, `canEquip`, `coveredBy` |
| recovery | | seconds a character waits after a blow or a shot: its weapon's `recovery` less 2 % a speed bonus point, at least 30 %; its portrait greys meanwhile. A monster's comes from its speed (plan monster-combat) | `recoverySeconds`, `monsterRecovery` |
| party down | | no character able to fight: the view fades out, all wake at Pagirys's start with 1 health, half the gold lost | `partyDown`, `wakeParty` |

## Items

| Term | In game | Meaning | Code |
|---|---|---|---|
| data table | | a TSV file in `content/tables/`: a header row names the columns, `#` comments, empty cells the defaults; checked at load and by `bin/tablecheck` (plan data-tables) | `world/tsv.h`, `world/tables.h` |
| forage spot | | where a reagent grows in a region (`forage ITEM X Z [count N] [radius R]`), drawn as its plant, picked once into the selected one's grid or the next one's with room, remembered per map for the session (plan foraging) | `PlacedForage`, `forageSpread`, `ForageSpot`, `ForageState`, `putInGrids`, `rules/forage.h` |
| foraging | Foraging | a knowledge (plan foraging-knowledge), no longer a skill: the party picks forage spots while a conscious member knows it; every herbalist from birth (knowledge.tsv `start herbalist`), Žieda teaches it | `FORAGING`, `canForage`, `plantHint`, `KnowledgeRow::startClasses`, `rules/forage.h` |
| plant | | the decor row a reagent's forage spots are drawn with (reagents.tsv `plant`, `plant_<id>`) (plan foraging) | `ItemRow::plant`, `Scene::plants`, `tools/blender/models/forage.py` |
| item kind | | which items file an item is in: melee, ranged, armour, jewellery, reagents, potions, quest, books, misc; one id space over them | `ItemKind`, `ITEM_KIND_FILES` |
| slot | | a place on the paper doll: main hand, off hand, ranged, head, body, cloak, belt, hands, feet, neck, six rings | `Slot`, `SLOT_NAMES` |
| covers | | every slot an item takes, its own first (a two-handed weapon the off hand too, armour with boots `body feet`) | `ItemRow::covers` |
| paper doll | | the figure on the character screen (one per portrait, each its own MPFB body in one pose), the worn items drawn on it as layers fitted to the envelope, in a room, MM6's way ([design.md](design.md#items)) | `dollLayers`, `DOLL_PICTURE_W`, `tools/paper_doll.py` |
| envelope | | the paper doll's widest body: per vertex the outermost of the 8 variety faces' posed MPFB bodies (the later faces' builds keep within them, plan baltic-faces); worn items are built on it so one picture fits every figure (plan inventory-screen) | `Bodies.envelope`, `ENV` in `tools/blender/models/paper_doll.py` |
| doll layer | | one picture on the paper doll in draw order: the figure, an item at its doll_offset (else its slot's anchor), the fist over the main-hand weapon; the pointer takes the topmost item whose picture covers the pixel under it | `DollLayer`, `dollItemAt`, `ItemPictures` |
| character screen | inventory screen | one character's inventory grid, buttons (Stats, Skills, Inventory, Exit) and paper doll on the full screen above the party bar, MM7's layout; items drag within the grid, onto the doll, onto a portrait (plan inventory-screen) | `characterScreen`, `CharacterView`, `rules/character_screen.h` |
| drink | drink | a potion dropped on the paper doll: that character drinks it, its effect (heal, cure poison) applies, it is used up (plan inventory-ux) | `drink`, `Drink`, `PotionEffect`, `ItemRow::potion` |
| swap | | a worn item dropped on a taken doll slot goes on; what was in the way goes into the character's grid (plan inventory-ux) | `swapOn`, `inTheWay` |
| Stats page | Stats | the character screen's page in the grid's place: current / base attributes, health, mana, armour class, condition, age, level, experience, attack and damage, the six resistances, MM8's look without luck (plan character-stats-page) | `CharacterPage::Stats`, `statsPage`, `StatRow`, `statLine`, `statInfo` |
| Skills page | Skills | the character screen's page in the grid's place: the known skills by group in MM6's two panels, their rank and level; a click spends skill points, a right-click shows the skill's info (plan character-skills-page) | `CharacterPage::Skills`, `skillsPage`, `clickSkill`, `skillInfo` |
| current / base | 28 / 25 | a number with the gear on, over the character's own: green above, red below (plan character-stats-page) | `currentAttribute`, `StatTone` |
| gear bonus | | the sum of one effect's amounts on the worn, identified items' enchantments (an unidentified item's magic does not work) | `gearBonus`, `gearParts` |
| armour class | | how hard a character is to hit: the armour worn, its `armour` enchantments, the speed's bonus, each armour piece's skill level; never below 0 | `armourClass`, `ArmourClass` |
| attack | Attack, Shoot | the to-hit bonus of a melee hit or a shot: the weapon's, the accuracy's bonus, its skill level; damage the dice plus might (melee only); MM7's until the combat plan | `meleeAttack`, `rangedAttack`, `Attack` |
| held item | | the item the pointer drags on the character screen, out of its place; a refused drop puts it back | `HeldItem`, `pickUp`, `drop`, `putBack` |
| starting items | | what a character starts with: the item of each skill it has (skills.tsv's `start_item`, in the grid, never worn); a default character's place extras (party_default.tsv's `items`, empty for now) | `SkillRow::startItem`, `giveSkillItems`, `CreationChoice::items`, `giveStartingItems` |
| inventory picture | | an item's one flat picture, in the grid and on the doll; its grid cells from its pixel size (64 a cell); a worn item's is its doll layer | `media/textures/inventory/`, `itemCells`, `tools/item_pictures.py`, `tools/paper_doll.py` |
| enchantment | | MM's random bonus on a base item ("Sword of Fire"): applies to weapons, worn items or any | `EnchantmentRow`, `content/tables/enchantments.tsv` |
| treasure level | | MM's 1 to 6: the range an enchantment rolls at | `MAX_TREASURE_LEVEL` |
| item (instance) | | one item the party has: its row's id, the enchantment on it and its amount, whether identified; saved as it is | `Item`, `rules/item.h` |
| unidentified item | Unknown sword | an item found with an enchantment, or whose row's `identify` is above 0 (potions): named "Unknown" and its type, its magic off until identified (plan unidentified-items) | `Item::identified`, `unknownName`, `activeEnchantment` |
| identify difficulty | | the Identify item power an item needs: the larger of its row's `identify` and its enchantment's lowest treasure level | `identifyDifficulty` |
| identify power | | the Identify item skill's level times its rank's factor (normal 1, expert 2, master 3); grandmaster: anything | `identifyPower`, `canIdentify` |
| dice | | `3d4`, `2d6+1` or a plain number, in the tables' damage and amount cells | `Dice`, `parseDice` |
| unidentified item | Unknown sword | an item not yet identified: "Unknown" and its type (plan unidentified-items) | |

## Models

| Term | In game | Meaning | Code |
|---|---|---|---|
| clip | | one animation of a model, one MD3 file (`<name>_att.md3`: the attack clip), or one named animation of a skinned model's `.glb` (`att`) | `ModelState`, `ClipFile`, `SkinClipName` |
| reference clip | | the first clip of a model's list: required, sets the normalization of every clip (frame 0) | `ModelInfo::reference` |
| skinned model | | a model whose mesh is stored once and moved by the bones of a rig: a `.glb` with every clip in it, drawn by GPU skinning (plan skeletal-models); the others are MD3, every frame's vertices stored | `SkinnedMesh`, `SkinnedModel`, `AnimatedModel::AdoptSkinned` |
| bind pose | | the pose a skinned model's mesh is stored in (the rig's rest pose); each joint's inverse bind matrix takes a vertex from it into that joint's space | `SkinnedMesh::inverseBind` |
| bone palette | | a skinned model's joint matrices of one pose (each times its inverse bind matrix), uploaded per draw; the vertex shaders move each vertex by its 4 weighted joints | `SkinnedMesh::Palette`, `Skin::set`, `render/gl/skin.h` |
| attachment point | | a named joint of a skinned model whose matrix a held thing follows (`hand.R`) | `SkinnedMesh::JointMatrices`, `JointIndex` |
| tier | | one of the three strengths of a monster family, 1 to 3, a monsters.tsv row each (base, giant, boss in dungeon-crawl's textures) | `MonsterRow::tier`, `TIERS` |
| monster family | | MM's three tiers of one creature (`rat`, `rat_giant`, `rat_plague`): tier 1's id is the family's, the others start with it and `_` | `MonsterRow::family` |

## Tooling

| Term | In game | Meaning | Code |
|---|---|---|---|
| main menu | Main menu | the menu at the title (New game, Load, Save, Options, Credits, Exit; over the village's still) and over the paused game (Escape, Resume first); Load, Save and Credits greyed until their plans (plan main-menu) | `MainMenu`, `MenuItem` (`rules/main_menu.h`), `MainMenuScreen`, `RunTitleMenu` (`game/main_menu_view.h`) |
| settings | Options | the player's choices kept between runs in `~/.config/magic-sword-rpg/settings.ini` (volumes, mouse, always run, window, brightness); command-line flags win, scenario runs and shots keep the defaults (plan main-menu) | `Settings`, `SettingsFile` (`core/settings_ini.h`), `ApplySettings` |
| always run | Always run | the Options row (`always_run` in settings.ini, off by default): the party runs and Shift walks; run = Shift XOR it (plan always-run) | `Settings::Controls`, `runs` (`core/settings_ini.h`), `OptionRow::AlwaysRun` |
| title still | | the main menu's background at the title: a shot of Pagirys, `media/textures/ui/title.png`, made by `tools/textures/title.sh` (plan main-menu) | `MainMenuView` |
| draft plan | | an idea for later, `docs/plan/<slug>.<kind>.draft.<model>.md` (`sonet` simple, `opus` complex) ([plans.md](plans.md)) | `docs/plan`, `tools/plan.py` |
| media group | | a group folder one level below a media or content folder (`textures/inventory/weapons/`, `maps/regions/`); code names a file without it ([development.md](development.md#media-groups)) | `Paths::find`, `Paths::findDir`, `tools/media_paths.py`, `tools/media_check.py` |
| version | | the game's version in `.version`, pride versioning `PROUD.DEFAULT.SHAME`, `-dev` after it while a plan waits for its play-test ([development.md](development.md#build-and-run)) | `tools/plan.py` |
| load gate | | the job cap and resource floors every compile, link and tidy goes through | `tools/load_gate.sh` |
| map check | | `bin/mapcheck`: every map playable, the body moved by the movement itself from every arrival; errors and warnings fail `make check` (plan map-check, design.md Maps, Checks) | `checkMap`, `world/map_check.h`, `tools/mapcheck/` |
| way out | | for the map check: a place the party leaves a map from (an exit, a map door, an edge with a neighbour) or a region's start; a place reached with no way back to one is an error, reported at the one-way drop, slope or jump into it | `reportTraps` |
| scenario | | a script that drives the game on the virtual clock: setup commands, then run commands, shots and `expect` checks; `tests/scenarios/<name>.txt`, run by `make test` ([testing.md](testing.md#scenario-tests)) | `script::parse`, `src/game/scenario.h`, `tools/run_scenarios.sh` |
| play script | | a plan's play-test start, setup commands only, `tests/play/<slug>.txt`, played with `bin/game --play` ([testing.md](testing.md#play-scripts)) | `Scenario::Mode::Play`, `tools/plan.py` |
| setup command | | a scenario line that starts the game where the script wants it (`map`, `at`, `party`, `give`, ...), before the first run command | `script::CommandDef` |
| loading screen | | the screen between the party creation and the world, and on a map trip: "Loading", the map name, a progress bar; steps per decor placed and per later load step (plan loading-screen) | `LoadingScreen`, `LoadingView`, `loadingFraction`, `loadingRedraw` |
| load phase | | one timed part of a load, logged as `INFO [load] <phase>: N ms` when it ends (plan fast-loading) | `LoadPhase` |
| glyph | | one character a font draws: printable ASCII, the gamepad symbols (control bytes 1-8), the 18 Lithuanian letters; other text is approximated or `?` (plan lithuanian-letters) | `glyphOf`, `decodeUtf8` (`render/glyphs.h`) |
| game state | | everything the game is, gathered in one GL-free struct: the party, the selected one, its map, where it stands and looks, the clock, its fall; what a save will hold (plan architecture-game-state) | `GameState`, `rules/game_state.h` |
| fight state | | the fight's rules and state without GL or sound: the map's monsters, the kills remembered per map, the missiles, the recoveries; it returns fight events (a sound, a message) that the game's `Fight` plays (plan architecture-game-state) | `FightState`, `FightEvent`, `rules/fight_state.*` |
| screen stack | | the screens over the game (a building's, a talk, the travel prompt, rest, the character's, the spellbook) in a fixed order; the first open one is the top and takes the events it wants, the rest go to the exploration; an open screen holds the world still (plan architecture-game-state) | `Screen`, `ScreenStack`, `game/screen.*` |
| world scene | | the map the party is on as the game shows it: the map with its ground and views, its placed models and flames, the 3D frame, the start and the trips | `World`, `Scene`, `DrawScene`, `TakeTrip`, `game/world_scene.*` |
| spell | | a magic action from spells.tsv: school, rank, mana, recovery, target (monster, party, character, none) and per-rank amount, size, length; known per character, cast from the spellbook or by Z (plan magic-normal-spells) ([design.md](design.md#magic)) | `SpellRow`, `Character::spells`, `rules/magic.h`, `content/tables/spells.tsv` |
| spell book, rune stone | | an item whose `teaches` column names a spell: dropped on a paper doll it teaches the spell and is used up; books for every school, rune stones (runes.tsv) for fire, air, water, earth and First Aid; one picture per school and rank (`book_fire_normal`) (plan magic-normal-spells) | `ItemRow::teaches`, `ItemKind::Rune`, `learnSpell`, `books.tsv`, `runes.tsv` |
| quick spell | | the spell Z casts for a character, set by Z on a spellbook row; at the closest monster, or on the caster (plan magic-normal-spells) | `Character::quickSpell`, `StatRow::QuickSpell` |
| buff | | a lasting spell's effect with an end in game minutes, on the party (Torchlight, Far Sight, Feather Fall) or a character (Stone Skin, Bless, a resistance, ...); a cast again renews it; icons on the view and the portraits (plan magic-normal-spells) | `Buff`, `Party::buffs`, `Character::buffs`, `addBuff`, `expireBuffs`, `buffAmount`, `partyBuff` |
| aim | | the state after picking a monster spell in the book: a click on a monster casts it, Q at the closest, Escape cancels; a character spell's aim waits for a portrait or 1 to 4 (plan magic-normal-spells) | `Exploration::Aim` |
| undead | | a monster Turn Undead makes flee (`undead` column of monsters.tsv: the mummies) (plan magic-normal-spells) | `MonsterRow::undead`, `Monster::turned` |
| spell slot | | a spell's fixed place in its school's spellbook grid: the school's rows in spells.tsv's order, 11 at most (the first cell is the school's picture); empty while unknown (plan magic-normal-spells) | `SPELLBOOK_SLOTS`, `schoolSpells`, `SpellbookLayout` |
