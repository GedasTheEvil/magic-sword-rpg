# Model remodelling (history)

The original Blender sources were lost, so every model of the game was rebuilt procedurally in Python. That work is
done; this file is its record, with notes per model (the Egyptian ones went with plan dungeon-crawl-cleanup; git has them). Making a new model: [modeling.md](modeling.md) (tools, format
conventions, steps). New model notes go in the script's docstring, not here.

## Model notes
* Idle clips (`missing-idle-clips`): `_idle`, loops, shown while a monster stands (blocked,
  out of range, waiting); without one the walk clip stood in and the monster walked on the spot. Feet planted at the leg's
  rest foot, the lowest point at walk frame 0's. Rat 32 (sniffs: head up and turning, quick nods, the tail sweeping), worm 40 (a slow coil, the reared front turning, the jaws
  tasting), plant 40 (dormant: the bloom half closed and nodding; its walk file stays the awake loop), scorpion 40 (the tail swaying, the claws opening and closing), egg cluster 40 (dormant: one slow pulse up the mound). The
  rooted two stand dormant on it until they have bitten or been hit (`Monster::Seek`), then show the walk file. The
  giant kin and the bosses on these models (the scorpion queen, the ringed worm) share them. Each script writes
  its idle file alone with `-- --export-clip _idle`.
* `tools/blender/mdl2md3.py` - one-off converter used to move from the old text `.mdl` files (still in git history).
* `tools/blender/models/worm.py` - creature example: surface of revolution body, spine posed from a parametric curve
  (every frame keyed), hinged jaws, floor lift from jaw tips.
