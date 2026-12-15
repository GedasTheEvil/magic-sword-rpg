# Where is X

Feature → files, the first place to look. One row per feature: don't read the whole file, ask
`tools/where.py <term>...` (the rows that hold every term, case-insensitive; `--list` prints the features only).
Paths without a top directory are under `src/`. Keep a row up to date in the commit that moves the code; a new feature
gets its row. Terms in [glossary.md](glossary.md).

| Feature | Files |
|---|---|
| Game start, window, main loop, first-person camera, `--map`, `--at`, `--entrance`, `--pitch`, `--shot`, the tables loaded, the party loaded and `--party-dump`, placed decor and monsters drawn from their rows, the camera modes, the keys, the move sounds (`Move`, `ReadKeys`) | `game/main.cpp`, `rules/game_state.h` (`GameState`: the party, its place, the clock), `game/options.*` (the flags), `game/world_scene.*` (the map shown, the start), `game/party_move.*` (the move, its sounds), `game/gl_window.*` |
| Outdoor region: region.map parser, heightmap and surface map, height and surface lookups (`loadRegion`, `heightAt`) | `world/region.*`, `world/map_lines.*`, `world/png_grid.*` |
| Data tables: TSV reader, typed cells, dice (`splitTsv`, `TsvReader`, `parseDice`) | `world/tsv.*` |
| Monster, decor, item and enchantment tables, their checks, loading, the files they name (`loadTables`, `checkTableFiles`) | `world/tables.*`, `content/tables/` |
| Party tables: classes and promotions, skills and their rank maxima, skill ranks, conditions, attribute bonus, default party (`loadPartyTables`) | `rules/party_tables.*`, `content/tables/{classes,skills,skill_ranks,conditions,attribute_bonus,party_default}.tsv` |
| Characters and the party: health and mana, conditions, skill ranks, the creation rule, equipping, `--party-dump` (`Character`, `Party`, `createCharacter`, `canEquip`) | `rules/character.*`, `game/main.cpp` |
| Inventory grid: fitting, placing, moving items between characters (`InventoryGrid`, `moveItem`) | `rules/inventory.*` |
| Skills page: known skills by group, raising with skill points, the skill info box, skill text (`skillsPage`, `skillRowAt`, `clickSkill`, `skillInfo`, `skillRaiseCost`, `canRaiseSkill`, `raiseSkill`, `SkillRow::text`, `CharacterView::skills`, `--points`) | `rules/character.*`, `rules/character_screen.*`, `game/character_view.*`, `game/main.cpp`, `content/tables/skills.tsv` |
| Stats page: current / base, gear bonus, armour class, attack and damage, experience a level needs, age (`statsPage`, `statLine`, `statInfo`, `gearBonus`, `currentAttribute`, `armourClass`, `meleeAttack`, `rangedAttack`, `experienceFor`, `updateMaxima`, `CharacterView::stats`) | `rules/character_stats.*`, `rules/character_screen.*`, `game/character_view.*` |
| Character screen (inventory screen): MM7 layout, buttons, paper doll layers and pixel hit test, grid, drag and drop, the swap on a taken slot and drinking a potion on the doll (`swapOn`, `inTheWay`, `drink`; plan inventory-ux), equip refusal messages, item info box, starting items, `--character`, `--skill` (`characterScreen`, `dollLayers`, `dollItemAt`, `ItemPictures`, `pickUp`, `drop`, `equipRefusal`, `itemText`, `CharacterView`, `giveStartingItems`) | `rules/character_screen.*`, `game/character_view.*`, `game/main.cpp`, `rules/character.*` |
| Paper doll pictures: figures per portrait, fist, room, worn items rendered on the body (`DOLL_W`, `ITEM_LAYERS`, `WEAPONS`); the MPFB bodies (`MACROS`, `Bodies`, envelope) | `tools/paper_doll.py`, `tools/blender/models/paper_doll.py`, `tools/blender/models/doll_body.py`, `media/textures/doll/` |
| Awards page: the award table, grant once, a knowledge the party's, the page's groups, rows, scrolling and info box, `award N ID` (`AwardRow`, `grant`, `has`, `awardsOf`, `awardText`, `awardsPage`, `awardAt`, `CharacterView::awards`, `grantAwards`) | `rules/awards.*`, `rules/party_tables.*`, `rules/character_screen.*`, `game/character_view.*`, `game/main.cpp`, `game/scenario.cpp`, `content/tables/awards.tsv` |
| Knowledge: the table, learn once for gold, refusals, the start knowledge, a teacher's `teaches` line and Learn tile, `know ID`, `gold N` (`KnowledgeRow`, `knows`, `learn`, `learnText`, `giveStartKnowledge`, `checkTeachers`, `Teaching`) | `rules/knowledge.*`, `rules/party_tables.*`, `world/talk.*`, `game/link_screens.*`, `game/scenario.cpp`, `content/tables/knowledge.tsv`, `content/talk/eitvilas.txt` |
| Unidentified items: the item instance (`Item`: id, enchantment, amount, identified), "Unknown" names, magic off until identified, the identify difficulty and power, a right-click identifies, the `?` mark, `id+enchantment=amount` in party_default.tsv (`foundItem`, `itemName`, `activeEnchantment`, `parseItem`, `identify`, `identifyAt`) | `rules/item.*`, `rules/character.*`, `rules/character_screen.*`, `game/character_view.*` |
| Table check of every table, map and named file (`bin/tablecheck`, in `make check`) | `tools/tablecheck/tablecheck.cpp` |
| Map check: reachability with the movement, link round trips, arrivals, movers' triggers, lights (`bin/mapcheck`, in `make check`; `checkMap`, `CheckedMap`); broken test maps | `world/map_check.*`, `tools/mapcheck/mapcheck.cpp`, `tests/maps/` |
| Decor flames and their light (`Flame`, `flameOf`, `lightOf`, `FLAME_LIGHT_LIFT`) | `world/flames.*`, `render/flame_light.h` |
| A table aligned in the terminal (`tools/table.py show FILE`) | `tools/table.py` |
| Item inventory pictures (rendered from the models, placeholders) | `tools/item_pictures.py`, `media/textures/inventory/` |
| Indoor map: indoor.map parser, sectors, polygon and volume checks, sector under a point (`loadIndoor`, `sectorHolding`) | `world/indoor.*` |
| Party movement: walking, running, steps, slopes, walls, headroom, jumps, falls, wading, footsteps (`moveBody`, `Ground`) | `world/movement.*`, `world/body.h` |
| Collision boxes of decor and monsters: walking round, stepping onto, jumping over (`Obstacle`, `ObstacleGround`, `box` column) | `world/collision.*`, `world/collision_box.h`, `game/world_scene.cpp` (`addObstacle`), `game/fight.cpp` (`addObstacles`: the living monsters') |
| Combat rules: hit chance, dice, blow or shot, damage, recovery, experience split, who a monster bites, the party down and waking (`hitChance`, `chooseBlow`, `rollBlowDamage`, `recoverySeconds`, `shareExperience`, `pickVictim`, `wakeParty`) | `rules/combat.*` |
| Monster behaviour: wander, notice by sight, chase over the walk grid, bite in reach, flee by nerve, give up and go home, bats swoop (`Monsters`, `WalkGrid`, `flees`, `temper`, `nerve`) | `world/monsters.*`, `content/tables/monsters.tsv` |
| The fight in the game: monster clips and sounds, Q and the click on a monster, arrows, corpses and loot, kills remembered per map, debug keys K and F5, the party down and its wake, portraits grey while recovering (`Fight`, `FightState`, `FightEvent`, `RayThrough`) | `rules/fight_state.*` (the rules, the state, the events), `game/fight.*` (the models, the sounds), `game/main.cpp`, `game/world_scene.*` (`RayThrough`), `game/party_hud.cpp` |
| Field decor models: stump, rocks, fence | `tools/blender/models/field.py`, `media/models/decor/` |
| The body's numbers (radius, height, step, slope, jump, fall damage, speeds) | `world/body.h` (`BodyTuning`) |
| Footstep sounds (per surface kind, wading) | `tools/audio/footsteps.py`, `media/sounds/steps/` |
| Map links: doors, exits, region edges, trips and arrivals, the travel prompt's timing (`doorInReach`, `tripThrough`, `tripOver`, `arrivalIn`, `standNear`, `EdgeWatch`); taking a trip, `--use` (`TakeTrip`, `UseDoor`) | `world/links.*`, `game/world_scene.*`, `game/main.cpp` |
| Movers: doors, lifts, secret walls, switches, keys; motion, triggers, riding, not squeezing (`MapMovers`, `use`, `update`); the use key and the locked message (`UseMover`, `--without`) | `world/movers.*`, `world/indoor.*`, `game/world_scene.*`, `game/main.cpp` |
| Full screens: the window above the party bar, no 3D view behind a screen (`screenArea`, `screenGround`, `LinkScreens::fullScreen`) | `core/ui_layout.*`, `render/ui_draw.*`, `game/main.cpp`, `game/party_hud.cpp`, `game/link_screens.*` |
| Building screen, walker talk box and travel prompt (dialog page layout and drawing; people, topics, portraits) | `core/dialog_layout.*`, `game/link_screens.*` |
| People (NPCs): buildings and npcs tables, talk files (greeting, pool lines, topics), their portraits (`NpcRow`, `BuildingRow`, `parseTalk`, `loadTalk`) | `world/tables.*`, `world/talk.*`, `content/tables/{buildings,npcs}.tsv`, `content/talk/`, `media/textures/npcs/`, `tools/portraits.py --npcs`, `tools/blender/models/villagers.py` |
| Walkers (villagers in the street): placement (`walker` lines), wander or path, waiting, talk reach, drawn with walk and idle clips (`Walkers`, `Villagers`, `VILLAGER_CLIPS`) | `world/walkers.*`, `world/region.*`, `game/villagers.*`, `game/main.cpp`, `tools/blender/models/villager.py`, `media/models/villagers/` |
| Indoor mesh: floors, ceilings, walls, joins between sectors, wall pieces, the movers' moving part (`buildIndoorMesh`, `wallPieces`, `MeshPart`) | `world/indoor_mesh.*` |
| Outdoor daylight: the sun's direction and colour, the sky's gradient, the haze, by the date and the hour; the sun, moon and stars on the sky (`dayAt`, `fairDay`, `Sky::draw`, `lightOutdoors`) | `world/daylight.*`, `render/sky.*`, `game/world_scene.cpp` |
| Calendar: dates of the clock's days, month and day parts, seasons, the sun's path over the year (sunrise, sunset), the time told roughly or exactly, the next dawn; months table (`dateOf`, `dayPart`, `sunrise`, `timeText`, `nextDawn`, `parseMonths`) | `world/calendar.*`, `world/tables.*`, `content/tables/months.tsv` |
| Rest screen: rest and wait, food, enemies near (`RestScreen`, `canRest`, `rested`, `restLayout`, `FightState::enemyNear`), R and the sundial's click, `food N`, `date D M Y`, `expect day`, `expect food` | `rules/rest.*`, `game/rest_screen.*`, `core/dialog_layout.*`, `game/fight.*`, `game/main.cpp`, `game/scenario.cpp` |
| Game clock: minutes since day 1, a minute a real second, held on screens, travel days, `time HH:MM`, `--time`, `expect clock`; the bar's sundial (`GameTime`, `parseClock`, `PartyHud::sundial`, `sundialShadow`, `PartyBarLayout::dial`) | `world/game_time.*`, `core/timer.*`, `game/main.cpp`, `game/scenario.cpp`, `core/ui_layout.*`, `game/party_hud.*` |
| Food and gold counts above the sundial (`PartyBarLayout::food`, `gold`, `ui::countText`, `PartyHud::counts`, `hud_icons.png` from `tools/textures/ui.py --only hud`) | `core/ui_layout.*`, `game/party_hud.*`, `tools/textures/ui.py` |
| Fire particles of torches, braziers, lamps; a decor model's flame and its light | `render/fire.*`, `world/flames.*` (`flameOf`), `game/world_scene.cpp`, `content/tables/decor.tsv` |
| Indoor drawing (a vertex array per texture, normal maps, back faces culled; the moving part refilled, `rebuildMoving`) | `game/indoor_view.*` |
| Indoor textures and normal maps (walls, floors, ceilings; textures.tsv) | `tools/textures/surfaces.py`, `media/textures/indoor/`, `content/tables/textures.tsv` |
| Test dungeon (rooms, corridor, stairs, ramp, gallery over a hall, torches) | `content/maps/test-dungeon/` |
| Terrain drawing (chunk meshes, surface blending, normal maps, water plane) | `game/terrain_view.*` |
| Terrain textures and normal maps (grass, dirt, sand, road, rock, lakebed, field, forest, moss) | `tools/textures/terrain.py`, `media/textures/terrain/` |
| Top-down map picture (regions; indoor maps by floor height, `--from --to`; collision boxes, `--boxes`) | `tools/map/render.py` |
| Region first draft (seeded hills, flat spots, lakes, rivers, roads, surfaces by height and slope) | `tools/map/region_gen.py` |
| Terrain edits of a region's PNGs (raise, lower, flatten, smooth, paint) | `tools/map/terrain.py` |
| First region Pagirys (village Laumkiemis, lake, river, fields, hill fort, grove, forest, bog; the game's default map) | `content/maps/pagirys/`, `game/options.h` |
| Test region | `content/maps/test-region/` |
| Trees (decor models): oak, pine | `tools/blender/models/trees.py`, `media/models/decor/` |
| Forest and bog flora: old oak, birch, spruce, linden, dead tree, reeds, hazel, fern | `tools/blender/models/flora.py`, `media/models/decor/`, `content/tables/decor.tsv` |
| Village buildings and decor: log houses, elder's house, smithy, tavern, granary (klėtis), barn, sweep well (svirtis), fire altar (aukuras), pier, palisade, gate, haystack; their boxes and doors | `tools/blender/models/village.py`, `media/models/decor/`, `content/tables/decor.tsv` |
| MD3 loading, normalization (`Centrify`), frames | `model/md3_mesh.*` |
| Animation clips, their files and playback (`ModelState`, `ClipFiles`, `AdvancePlayback`, `BlendOf`) | `model/model_info.*` |
| Drawing a model (`AnimatedModel`: load, compile to a vertex array, show a frame blend) | `render/animated_model.*` |
| Skinned models (plan skeletal-models): the `.glb` loader, poses, bone palette, attachment joints (`SkinnedMesh`); drawing with GPU skinning (`SkinnedModel`, `Skin::set`, the shaders' `skinMatrix`); the exporter and the Python reader | `model/skinned_mesh.*`, `render/skinned_model.*`, `render/gl/skin.*`, `external/cgltf/`, `tools/blender/gltf_export.py`, `tools/blender/glb.py` |
| Textures (PNG through stb_image), fonts (sheet and TrueType), the UTF-8 decoder and the glyph set (Lithuanian letters) | `render/textures.*`, `render/font.*`, `render/truetype.*`, `render/glyphs.h` |
| Lighting (point lights, the sun, metal mask), shadows (lamps' cube maps, the sun's cascades), motion effects, brightness | `render/lighting.*`, `render/shadow_maps.*`, `render/sun_shadow.*`, `render/motion_fx.*`, `render/brightness.*` |
| GL core path (matrices, immediate-mode `Batch`, default shaders, GL state, wide lines) | `render/gl/` |
| UI parts (panels, tiles, text, info box on a right-click `ui::info`, `InfoHold`, ornament band, the palette, the skins `--ui-skin`) and their layout | `render/ui_draw.*`, `core/ui_layout.*` |
| Skin palette (inks on a field, `ui::palette`, `hoverFill`), the inventory grid's granite setts (`ui::gridPicture`, `grid.png`), granite buttons (`stone.png`), iron frames, painting the skins' pictures, the ink contrast test | `render/ui_draw.*`, `tools/textures/ui.py`, `media/textures/ui/<skin>/`, `tests/unit/ui_palette_test.cpp` |
| Party creation screen (preset, portrait, name, sex, class, points, picks, Accept, Reset; `--create`, `--quick`; `PartyCreation`, `creationClick`, `PartyCreateView`, `CreateParty`) | `rules/party_create.*`, `game/party_create_view.*`, `game/main.cpp` |
| Loading screen (progress bar, steps, quit request; `LoadingScreen`, `LoadingView`, `loadingFraction`, `loadingRedraw`, `loadingLayout`) | `core/loading_layout.*`, `game/loading_view.*`, `game/main.cpp`, `game/world_scene.cpp` |
| Load phase timings in game.log (`INFO [load] <phase>: N ms`; `LoadPhase`) | `core/logger.*`, `game/main.cpp` |
| Party bar (portraits, health and mana bars, condition, selection, message line, compass, minimap, spellbook button and screen; `partyBar`, `PartyHud`, `selectMember`, `minimapTones`, `ui::message`) | `game/party_hud.*`, `core/ui_layout.*`, `rules/character.*`, `world/minimap.*` |
| Portraits and their expressions (the face by the worst condition, the hurt face, the pictures, the renderer (`LOOKS`); `Expression`, `expressionOf`, `HurtFaces`, `PortraitPictures`, `loseHealth`, key H, `--hurt`, `--condition`) | `rules/portrait.*`, `game/portrait_pictures.*`, `tools/portraits.py`, `tools/blender/models/portrait_bust.py`, `media/textures/portraits/` |
| Audio mixer (SDL3 streams, music fades) | `audio/mixer.*`, `audio/sound.*` |
| Game clock (real or virtual), logger, data paths, RNG, worker pool | `core/timer.*`, `core/logger.*`, `core/paths.*`, `core/rng.h`, `core/worker_pool.h` |
| Model viewer | `tools/model-viewer/viewer.cpp` |
| Blender model scripts and MD3 export | `tools/blender/models/*.py`, `tools/blender/md3*.py`, `tools/blender/models/common.py` |
| Plans: lifecycle, version, release notes | `tools/plan.py`, [plans.md](plans.md) |
| Scenario runner: scripts, `--play`, `make test`, play scripts, `resize WxH`, `expect viewport_w`, the play-check of `done-check` (`script::parse`, `Scenario::beforeEvents`, `play_check_failures`) | `core/scenario_script.*`, `game/scenario.*`, `tools/run_scenarios.sh`, `tests/scenarios/`, `tests/play/`, [testing.md](testing.md#scenario-tests) |
| Checks: stages, tidy, format, layers, legacy GL | `tools/check_stages.sh`, `tools/tidy.sh`, `tools/check_format.sh`, `tools/check_layers.sh`, `tools/gl_legacy.py` |