* `tools/blender/models/rat.py` - quadruped example: one loft from rump to nose blended over hips/chest/head bones, trot gait
  with two-bone leg IK (two strides per walk clip), FK tail chain laid onto the floor where it would sink (limp in the die clip),
  per-frame floor fix from a numpy copy of the skinning. The jump clip (`rat_jump.md3`, 10 frames, plays once: crouch, push-off,
  stretched in the air, paws reaching down, landing crouch) stays on the floor; the engine moves it along the arc
  (`Monster::UpdateJump`, `MONSTER_JUMP_*` in `src/level/tuning/gameplay_monsters.h`). Bakes two textures on the same UVs: `rat.png` and `rat_giant.png`
  (near-black mangy fur, red eyes); `RAT_TEX=giant` shows the giant one in review renders.
  Climb (`rat_climb.md3`, 16 frames, loops, back to the camera): a bound, the hind feet push together, then the forepaws reach and
  pull (a rung is about a hind leg's reach); body pitched 82 deg nose up, belly to the ladder (+Y); gripping paw tips on IK targets
  slide down one rung per cycle (`CLIMB_*`, `climb_params`); the tail hangs. Prints `climbRise` / `climbGrip`; `-- --export-climb`
  writes only it; `RAT_LADDER=1` adds a ladder stand-in.
* `tools/blender/models/bat.py` - flying monster example: wing arm + four finger bones posed by FK deformation matrices, double-sided
  membrane grids between fingers / arm / leg with blended weights (they stretch and crumple when folding). Clips: fly (move, the
  normalization reference; body height fixed, the engine flies it), attack, die (floor-fixed every frame to fly frame 0's lowest point),
  idle (`bat_idle.md3`, hanging head down by the feet, feet at a constant height 0.199 wingspans above the origin). The wing tips dip
  0.25 wingspans below the origin on the downstroke (`BAT_WING_DIP`). Bakes `bat.png` and `bat_giant.png` on the same UVs;
  `BAT_TEX=giant` shows the giant one in review renders. `--boss-texture` bakes only `bat_vampire.png` (the vampire bat
  boss: blue-black fur, blood-red veins, crimson eyes). Sounds: `tools/audio/bat_sounds.py` (`media/sounds/monsters/bat_{att,die}.wav`).
  Engine: `Monster::Fly` (`Locomotion::Fly` in `KINDS`, `src/level/rules/monster_kinds.cpp`): hangs from `BAT_CEILING` by the idle clip's top, swoops through the player and back
  (`BAT_*` in `src/level/tuning/gameplay_monster_kinds.h`), falls to the floor on death.
* `tools/blender/models/mimic.py` - ambush monster example: the shell is `items.build_chest` itself (same vertices, UVs read back from
  `treasure_chest.md3`, `treasure_chest.png` copied unchanged into the left half of the 1024 x 512 `mimic.png`; the mouth parts are baked on
  their own into the right half), so the rest pose is the item vertex for vertex: frame 0 of `mimic_idle.md3`, the mimic's normalization reference
  (`AMBUSH_CLIPS` in `src/sim/model/model_info.h`), has the chest's bounding box (to the int16 step). Everything else hides inside at rest: lower fangs and gums in the walls (slide up), upper fangs lying flat in the lid
  frame (fold down), tongue and a fleshy mouth floor under the gold heap (the heap sinks into the box). Rigid bones posed by deformation
  matrices (as in `bat.py`), feet on a `base` bone so the legs shear under the twisting box, per-frame floor fix. Clips: walk 32 (loops on the awake
  pose, the same as attack frame 0: four lid snaps, sways and twists), attack 22 (loops from the awake pose: gape, lunge
  0.17 m towards -Y, the tongue lashing 0.77 normalized units past the chest front, snap, shake), die 30 (from the awake pose: shudders, tongue limp, lid
  slams, the gold regrows under it, lid falls open; last frame = rest pose, swapped for the real chest), idle 42 (the reference: still chest,
  the lid dips 4.5 deg and the box swells 1.2% once per loop).
  Sounds: `tools/audio/mimic_sounds.py` (`media/sounds/monsters/mimic_{wake,att,die}.wav`).
  `-- --cursed` builds the cursed mimic (plan cursed-mimic, `mimic_cursed*.md3`, `mimic_cursed.png`): the same mesh, rig, attack, die
  and idle, a hop in place as its move clip (10), a leap (`_jump`, 10, once), the chest recoloured (near-black wood, purple for the lapis). Its left half is also `items/treasure_chest_cursed.png` (plan cursed-mimic-chest-look): the chest a dead cursed mimic leaves.
* `tools/blender/models/scorpion.py` - deathstalker (Leiurus quinquestriatus), built like `rat.py` (faces +Y, rotA 180):
  rigid parts per bone; carapace with median and lateral eyes and chelicerae, seven overlapping tergites on a `meso` flex bone, eight
  two-bone IK legs (alternating tetrapod gait L1 R2 L3 R4 / R1 L2 R3 L4 with planted feet, two strides per walk clip), pedipalps by
  two-bone IK towards a wrist target with a hinged movable finger, and the metasoma (five segments + telson) as an FK chain whose segment
  directions are absolute angles in the body's mid plane, blended between the curled rest pose, the strike and the limp pose (limp joints
  sag and are laid onto the floor, as in `rat.py`). Per-frame floor fix from a numpy copy of the skinning (tail excluded), plus a lift if the
  sting would dip below the floor. Clips: walk 24 (the reference, about 1.95 long x 0.93 high x 1.23 wide), attack 24 (loops from walk
  frame 0: claws grab and pinch, tail cocks, strikes over the head with the sting stabbing down between the claws 0.18 in front of the
  carapace, recoil; the build prints the sting tip per frame), die 30 (convulses, rolls onto its side belly up, legs curl in, tail limp on
  the floor). Bakes `scorpion.png` and `scorpion_giant.png` (black-brown, a carnelian sheen on the claws and the tail, the telson
  darker red) on the same UVs; `SCORPION_TEX=giant` shows the giant one in review renders. `--boss-texture` bakes only
  `scorpion_queen.png` (pale gold, lapis-blue joints, rims and claw tips, a gold sting), `SCORPION_TEX=queen`. Sounds: `tools/audio/scorpion_sounds.py` (`media/sounds/monsters/scorpion_{att,die}.wav`: claw clacks + tail hiss and whip,
  dry chitin rattle and scraping legs).
  Climb (`scorpion_climb.md3`, 24 frames, loops, back to the camera): body pitched 78 deg head up, belly at the ladder plane, tail
  curled up on the camera side; the tetrapods alternate as in the walk, one grips and pulls down a rung (linear in the frame) while
  the other swings up; the claws take turns pinching a rung above the head. One cycle per 2 rungs. Prints `climbRise` / `climbGrip`;
  `-- --export-climb` writes only it; `SCORPION_LADDER=1` adds a ladder stand-in.
* `tools/blender/models/egg_cluster.py` - the scorpion queen's egg cluster, a rooted "monster" (faces -Y, rotA 0; round): 19
  leathery eggs (cream-amber, a net of dark red veins) in three rings and a top pair, tilted outwards, glued with resin blobs on a
  low sand mound. Each egg is rigid on its own bone (pointing up from its centre); a resin blob is weighted half to each of its two
  eggs. Clips: move 24 (the reference, loops: the eggs swell out of step, two twitch; 0.50 high x 0.88 wide), attack 16 (loops: a
  heave runs down from the top, the root swells; up to 0.52 high), die 20 (once: the top eggs swell and burst first, every egg
  collapses into a flat husk on the mound), idle 40 (loops, dormant: one slow pulse up the mound). Every frame stays at or above the floor (printed per clip).
  Sounds: `tools/audio/egg_cluster_sounds.py` (`media/sounds/monsters/egg_cluster_{att,die}.wav`: squelches and a shell crack; bursts,
  splatter, drips).
* `tools/blender/models/lotus.py` - the blue lotus (Nymphaea caerulea), a floating monster (faces -Y, rotA 0; plan water-lotus). No
  rig: every frame is rebuilt from a few pose numbers (head position and pitch, jaw opening, fangs, stem base, leaf bob, wilt, sink)
  with the same topology and written straight to MD3 with `md3.py` (the UVs and the 512 texture from the rest mesh, move frame 0).
  Origin at the water surface (the engine floats it there, `Monster::floatLift`): three leaves (`decor.py`'s `pad`), a swan-neck stem,
  a head of green sepals, a collar of blue petals, a dark red maw ringed with gold stamens and two petal jaws hinged across the mouth
  with ivory fangs. Clips: move 24 (the reference: reared, swaying; 0.42 wide x 0.34 high, drawn at 0.7 of that, `KINDS` scale 12),
  attack 14 (draws back, lunges, snaps), die 28 (wilts, flops onto the leaf, sinks under the surface), idle 112 (`_idle`: the disguise,
  like `decor.py`'s `water_lotus`: the flower open on the water, a short stem, fangs drawn in; the leaves bob; once a loop the jaws
  twitch, the only tell), rise 10 (`_rise`: idle frame 0 to move frame 0). `-- --review DIR` renders workbench stills of a few frames.
  Sounds: `tools/audio/lotus_sounds.py` (`media/sounds/monsters/lotus_{wake,att,die}.wav`: water pouring off, rustle, hiss; swish and a
  wet snap; hiss, a slap on the water, bubbles).
* `tools/blender/models/camel_spider.py` - the camel spider (a solifuge, Galeodes arabs; plan camel-spider), faces +Y, rotA 180;
  `scorpion.py`'s rig without the tail and the climb: a domed head plate with the eye tubercle, a fat segmented abdomen on a flex
  bone, two huge pale-to-rust chelicerae (each a bone that saws forward and back, the lower finger on a hinge that gapes), eight
  thin hairy legs (femur, tibia, tarsus; two-bone IK, tetrapod gait) and two long pedipalps held forward with a pale sucker at the
  tip, so it looks ten-legged; cone bristles on the legs, palps and body, a speckle for the short hair. Clips: move 16 (the
  reference: two fast gait cycles, the palps tapping in turn; 1.64 long x 1.24 wide x 0.50 high, `KINDS` scale 28), attack 18
  (rears, palps up, jaws open, lunges and snaps), die 26 (flips onto its back, the legs curl), idle 24 (`_idle`: waits, palps
  tapping, jaws sawing; shown while it stands off the light). Every frame lifted so the lowest vertex touches the floor.
  Climb 16 (`_climb`, plan spider-climbers, after `scorpion.py`'s: head up, back to the camera, the tetrapods take turns
  on the rungs, the palps on a rung over the head; 2 rungs a cycle; climbRise 0.783, climbGrip 0.1866; `-- --export-climb`
  writes only it, `CAMEL_SPIDER_LADDER=1` adds a ladder stand-in). `camel_spider_tiny.png` (`--tiny-texture`): the tiny
  spider's darker, greyer tint on the same UVs.
  Sounds: `tools/audio/camel_spider_sounds.py` (`media/sounds/monsters/camel_spider_{att,die}.wav`: a stridulating rasp, two
  shear snaps; a rasping squeal, rattle, scrape).
* `tools/blender/models/baboon.py` - the hamadryas baboon of the Lake of Fire (plan baboon), faces +Y, rotA 180; built
  like `rat.py`: one loft from the rump into the head over hips, chest and head bones, two-bone IK legs (the arms as long as
  the legs), an FK tail (up from the rump, a kink, hanging in an arc). A silver mane loft over the shoulders, neck and crown
  (its belly side buried in the body) with flat locks on the hem and back edge, cheek tufts round a long pink-red muzzle,
  small close-set eyes under a brow, long upper fangs on a hinged jaw, a red rump pad. The hands can go to world points
  (rearing, raised hands, palms forward). The coal is a prop bone in the right hand, scaled down to nothing where it is not
  held. Clips: move 16 (the reference: two cycles of a quick trot, 0.8 reference sizes a second at 14 fps; 1.52 long with
  the tail (1.21 rump to nose) x 0.42 wide x 0.76 high), attack 18 (lunge, jaw wide on the fangs, snap), att_ranged 14 (scoops a coal, rears, holds it
  over the head and screeches, hurls it overarm: release frame 8 = 0.615, releaseY 1.371, releaseAhead 0.589 from
  `-- --measure`), die 28 (collapses onto its side), idle 32 (`_idle`: sits on its haunches, both hands raised to the sun),
  climb 16 (hand over hand, two rungs a cycle; climbRise / climbGrip printed for `KIND_SCALE`, 24: change it with the
  `KINDS` scale and `-- --export-climb`). One texture, `baboon.png`; `--boss` builds the baboon king reshaped, with its own files
  (`baboon_king*.md3`, `baboon_king.png`).
  Sounds: `tools/audio/baboon_sounds.py` (`media/sounds/monsters/baboon_{wake,att,att_ranged,die}.wav`: two wa-hoo barks;
  snarl, yelp, snap; a rising shriek, the throw's whoosh at the release; a scream breaking into grunts).
* `tools/blender/models/cobra.py` - desert cobra (Naja haje), faces +Y, rotA 180: one tube along 57 spine joints (a bone each,
  the vertices blend between the two joints round them; rest frames are plain translations), posed by heading, elevation and roll
  along the body integrated from the tail (the length never changes, as in `worm.py`), plus a hood amount that spreads the neck
  joints sideways and flattens them (bone scale). Rigid head with eyes and fangs, hinged lower jaw, forked tongue sliding out
  of the mouth. Every frame the base joint of the raised front stays at y 0.15 (blended towards the coil's centre in the idle),
  lifted so the lowest vertex touches the floor (numpy copy of the skinning). Clips: move 24 (the reference: waves run back along
  the body on the floor, the front 1.05 raised in a column, the head level, hood half open; about 0.96 high x 2.19 long x 0.55
  wide, halfX 0.27, halfZ 1.10), attack 22 (loops from move frame 0: rears back with the hood spread, strikes forward and down
  with the mouth wide open, the head about 0.5 high, snaps, recoils), die 30 (writhes, the front falls to its side and rolls
  belly up), idle 32 (`_idle`: coiled flat, the tail inside, the head resting on the outer coil, hood closed, breath swell and a
  tongue flick; 0.23 high), rise 24 (`_rise`, once: from idle frame 0 the body unwinds, the front rears up and the hood spreads; last
  frame = move frame 0), spit 18 (`_att_ranged`, the ranged clip, once: hood flared, the head draws back and jerks forward with the mouth open; the venom
  leaves at frame 7 (`SPIT_RELEASE`), the mouth then 0.84 high (0.87 of the move clip's height) and 1.20 forward of the reference
  centre; last frame = move frame 0). `-- --measure` prints every clip's frame 0 extents and the mouth per spit frame.
  Bakes `cobra.png` and `cobra_giant.png` (black-necked: near black, pale cream throat band, amber eyes) on the same UVs;
  `COBRA_TEX=giant` shows the giant one in review renders. `--boss-texture` bakes only `cobra_red.png` (red-black, gold-green
  scale edges, yellow eyes, a dark red hood with two pale eye-spot rings; palette keys `edge`, `hood`, `spot`), `COBRA_TEX=red`.
  Sounds: `tools/audio/cobra_sounds.py` (`media/sounds/monsters/cobra_{wake,att,att_ranged,die}.wav`: swelling hiss; hiss, swish and jaw
  snap; hiss and a wet 'pff'; gasping hiss, thud of the body, last slither).
* `tools/blender/models/plant.py` - static monster example: lathed jar, FK bone chains (stalk, vines) with per-bone Euler
  angles from pose parameters, hinged petals, poses eased off by bisection so nothing sinks through the floor.
* `tools/blender/models/decor.py` - static corridor props (web, pottery, rubble, sand drift, skeleton, brazier, lamp, scrolls), the
  wall torch, water plants and landing heaps, in tile units, lighting baked into the texture. None is in this game; its
  helpers (`box`, `prism`, `rod`, `rock`, `revolve`, `bake_lit`) are what the other scripts build with.
* `tools/blender/models/ladder.py` - ladder pieces for `Ladder` cells, same tile units and baked lighting as `decor.py`: two styles
  (`wood`: acacia poles with rope-lashed rungs; `vine`: two twisted lianas with thin vines as holds), each with three
  interchangeable middle pieces `a`/`b`/`c` plus `top` (wood: roped to a beam between the side walls; vine: roots creeping along
  under the ceiling) and `bottom` (on the floor). Rails sit at x = +-0.1, y = -0.04 and match at z = 0 / 1, so pieces stack in any
  order; holds every 1/12 tile (for the climbing animations to come). `-- --export` writes `media/models/ladders/ladder_<style>_<piece>.md3` +
  `media/textures/ladders/ladder_<style>_<piece>.png`; `--review out.png [--view z,scale]` renders both styles as stacked shafts.
  Placement: `scatterLadders` in `src/level/decor_scatter.cpp` (one style per shaft, no middle piece twice in a row, wooden pieces mirrored at random;
  lianas are never mirrored, their twist would kink at the seams). Tables: `LADDER_*` in `src/level/decor.h`.
* `tools/blender/models/mechanism.py` - level mechanics, same tile units and baked lighting as `decor.py`: `gate` (bronze portcullis across the corridor: plane y-z at x = 0, 0.21 thick, full tile depth and height,
  stone lintel and back stile, lock cartouche on the front face, gem medallion on both long sides, spiked feet; slides up into the
  ceiling as a whole), `lever_base` (wall plate at z 0.23..0.57 with slot, bearing boss and gem) + `lever_handle` (origin = pivot, points
  +Z; pivot at `LEVER_PIVOT` = (0, -0.05, 0.42) in the base frame, swung +-35 deg around the depth axis), `rock` (faceted sandstone
  boulder ~0.38 across) and `ceiling_crack` (loose stones sagging out of the ceiling at z = 1, dark gaps, sand trickle), `pressure_plate`
  (a dart trap's sandstone slab in the floor, a dark gap round it, a cobra carved on top; the engine sinks it while
  pressed), `dart_holes` (a panel of three bronze-rimmed holes in the back wall above the plate, at the darts' height).
  Gate, lever, crack, plate and holes use the decor frame (origin on the back wall, `drawDecorTile`'s transform); the rock is centred on its own
  vertical axis with the lowest point at z = 0 (draw from the tile centre).
  Gate and lever_base have one texture per lock colour on the same UVs (`red` carnelian, `blue` lapis, `green` turquoise,
  `gold` yellow amber; only gems and painted accents differ). `-- --export` writes `media/models/mechanisms/<model>.md3` +
  `media/textures/mechanisms/<model>[_<colour>].png`; `--review out.png` (textured with `--bake` or `--export`) renders colour line-ups
  (`out.png`, `out_small.png`) and two corridor shots from the game camera (`out_corridor{1,2}.png`); `--only gate`.
* `tools/blender/models/swords.py` - the other sixteen swords (plan sword-types), built and exported by `items.py`.
* `tools/blender/models/maces.py` - seven of the nine maces (plan mace-types; the club and the crude mace's stone head are `items.py`'s), built and exported by `items.py`.
* `tools/blender/models/axes.py` - the seventeen axes (plan axe-types; the bearded `axe` too, once built in `paper_doll.py`), built and exported by `items.py`.
* `tools/blender/models/staves.py` - the six staves (plan staff-types; the iron-shod `staff` too, once built in `paper_doll.py`), built and exported by `items.py`.
* `tools/blender/models/spears.py` - eight of the ten spears (plan spear-types; `spear` and `leitis_spear` are `items.py`'s), built and exported by `items.py`.
* `tools/blender/models/daggers.py` - six of the seven daggers (plan dagger-types; the bronze `dagger` is `items.py`'s), built and exported by `items.py`.
* `tools/blender/models/items.py` - the weapons (club, dagger, short sword (`sword`), mace, spear, self-bow (`bow`), composite bow, crossbows, javelin), the arrow in flight, the potion flask and bottle, the treasure chest and the sixteen amulets
  (`amulet_<type>`, one per `AmuletType`, all its tiers share it: a short cord loop with a gold bail and a pendant in
  the x-z plane facing -Y; strength a fang, armor a bronze scarab, health a carnelian ib heart, poison a gold
  scorpion, traps the eye of Horus, blunt the djed pillar, slash the tyet knot, pierce the shen ring, regeneration a
  faience lotus, venom Wadjet's uraeus (a rearing cobra, hood to the front), fire Ra's sun disc between cow horns; plus crushing, cleaving, piercing, shots and quick shots; their HUD icons in `tools/textures/hud_icons.py` match), real sizes in
  metres (the engine centres each and scales its largest dimension to 1, `Item::loadModel`). Weapons stand on +Z, grip at the
  bottom, flat faces in the x-z plane; the bow's back bulges to +x. The engine holds the weapon in the fist nearer the camera
  (`PlayerView::Fist`: a fist vertex found in the idle clip, followed through every clip), at `WeaponMotion::grip` of its length
  up from the lowest point, tilted and swung per its `WeaponDef` (`ITEMS` in `src/level/rules/items.cpp`).
  The bows (`bow`, `composite_bow`) are held upright by their grip and have `BOW_FRAMES` (8) frames, the draw: frame 0 at rest, then the string pulled back
  with an arrow on it (collapsed onto the nock in frame 0, so every frame has the same vertices); the engine picks the frame
  from the draw time (`Item::Draw(pose)`). Texture and UVs come from the fully drawn bow, the frames from shape keys
  (`bow_frames`). The missiles in flight are drawn in metres, not centred (`Dungeon::drawMissiles`): `arrow.md3` (tip at +Z),
  and the javelin model a second time (loaded uncentred for the flight).
  The chest faces -Y (drawn at rotA 0), lid open to +Y, a heap of gold inside for the tile's item to stand in.
  A potion vessel (`potion_flask`, `potion_bottle`) has no texture of its own: each potion bakes one on its UVs (`POTIONS`),
  so look-alikes differ by the liquid only. The flask is a model with its liquid and a glass shell
  (`potion_flask_glass`) on one origin.
  `-- --export` writes `media/models/items/<item>.md3` for every item in `ITEMS` (`{club,...,arrow,potion_flask,...,treasure_chest}`) + `media/textures/items/<same>.png` (a potion vessel: its potions' textures; a glass vessel also `<vessel>_glass.md3` / `.png`); `--review out.png`
  renders front and three-quarter line-ups (`out.png`, `out_34.png`); `--only club,bow`.
* `tools/textures/decals.py` - wall decal atlas `media/textures/decorations/decals.png` (RGBA, 4x4 cells of 256 px, loaded with mipmaps): cracks,
  vines, roots, seepage, hieroglyph panels, cartouche, eye of Horus, winged sun, papyrus, dry grass, creeper, moss. Cell order =
  `DECAL_DEFS` in `src/level/decor.h` (anchor: free / ceiling / floor, quad size). `python3 tools/textures/decals.py`.
  Placement: `scatterDecals` in `src/level/decor_scatter.cpp` (35% of cells with a visible back wall, one decal per cell).
* `tools/textures/surfaces.py` - cell surfaces in `media/textures/dungeon/` (RGB 512 px, mipmapped): 16 walls (painted plaster, worn,
  broken to stone; dressed stone, cracked, sand-drifted; rough rock, strata; sandstone, granite, basalt, wet stone and
  their variants), 7 floors, 9 ceilings, `rock.png` (solid cells, one image over 2x2 cells). Order = `*_STYLE_NAMES` in
  `src/level/decor.h`. Variants of a kind share their base and fade their own detail out at the edges, so they tile in any
  order. `python3 tools/textures/surfaces.py [out_dir] [--preview sheet.png]`. Placement: `scatterSurfaces` in `src/level/decor_scatter.cpp` (per row
  of open cells: rough rock, or dressed stone cut into painted / bare stretches; all rough in the cave tier, less and
  less deeper down, `ROUGH_PERCENT` / `PAINTED_PERCENT` in `decor.h`). In-game check:
  dungeon-crawl's `tests/scenarios/solved/surfaces.txt` (not ported).
* `tools/audio/weapon_sounds.py` - synthesizes `media/sounds/items/`: a swing and a hit per melee weapon (`<weapon>_swing`,
  `<weapon>_hit`, shared by the weapons alike: `axe_hit`, `mace_hit`), the bow's draw and
  release, a throw, the arrow in a body and in stone (`arrow_hit`, `arrow_wall`), a stone or stick on a body or off a wall
  (`stone_hit`, `stone_wall`). Wired in `ITEMS` (`src/level/rules/items.cpp`) and `MISSILE_RULES`
  (`src/sim/dungeon/dungeon_rules.h`); a melee hit sound plays only when the swing hits a monster.
* `tools/audio/jump_sound.py` - synthesizes `media/sounds/characters/party/party_jump.wav` (boot scuff, effort "hup", cloth whoosh; 16-bit PCM).
* `tools/audio/amulet_sound.py` - synthesizes `media/sounds/items/amulet.wav` (an amulet put on or taken off: cord rustle, beads and the pendant clinking).

## Frame counts and sizes
* Frame counts per file (worm 32/32/40 + rise 20 + idle 40, plant 32/26/36 + idle 40, rat 24/24/30 + jump 10 + climb 16 + idle 32, bat 12/12/24 + idle 24, mimic 32/22/30 + idle 42, cursed mimic 10/22/30 + idle 42 + jump 10, scorpion 24/24/30 + climb 24 + idle 40, egg cluster 24/16/20 + idle 40).
* Sizes: worm 6.4k tris ~1.7-2.1 MB/file, plant 10.9k tris ~2.5-3.3 MB/file, rat 5.8k tris ~1.1-1.4 MB/file (jump 0.5 MB), bat 6.2k tris ~0.64-1.17 MB/file, mimic 12.2k tris ~2.3-4.2 MB/file, scorpion 10.5k tris ~2.1-2.5 MB/file; items 1.2-4.5k tris 32-143 KB (arrow 0.6k tris 16 KB, bow 2.3k tris 8 frames 170 KB), ladder pieces 5-9.4k tris 156-294 KB; props 1.5-2.5k tris 37-89 KB; 226 model files in total (all models, also the newer ones).

## Status
Paths relative to `media/models/` and `media/textures/`. UI screens are in `media/textures/ui/`, dungeon wall textures in `media/textures/dungeon/`, `plasma.png` in `media/textures/effects/`.
The table covers the original remodel only; newer models are in the [modeling.md](modeling.md#model-scripts) table.

| Model | Files | Texture | Status |
|---|---|---|---|
| Worm (monster) | `monsters/worm{,_att,_die,_rise,_idle}.md3` | `monsters/worm.png`, `monsters/worm_ringed.png` | remodelled (man-eating worm; the ringed worm uses the same files with its own texture) |
| Rat, giant rat (monsters) | `monsters/rat.glb` (plan skeletal-models; was `monsters/rat{,_att,_die,_jump,_climb,_idle}.md3`) | `monsters/rat.png`, `monsters/rat_giant.png` | new (tomb rat; the giant rat uses the same files with its own texture) |
| Bat, giant bat, vampire bat (monsters) | `monsters/bat{,_att,_die,_idle}.md3` | `monsters/bat.png`, `monsters/bat_giant.png`, `monsters/bat_vampire.png` | new (tomb bat; the giant bat and the vampire bat boss use the same files with their own textures) |
| Mimic, cursed mimic (monsters) | `monsters/mimic{,_att,_die,_idle}.md3`, `monsters/mimic_cursed{,_att,_die,_idle,_jump}.md3` | `monsters/mimic.png`, `monsters/mimic_cursed.png` | new (treasure chest with fangs and tongue; idle = the chest item; the cursed one dark, hops) |
| Baboon (monster) | `monsters/baboon{,_att,_att_ranged,_die,_idle,_climb}.md3` | `monsters/baboon.png` | new (hamadryas baboon; throws a burning coal; idle = sitting, greeting the sun) |
| Scorpion (monster) | `monsters/scorpion{,_att,_die,_climb,_idle}.md3` | `monsters/scorpion.png` | new (deathstalker; the sting is the hit) |
| Plant (monster) | `monsters/plant{,_att,_die,_idle}.md3` | `monsters/plant.png` | remodelled (a tomb lotus in a painted jar; since plan monster-spells a red bloom among brambles on a peat hummock; walk file = the awake loop, idle = dormant) |
| Ladders (2 styles x 5 pieces) | `ladders/ladder_<style>_<piece>.md3` | `ladders/ladder_<style>_<piece>.png` | new (static, `ladder.py`) |
| Items: the 13 weapons, arrow, chest | `items/club.md3`, ..., `items/treasure_chest.md3` | `items/club.png`, ..., `items/treasure_chest.png` | remodelled (static, `items.py`; the bow has 8 draw frames) |
| Potions (6 vessels, 11 potions) | `items/potion_<model>.md3` | `items/potion_<kind>.png` | new (static, `items.py`; a texture per potion, potion textures) |
| Amulets (16 types) | `items/amulet_<type>.md3` | `items/amulet_<type>.png` | new (static, `items.py`) |
| Corridor decorations (15 props) | `decorations/decor_<name>.md3` | `decorations/decor_<name>.png` | new (static, `decor.py`) |
| Water props (4) | `decorations/decor_water_<name>.md3` | `decorations/decor_water_<name>.png` | new (static, `decor.py`; half water only, swayed / bobbed by the engine) |
| Wall torch | `decorations/decor_torch.md3` | `decorations/decor_torch.png` | new (static, `decor.py`); flame = `Fire::TORCH` particles |
| Key gate (4 lock colours) | `mechanisms/gate.md3` | `mechanisms/gate_<colour>.png` | new (static, `mechanism.py`) |
| Wall lever (4 lock colours) | `mechanisms/lever_base.md3`, `mechanisms/lever_handle.md3` | `mechanisms/lever_base_<colour>.png`, `mechanisms/lever_handle.png` | new (static, `mechanism.py`) |
| Falling rock, ceiling crack | `mechanisms/rock.md3`, `mechanisms/ceiling_crack.md3` | `mechanisms/rock.png`, `mechanisms/ceiling_crack.png` | new (static, `mechanism.py`) |
| Dart trap plate, dart holes | `mechanisms/pressure_plate.md3`, `mechanisms/dart_holes.md3` | `mechanisms/pressure_plate.png`, `mechanisms/dart_holes.png` | new (static, `mechanism.py`; the darts are the arrow model) |
| Wall decals (16) | - | `decorations/decals.png` | new (generated, `tools/textures/decals.py`) |
| Walls, floors, ceilings, rock (33) | - | `dungeon/<style>.png` | new (generated, `tools/textures/surfaces.py`) |
