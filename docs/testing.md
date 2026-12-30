# Tests

Unit tests of the library code, scenario scripts that drive the running game (plan scenario-runner), and headless
shots. `make test` runs the unit tests, then the scenarios.

## Unit tests

[doctest](https://github.com/doctest/doctest) (one header, `external/doctest/doctest.h`). `tests/unit/*_test.cpp`
link `build/librender.a`, `build/libmodel.a` and `build/libbase.a` only: no window, no GL context (`gl_core_test.cpp`
checks `Mat4`, `MatrixStack`, `Batch` and the wide lines on the CPU). Besides them the audio mixer
(`src/audio/mixer.cpp`, SDL3) for `mixer_test.cpp`, on SDL's dummy driver (silent). `make unit` builds `bin/unit` and
runs it in parallel shards (`tools/unit_shards.sh`: one seeded random order cut into windows, each shard through the
load gate; a failed shard's output in full, then one summary line). Every test case runs once, in one shard, in its own
process with other cases: a test must not depend on another one's state or order, and a file it writes needs its own
path. `make unit-serial` runs `bin/unit` in one process; `bin/unit -tc="*clip*"` runs the matching test cases. A new
file in `tests/unit/` is picked up by the makefile.

Test the rules there first: a rule (combat, skills, the party, the maps) lives in a GL-free library so a unit test
reaches it. A scenario is for what needs the game running (drawing, timing, input).

## Map check

`bin/mapcheck [-v] MAPDIR...` (plan map-check, [design/maps.md](design/maps.md#check-details)): every map playable, the body moved by
the movement itself. `make check` runs it on `content/maps/`: no error and no warning on a shipped map. The broken maps
in `tests/maps/` are `tests/unit/map_check_test.cpp`'s (a one-way drop, a door behind its own switch, links without a
way back, an arrival in a crawlspace); `bin/mapcheck tests/maps/*` shows their errors. `tests/maps/bog-pool` is not
broken: the small map of the scenario `bog-dead`.

## Headless shots

`make shot` runs `bin/game --shot tests/out/shot.png` under `xvfb-run` (a few frames, then the last one to the PNG,
then exit); `make shot OUT=path.png` writes elsewhere. Read the PNG to see the change. A map from above: `python3 tools/map/render.py content/maps/NAME` writes
`tmp/map-NAME.png`. `bin/model-viewer ... --shot DIR`
does the same for one model's frames ([modeling.md](modeling.md#tools)).

## Play by hand

`./Play` or `bin/game` from the repo root: the main menu (plan main-menu), its New game the party creation screen (plan
party-create; Accept or Enter starts with the party made), then the first region, Pagirys (`content/maps/regions/pagirys`, plan village-map). Any flag below but `--size`, `--ui-skin`,
`--no-sound`, `--fps` and `--frames` skips the menu and the screen (the default party), as `--quick` does; `--create` shows the screen and `--menu` the menu
even so (with `--shot`: a shot of it). `--map DIR` another region,
`--at X Z`, `--yaw DEG` and `--pitch DEG` a place in it, `--entrance ID` indoors an entrance,
`--time HH:MM` the clock's start, `--weather SKY` the sky all day (clear, few, cloudy, overcast, rain, snow; mist: clear, its morning misty by the hour),
`--party-dump` prints the default party and exits (also with `--shot`), `--use` uses the door in reach or takes a dialog's
first option after the first frame (with `--shot --frames 6`: the building screen, the map behind a door, the
neighbour after the travel prompt), `--no-sound` silent (`--shot` is too). Keys: W S or up and
down walk, left and right turn, A D strafe, Shift runs, X jumps, Space uses a door (or loots a corpse), Q attacks, a click on a monster attacks it (an animal's says it can't talk), both shoot straight on with a bow and nothing there (plan free-shot), K and F6
kill the nearest monster and respawn the map's (debug; F6 since plan exploration-split, F5 and F9 kept for quick save
and load; the keys' table: `src/game/key_actions.h`, debug keys behind `DEBUG_KEYS`), Page Up and Page
Down look, End looks ahead, Tab switches free look and the fixed camera (the right mouse button held shows the info box), 1 to 4
select a character (or a click on its portrait), a click on the selected one's portrait or I opens its screen (drag items
in its grid, onto its doll, onto a portrait; a portrait shows that character), C opens the spellbook (or its button),
Escape closes them, else opens the main menu over the paused game; F5 and F9 quick save and load; F3 (or `--fps`) the FPS overlay, `--bench SCRIPT` a benchmark ([development.md](development.md#performance)). `--character N` starts on character N's screen (1 to 4), `--points N AMOUNT` gives character N skill points (plan character-skills-page), `--skill N SKILL RANK` gives
character N a skill at a rank for a play-test (`--skill 1 heavy_armour expert`). `--without ITEM` takes an item from the party (a locked door without its key: `--without crypt_key`); with `--use`, a switch or a mover's face in reach is used too (`--frames 120` to see it move). Portraits (plan portraits): H hurts the
selected character by 3 (a debug key until combat), `--hurt N HP` hurts character N after the first frame (`--shot
--frames 3`: its hurt face), `--condition N CONDITION` sets a condition (`--condition 2 poisoned`).
`--play SCRIPT` starts as a script's setup says ([Play scripts](#play-scripts)); its setup wins over the same
flags (`--skill` adds to it, `--shot` works).

## Scenario tests

`make check` runs no scenario; a push does, all of the kept ones ([version-control.md](version-control.md#before-a-push)).

A script drives the game a frame at a time on the virtual clock (`GameClock`: 16 ms of game time a frame, frames back
to back, so a run is the same every time), takes shots and checks values (`expect`), then the game exits with its
result. Dungeon-crawl's runner, with this game's commands (plan scenario-runner; `src/core/scenario_script.h` parses,
`src/game/scenario.h` runs).

```
make test                                     # the unit tests, then every tests/scenarios/*.txt
make test SCENARIO=tests/scenarios/smoke.txt  # one script (or several, space-separated)
tools/run_scenarios.sh tests/scenarios/x.txt  # the scenarios only
xvfb-run -a timeout -k 5 60 bin/game tests/scenarios/smoke.txt   # one, by hand
bin/game --play tests/play/<slug>.txt         # its setup, then you play (sound on, real clock)
```

`tools/run_scenarios.sh` runs them in parallel through the load gate (`tools/load_gate.sh`, as the build), each under
its own `xvfb-run`, niced, with one llvmpipe thread; `HEADLESS=0` runs real windows one at a time, `SCENARIO_TIMEOUT`
(seconds, default 120) kills a stuck one. One that timed out runs again at the end, alone, with the same limit
(`== PATH (again, alone)`), and that result counts; one with a failed command never does. It prints `== PATH` per script, the game's lines (`PASS n/m`, or `FAIL n/m`
and a `FAIL line N: ...` per failure, `   exit N` when not 0), then the five slowest and `== k/n scenarios passed`; it fails when one did.
A named script that does not exist is an error (exit 2, nothing run): give the path, not the bare name.
Exit codes: 0 passed, 1 failed (an `expect`, a blocked `walk` or `go`, the game ended early, a setup error such as an unknown
item), 2 a bad script (every bad line printed with its number, nothing run).

Output: `tests/out/<name>/` (not tracked), `<name>` the script's file name without `.txt`: `result.txt` (a line per
command: `tick 00052 L9 walk forward 3 -> OK (47 ticks, 3.01 m, x=... y=... z=... yaw=... screen=... map=...)`, the
last line `PASS n/m`) and the shots (`NAME.png`).

In a run the user's own keys and mouse are ignored, the game is silent and starts in the game with the default party
(unless `party create`). `tests/scenarios/` holds the kept scenarios; `tests/scenarios/solved/` the parked ones of
solved plans that need a shot ([plans.md](plans.md#solved)): `make test` skips them, `make test SCENARIO=...` runs one.

### Release run

`tools/release_scenarios.sh [scenario.txt ...]` (plan solved-scenarios) builds, then runs every
`tests/scenarios/solved/*.txt` (or the ones named) with `SCENARIO_TIMEOUT=300`, and ends with each failed script and its
first `FAIL` line. It is run before the first tag of every ten minor versions (0.70.0, 0.80.0, ...; 0.71.0 when 0.70.0 was never tagged) and
of a new PROUD, not at the other tags and not at a push (plan release-run-speed): `tools/plan.py solve` prints it beside
the tag command when it is due. About 23 minutes for 351 scripts, twice that on a busy machine, so as a job:

```
tools/job.sh start solved -- tools/release_scenarios.sh
tools/job.sh wait solved 3600  # with run_in_background
```

A solved scenario stays green, or is deleted when its checks are unit tests. Write it to last: pick tiles by name
(`tile NAME`, [Tiles](#tiles)) and set the purse (`gold N`) rather than rely on a new party's.

| Scenario | Guards |
|---|---|
| `smoke` | the test region loads and draws, the party walks and turns, a key opens a screen |
| `go`, `go-chest` | `go`: round a house to its door, to a villager on his walk, to a point; through the bat cave to its chest and out by its exit (plan scenario-goto) |
| `monthly-bounties`, `monthly-bounties-paid` | the elder's bounty offered, taken, in the log; met, "Bounty" in its info box, killed, paid once, the sum on the Awards page (plan monthly-bounties) |
| `map-stages` | a region's plots, one in each state; the scaffold is a building after a rest, its door opens (plan map-stages) |
| `magic-normal-spells` | Eglė's quick spell Fire Bolt at the rushing rats (mana spent, the bolt burns one); Bruno's book and Bless |
| `magic-expert` | an expert's Thunderbolt at the rats, the expert spells in the spellbook, expert books and stones in the grid (plan magic-expert) |
| `alchemy-grey` | a master brews the grey potion and its two, drinks both; health and mana come back over a rest, a save between (plan alchemy-grey) |
| `water-walk` | Out over Belozersk's white lake under Water Walk, saved and loaded there; its end puts the party back on the shore (plan water-walk) |
| `magic-expert-effects` | Bursting Flame, Circle of Flames and Icy Breath at the rats, the fire page (plan magic-expert-effects) |
| `magic-master`, `-unseen`, `-home` | Falling Fire, Burning Cloak and Crushing Air at the wolves; Unseen up to the old bear, an arrow ends it; Way Home out of the fire proving grounds with a cook, a follower and a quest, and on (plan magic-master) |
| `magic-master-self` | Call Back raises the dead fighter, Ward of the Flesh, Great Dread turns the wolves (plan magic-master-self) |
| `magic-master-teachers`, `-christian`, `-none`, `-other`, `-books` | Tarvydas makes a pagan party's Eglė a master of fire, she reads Sea of Flames; Father Gerold a Christian Bruno of spirit and mind; the refusals with no path and on the other one; a pagan party buys a master's book at Wendel's (plan magic-master-teachers) |
| `monster-conditions` | the old bear stunned, frightened off and back, calmed home, killed (plan monster-conditions) |
| `spell-scrolls` | Darius, no magic: a Fire Bolt scroll refused (no letters), a rune stick aimed, dropped with Escape, aimed again and cast with Q (plan spell-scrolls) |
| `training-hall` | Gedgaudas trains the selected character's next level for gold, up to 10; refuses without the experience (plan training-hall) |
| `training-tent`, `-elder` | from the hill fort's gate to Gedgaudas' tent and in, two levels trained; the elder's house has Vaidotas alone, who says where he is (plan training-tent) |
| `archer-practice` | the hill fort's archer shoots at his target, the arrows stick in it (plan archer-practice) |
| `animals-fight-back` | a cow in Pagirys' pen struck lightly butts the party, below half its health it runs (plan animals-fight-back) |
| `bull` | the bull of test-animals beside the party: calm, a click refused; struck, he butts (plan bull) |
| `nykstukai` | the three nykštukai of the test region come at the party of level 10 and fight; killed, they leave corpses, experience and gold (plan nykstukai) |
| `bandits-thieves` | the bandits of test-outlaws shout, come and strike, the archer shoots from afar; killed, they leave gold and have taken none (plan bandits-thieves) |
| `vilkakalnis-region`, `-climb`, `-hoard`, `-camp`, `-locked`, `-village-fight`, `-fort-fight` | from Pagirys to Vilkakalnis and back, 5 days; the way from the village up to the fort's gate walked; the hoard and its scroll; the camp's buckle; no road before the steward has his tent; a party of level 9 drives off two diggers of the village, kills the headman and his fighter in the hall (plan vilkakalnis-region) |
| `fort-steward`, `-joins`, `-road`, `-land`, `-rest` | the steward in the duke's hall and the tent at Saulius'; the tent shown, he joins; the road refused without the tent, then taken; the way up asked for on arrival, paid, the tent put up by the old fire pit, the village's quest, the steward inside the tent; a rest by the tent with enemies near (plan fort-steward) |
| `vilkakalnis-mine`, `-gate`, `-steward` | the plank door in the hill's foot, in and out; the emptied mine from its mouth by the clues, the hoard and the crater to the shut gate; the steward in his tent pays for the mine and takes the four clues (plan vilkakalnis-mine) |
| `bandit-camp`, `-cave`, `-brooch` | the camp's watchman and the plank door, in and out; the emptied cave: the stores' chest, the leader's trapped one, the brooch; Butvilė asks for it and pays (plan bandit-camp) |
| `bandit-lair`, `-short`, `-home`, `-door`, `-cell` | the go-between takes the sealed chest and 2000 gold, Jogailė follows; with 1999 he waits; she comes home, the chest is paid out; the plank door in and out, the go-between attacked turns nobody else; the emptied lair's rooms, she is freed from the cell (plan bandit-lair) |
| `fort-church`, `-mason`, `-master`, `-site`, `-stands`, `-cleric` | Dietmar's 1000 gold, the plain carpenter joins in Kernavė; Eckart hired in his cottage, empty then; the master for the party's own 1000; on the knoll the work begun, the scaffold; the church after the last night, its inside; Bruno made a Cleric (plan fort-church) |
| `fort-buildings`, `-cook`, `-dwelling`, `-village`, `-pull` | the steward's page: the tavern and the dwelling ordered, the tent beside its plot; Mingailė won for 500 gold; the dwelling: taxes, the storage chest, a night; a whole fort with its keepers and guards; a smithy pulled down (plan fort-buildings) |
| `forest-wildlife` | the herd at Pagirys' forest edge: the stag shot at comes with its antlers, the hinds run (plan forest-wildlife) |
| `wolves-hunt-deer` | Pagirys' north-eastern pack runs at the deer while the party looks on, the hunt ends, the party is left alone (plan wolves-hunt-deer) |
| `monsters-fight-monsters` | wolves and rats on test-foes fight each other, the party is left alone (plan monsters-fight-monsters) |
| `village-guards` | a guard of Laumkiemis shot at: he shoots back, then comes nearer (plan village-guards) |
| `region-monster-reset` | Pagirys two years after the first visit: a plant picked and animals killed are back after the way to Kernavė and back (plan region-monster-reset) |
| `coach` | the coach from Laumkiemis' stable to Kernavė's: 30 gold, a day, no food; the next day's to Medvėgalis refused to a short purse (plan coach) |
| `coach-medvegalis` | Kernavė's two rides: to Medvėgalis 2 days for 40 gold, and back (plan coach-medvegalis) |
| `coach-schedules` | Kernavė's one tile of the day: Ritterburg, after a night's rest Medvėgalis, and the ride there (plan coach-schedules) |
| `kernave-north-wall` | Kernavė's north gate: its guard answers (plan kernave-north-wall) |
| `medvegalis-fort-life` | Medvėgalis' bailey: out of its new gate, up the ledge road and back; a warrior talks, one shot at: they all turn (plan medvegalis-fort-life) |
| `order-town`, `-coach`, `-gate` | Ritterburg: Kernavė's north road and the travel prompt (7 days), the arrival and back; the coach there and back; the main street (plan order-town) |
| `ritterburg-quarters` | a merchant's house on Ritterburg's square answers the knock (plan ritterburg-quarters) |
| `laumkiemis-yard`, `-elder` | Laumkiemis: the herb woman's quest given and paid; up the road from the start and in at the elder's, the granary quest taken (plan laumkiemis-yard) |
| `promotion-quests-fighter`, `-hunter`, `-sorcerer`, `-herbalist`, `-bell`, `-bear` | Sieghard makes a Champion, Tikhon two Trackers; Girstautas in Kernavė's temple takes the Proof of fire for a quarter, "(1 of 4)" in the log; Milda takes two lots at once; the broken bell picked up into a pack; the old bear comes, strikes and dies (plan promotion-quests) |
| `alchemy-master`, `alchemy-master-promotion` | a master brews the Potion of the falcon and the Tempering oil, hardens a sword once, not twice; saved and loaded; Milda's four lots make the Herbalist an Alchemist |
| `order-shops` | Ritterburg's armoury: the crossbow lesson tile and a crossbow bought (plan order-shops) |
| `mail-armour-item` | a mail hauberk refused without the skill, then worn; Kuzma's Medium armour lesson tile (plan mail-armour-item) |
| `light-path-resistances` | a Paladin's Stats page with Mind, Spirit and Dark, a Vaidila's without, the same after a load (plan light-path-resistances) |
| `coach-schedules-none` | Laumkiemis' stable on a day with no coach: no tile, "No coach leaves today." (plan coach-schedules) |
| `bog-cave` | through the door in the bog's hummock into the bog cave and out again (plan bog-cave) |
| `dukes-errand`, `-lord`, `-deed` | the duke's one tile gives three letters and 300 gold, kept by a save; Konrad takes his letter and answers; the three answers for the deed (plan dukes-errand) |
| `errand-gifts`, `-fire` | Skirmantas keeps his answer back and gives his pot, kept by a save; Vaidotas fills it with embers (plan errand-gifts) |
| `fire-proving-grounds`, `-bowls`, `-save`, `-door` | Eglė's Fire Bolt burns the dry roots and the party walks through; three characters light the three bowls, the stone door rises; saved and loaded meanwhile, it opens all the same; in from Pagirys and out (plan fire-proving-grounds) |
| `dungeon-chests` | the bat cave's chest opened: gold and an item taken, its lid up, the same after a load (plan dungeon-chests) |
| `chest-screen`, `-save`, `-drag` | the leader's chest: its inside, the gold, one item, Exit, only the rest there again, Space; left things saved and loaded; dragged onto a portrait, moved, a full pack, one let go of on Escape (plan chest-screen) |
| `traps-secret-doors`, `-blind`, `-plate`, `-hollow`, `-cell` | a chest's needle disarmed, and not told of without the skills; a floor plate walked round and stepped on; two secret doors, perceived and not; saved and loaded (plan traps-secret-doors) |
| `creatures-fences` | a horse in Kernavė's paddock hit, chased to the fence and pressed there stays inside (plan creatures-fences) |
| `wolves` | by Kernavė's north forest one wolf sees the party, the whole pack comes and bites, then dies (plan wolves) |
| `monster-spells` | the bog ghost's spell in the info box, its breath flying and landing; saved and loaded (plan monster-spells) |
| `monster-loot` | the bog's dead killed and looted: gold and items (plan monster-loot) |
| `leitis-guards`, `leitis-guards-talk`, `leitis-guards-fight` | the Leitis at the duke's castle gate; one talks; one shot at comes with his spear (plan leitis-guards) |
| `crossbow-skill`, `crossbow-skill-create` | a Warden with a crossbow on the doll, crossbow +5 on the Skills page, a shot; the creation's picks (plan crossbow-skill) |
| `fort-guards`, `fort-guards-talk` | the hill fort's tent, target and archer; he talks (plan fort-guards) |
| `party-conditions` | Žieda cures the party for 30 gold (plan party-conditions) |
| `church-temple` | Kernavė's temple heals the party (one dead) and takes a donation, 50 gold each (plan church-temple) |
| `pagan-chief`, `-talk`, `-foreign`, `-grove`, `-rasa`, `-sanctuary` | Medvėgalis' chief in his hall, understood with Baltic only; the grove, its fire keeper and the krivis (plan pagan-chief) |
| `slavic-shops`, `-tavern`, `-smith`, `-church` | Belozersk's stores (a fox fur sold to the party, a sale), food and a bed, the forge, the church heals and takes a donation (plan slavic-shops) |
| `slavic-kremlin`, `-corner`, `-yard`, `-walk`, `-door`, `-bank` | the kremlin on its test map: from the road, a corner, the yard; through the gate, up to the terem's door; the bank keeps the party out (plan slavic-kremlin) |
| `reputation`, `-hated`, `-grove` | a villager attacked: Unfriendly, on the Stats page; Kernavė's people attack a party the duke hates; a sacred grove named on entering (plan reputation) |
| `tavern-food-days` | Rimgailė fills the food up to 7 days for the missing days; greyed when full; after a rest the eaten day alone (plan tavern-food-days) |
| `coach-walk` | on foot to Kernavė short of food: 5 days and 5 food, the food gone, the party weak (plan coach) |
| `free-look-screen-turn` | free look: the mouse leaves the view alone under the inventory and the spellbook; Tab with the book open keeps the pointer (plan free-look-screen-turn) |
| `free-look-load-pointer` | a save made in free look loaded from the fixed camera captures the mouse, and the other way lets it go (plan free-look-load-pointer) |
| `house-text-overflow` | Anselm's long greeting stays in its field; the wheel over it scrolls, clamped, over the tiles pages them, a topic starts at the top (plan house-text-overflow) |
| `fall-damage`, `-down`, `-load` | off the 8 m edge of test-fall: everyone hurt, nobody with Feather Fall; the whole party down and woken; saves on a slope and in the air (plan fall-damage) |
| `lesson-prices`, `-hated`, `-no-balt`, `-no-balt-bog` | a skill for 450 with Merchant 6, 500 without, a membership for 60; in Kernavė, Hated, a grandmaster pays 275 and another 1650; a party without a Balt finds Baltic's 300 gold in the bat cave and the bog (plan lesson-prices) |
| `repair-identify-in-use` | in the bog cave Rūta names three rings of new kinds, Darius mends his broken sword, one ring worn, saved and loaded (plan repair-identify-in-use) |
| `sword-types` | the seventeen swords in the packs, a two-handed one takes the sword and the shield off, the smith's shelf (plan sword-types) |

### Play scripts

`tests/play/<slug>.txt`: a plan's play-test start, for `bin/game --play` (its setup commands only: the map, the place,
the party, items and skills; the first run command and all after it are left out, and you play). `tools/plan.py
playtest` gives the user that command; `plan.py done-check` (and `move ... implemented`) runs each of the plan's play
scripts as a scenario first, silently, with `wait 5` after it: a setup that fails (an unknown map, item or skill, an
`at` outside the region) fails the check. `plan.py solve` removes them.

### Commands

One command per line, `#` starts a comment. The setup commands come first: they start the game where the script wants
it (as the command line's flags: `map` as `--map`, `at` as `--at`, ...). A setup-only command after the first run
command is an error. Points on the window (`click`, `drag`) are percent of its width and height, `0 0` its top left. A
key is SDL's name of it (`W`, `Escape`, `Return`, `Tab`, `1`, `Left`, `F`): an unknown one is a bad script.

| Command | Meaning |
|---|---|
| `map NAME\|DIR` | Setup. The map: a folder under `content/maps/` by name, or a path. Default the game's, `pagirys`. |
| `at X Z` | Setup. Where to stand, metres from the north-west corner (as `--at`). |
| `entrance ID` | Setup. Indoors: stand at this entrance. |
| `party default\|create\|menu` | Setup. The default party (the default in a script) or the creation screen first (`screen` is `create` there; `key Return` accepts); `menu`: the main menu first (`screen` is `title`; `key Return` takes New game, plan main-menu). |
| `give N ITEM` | Setup. An item into character N's grid at its first free cell, written as `party_default.tsv`'s items (`ring_gem+of_might=3`; a trailing `!` broken, plan repair-skill: `sword!`). An unknown item or no room: exit 1. |
| `without ITEM` | Setup. As `--without`: every one of the item leaves the party (plan kernave-duke; `without invitation_letter`: no duke's letter). An unknown item: exit 1. |
| `wear N ITEM` | Setup. An item onto character N's paper doll by the equip rule (after the `skill` lines; a ring to the first free ring). Refused (no skill, the slot taken): exit 1. |
| `skill N SKILL RANK [LEVEL]` | Setup. As `--skill`: character N gets SKILL at RANK (`skill 1 heavy_armour expert`), at LEVEL when given (else the rank's; `skill 2 alchemy normal 3`). |
| `condition N CONDITION` | Setup. As `--condition`: character N gets a condition (`condition 2 poisoned`). |
| `spell N SPELL` | Setup. Character N knows SPELL (`spells.tsv`'s id; plan magic-normal-spells; `spell 4 fire_bolt`), whatever its skills. |
| `quick N SPELL` | Setup. As `spell`, and SPELL is character N's quick spell: `key Z` casts it (`quick 4 fire_bolt`). |
| `points N AMOUNT` | Setup. As `--points`: character N has AMOUNT skill points to spend on the Skills page (`points 1 10`). |
| `class N CLASS [LEVEL]` | Setup. Character N is of class row CLASS (`classes.tsv`) at that level, health and mana full (plan tier3-perks; `class 1 fighter_light 10`). |
| `xp N AMOUNT` | Setup. Character N has AMOUNT experience (plan training-hall; `xp 1 3000`: enough for level 3). |
| `award N ID` | Setup. Grants award ID (`awards.tsv`) to character N, a knowledge too (plan awards-page; `award 1 quest_bat_cave`). |
| `know ID` | Setup. Every member knows ID (`knowledge.tsv`; plan knowledge; `know cartography`); one member: `award N ID`. |
| `forget ID` | Setup. No member knows ID (`knowledge.tsv`; plan foraging-knowledge; `forget foraging`: a party without a herbalist's). |
| `reputation FACTION N` | Setup. The party's reputation with the faction (`factions.tsv`), below 0 too (plan reputation; `reputation duke -30`: Hated). |
| `path christian\|pagan` | Setup. The party has chosen its path, as by the oath: the reputations with the Order and the Balts move too (plan path-choice; a `reputation` line after it wins). |
| `quest ID [met\|done]` | Setup. The party has quest ID (`quests.tsv`) given, its goal not met (plan village-quests; `quest bat_cave`); with `met`, a kill goal met, the reward to fetch (plan promotion-quests); with `done`, done, without its rewards (plan travel-locks). |
| `gold N` | Setup. The party's purse holds N gold (plan knowledge; `gold 600`). |
| `food N` | Setup. The party's food in days (plan food-as-days; `food 2`: too little for a rest indoors). A new party has 5. |
| `health N AMOUNT` | Setup. Character N starts with that health (plan hirelings; `health 2 5`: hurt). |
| `mana N AMOUNT` | Setup. The same for mana (plan alchemy-grey; `mana 2 0`: spent). |
| `hire NPC` | Setup. The person (npcs.tsv, a talk file with a `hire` line) is hired from the start, for no fee (plan hirelings; `hire mingaile`). |
| `follow NPC` | Setup. The person follows the party (a quest follower; plan hirelings). |
| `visited MAP [DAYS]` | Setup. The party has been to the region (its folder's name; plan magic-master): Way Home offers its town. Nothing of it is seen on the map. DAYS: first that many days ago, 0 without (plan region-monster-reset; `day 730` and `visited pagirys 729`: its monsters are back at the next arrival from tomorrow on). |
| `keeper NPC` | Setup. The person (npcs.tsv, a talk topic with `keeps`) is won for their building of the fort, for nothing (plan fort-buildings; `keeper mingaile`). |
| `plot ID BUILDING built\|burnt\|DAYS` | Setup. The building (plot_buildings.tsv) stands on the start map's plot, lies burnt there, or is ready in DAYS days (plan map-stages). |
| `cleared KEY` | Setup. The start map's monsters whose key begins with KEY (`id` in region.map or indoor.map) are dead and looted, without experience (plan fort-steward; `cleared fort_gate`). |
| `bounty MONSTER X Z [killed]` | Setup. The start map's bounty of this month (plan monthly-bounties) is taken today, its monster standing at the point; `killed`: dead, its gold to be fetched (`bounty wolf 230 290`). |
| `date DAY MONTH YEAR` | Setup. The clock's date (plan calendar; `date 14 9 1251`), its hour kept. Without it day 1, 25 May 1250. |
| `day N` | Setup. The clock's day, 1 a new game's first (plan weekdays; `day 3`), its hour kept: the date of that day (the later of `day` and `date` wins). |
| `time HH:MM` | Setup. The clock's start (plan time-of-day; `time 17:30`). Without it a run starts at 14:20, the fixed day's sun (outdoor-lighting's), a play script at 09:00 as the game does. |
| `weather clear\|few\|cloudy\|overcast\|rain\|snow\|mist` | Setup. The sky all day (plans weather-sunlight, rain; as `--weather`); `mist`: clear, with the morning mist at its hours (plan morning-mist; set `date` and `time` near sunrise). Without it a run is clear, a play script has the date's hashed weather as the game does. |
| `character N` | Setup. Character N's screen open at the start (as `--character`). |
| `size WxH` | Setup. The window's size (default 1280x720). |
| `face DEG` | Setup or run. The way to look, 0 north, 90 west. |
| `look DEG` | Setup or run. Up (above 0) or down. |
| `wait T` | T ticks (frames), or `500ms`, `2s`. |
| `walk forward\|back\|left\|right M` | Hold W, S, Q or E until the party is M metres away (a frame's step past it). Fails, blocked, when it does not move for 30 ticks (a wall, a screen open). |
| `go X Z` | The party walks there by itself, round what stands in the way, and stops within 0.3 m, looking the way it came (plan scenario-goto; [below](#go)). |
| `go door\|npc\|chest ID` | The same to a place in reach of it, looking at it: `use` follows. |
| `go bounty` | The same to 12 m from the map's bounty (plan monthly-bounties), looking at it, wherever the giver's draw put it. |
| `turn left\|right DEG` | Turn at once by DEG. |
| `hold KEY T` | Hold a key for T (ticks, `ms`, `s`): the keys read each frame (walk, turn, look, Shift). |
| `key KEY` | Press and let go of a key (an event: `I`, `C`, `Escape`, `1`, `Return`, `Space`). |
| `type TEXT` | Type the rest of the line (a name on the creation screen). |
| `resize WxH` | The window's size now, as a drag of its edge (plan create-screen-resize; `resize 1600x900`). |
| `click X Y [right]` | Click the left (or right) mouse button there. The pointer moves there. |
| `tile NAME` | Click a tile of the talk, the shop page or the travel prompt, a person on a building's screen, or an open chest's `exit`, by its name (plan scenario-click-tile; [below](#tiles)). |
| `take ITEM\|gold\|all` | From the open chest (plan chest-screen): a click on the item (its id) or the gold, as `tile` does; `all`: Space, which closes an emptied chest. A drag onto a portrait: `drag`. |
| `press X Y [right]` | Press the left (or right) button there and keep it down until `release`: a right press shows the info box (`shot` it). |
| `release [right]` | Let go of the left (or right) button at the pointer. |
| `drag X1 Y1 X2 Y2` | Press the left button at the first point, let go at the second (an item onto the doll, a portrait). |
| `wheel X Y N` | Turn the mouse wheel N notches there (up above 0, down below; plan talk-tiles-fit: the talk's tile pages). The pointer moves there. |
| `mouse DX DY` | Move the mouse by DX, DY pixels (right and down above 0; plan free-look-screen-turn): in free look it turns the view. |
| `use` | Use what is in reach: loot a corpse, talk to a walker, use a door, open or disarm a chest (then `take`), disarm a floor trap, pick a forage plant: `key Space` (F does the same). |
| `attack` | The next ready character attacks the closest monster in view: `key Q` (plan monster-combat). |
| `kill` | Kill the living monster nearest the party (its experience to each member able to fight): the debug `key K`. |
| `respawn` | The map's monsters back, its kills forgotten: the debug `key F6`. |
| `shot NAME` | Write this frame to `tests/out/<script>/NAME.png`. |
| `expect FIELD [N] OP VALUE` | Check a field now (below); OP is `<`, `<=`, `==`, `!=`, `>=` or `>`. A failure is reported and the run goes on. |

A key, a click, a tile, a press, a release, a drag, a wheel, `mouse`, `type`, `use`, `attack`, `kill`, `respawn` and `shot` end the frame's commands: the game handles the event in that frame,
and the next command runs in the next one. `wait 1` after a key that opens a screen or takes a door is safe.

### Go

Prefer `go` to `walk`: no metres worked out by hand, and it holds when a house or a fence moves. `walk` is for what tests
walking: the collision, a step, a ledge, a jump, the way over a region's edge.

The party walks with its own movement, on the way the monsters' and villagers' walk grid finds (`src/world/go_way.h`,
`src/game/scenario_go.h`), turned at once at each bend. `go door`, `npc` and `chest` stop only where `use` takes that very
thing. ID is, of several the nearest in a straight line:

* a door: its building's screen or the map it leads to, as on its map line (`go door elder`, `go door bat-cave`; from
  inside `go door pagirys`);
* a person walking the streets: the npcs.tsv id, or one of several by number (`go npc villager:2`); a moving one is followed;
* a chest: its `id` on the map (`go chest nook`).

It fails, and says where the party stopped, when: no such ID is on the map (it lists those there); no way leads there (it
names the nearest place one leads to, and no step is walked); something blocks the way after ten tries round it; `use`
would take something else there (a corpse, another person); three minutes of game time are over.

The grid does not know lifts, ladders, jumps, deep water under Water Walk or a pier's deck: `walk` there. Indoors it takes
the doors as they stand (open one with `use` first) and, where rooms overlap, the lowest floor only: from or to an upper
one `go` fails and says so.

### The frames drawn

A run draws the 3D view only where it is looked at (plan scenario-skip-view): on the frame of a `shot` or a save's
picture, on the first three frames on a map, once a second of game time, and in the last two seconds before a shot
with the sun in view (its glare eases in). The other frames advance the animations, clear the view and draw the
interface. The game, `--play`, `--shot` and `--bench` draw every frame. A fault in the drawing that needs many drawn
frames can slip through: `SCENARIO_DRAW=all make test SCENARIO=...` draws them all.

### Tiles

Pick a tile by `tile`, never by its place: the next quest, lesson or person moves the places. NAME is the whole title
(`tile Buy`, `tile The errand`; ASCII case ignored) or, better where the title has a price, the id:

* a topic's, a quest's, a knowledge's, a skill's or a rank lesson's id: `tile herb_woman`, `tile medium_armour`;
* a service: `trade`, `food`, `bed`, `cure`, `heal`, `donate`, `steam`, `train`, `hire`, `coach`; `learn` (Learn skills: the lessons are in it), `back`,
  `leave`, `more`;
* the steward's: `buildings`, `plot:village_west`, `order:fort_tavern`, `pull`, then `yes`, `taxes`, `storage`, `rest`; the storage chest's: `chest:ITEM`,
  `pack:ITEM`, `exit` (plan fort-buildings);
* a person: their npcs.tsv id: `tile konrad`; the travel prompt: `yes`, `no`.

A tile on another page is reached with the wheel first, a frame a page. No such tile: the line fails and lists the
tiles shown and those on the other pages. Two of one name: it fails with their full names, `topic:steam` and
`service:steam`, which `tile` takes too (`quest:`, `learn:`, `skill:`, `rank:`, `person:`, `page:` a shop page's). A `click`
that lands on a tile still works, but the run's end prints `WARN` with the `tile` line to write instead. Items, the paper
doll, the party bar and the character's buttons stay with `click`.

### Fields

What `expect` reads. A member field takes the character's number first (`expect hp 1 > 0`). The text fields compare with
`==` and `!=` only. Positions are floats: compare with `<` and `>`, not `==`.

| Field | Meaning |
|---|---|
| `x` | the party's x, metres from the west edge |
| `y` | the height of its feet |
| `z` | its z, metres from the north edge |
| `yaw` | the way it looks, 0 to 360 (0 north, 90 west) |
| `pitch` | up (above 0) or down |
| `grounded` | 1 on the ground, 0 in the air |
| `selected` | the selected character, 1 to 4 (0: none) |
| `character` | whose screen is open, 1 to 4 (0: none) |
| `spellbook` | 1 while the spellbook is open |
| `info` | 1 while the right button holds the info boxes open (plan item-info-box) |
| `screen` | text: what shows: `title` (the main menu before the game, plan main-menu), `create`, `game`, `menu` (the main menu over the game), `character`, `spellbook`, `building`, `talk` (a walker's talk box), `travel`, `rest` (plan calendar), `chest` (an open chest, plan chest-screen), `map` (the map screen, plans map-screen, cartography), `world_map` (its world map, plan world-map), `monster` (the monster info box, held: plan monster-info), `look` (the name of a door, plant or decor, held: plan classic-mouse-mode) |
| `map` | text: the map the party is on (its folder's name) |
| `music` | text: the music track wanted (plan map-music; its file's name, `none` for silence), on the title and the creation screen too; a run plays it on the silent device |
| `animal_sound` | text: the file name (no `.wav`) of the last animal sound, called or cried (plan animal-sounds): `hen_idle_2`, `crow_flee`; `none` before the first; also named under `--no-sound` |
| `ambience` | text: the loudest ambience layer now (plan nature-ambience): `meadow`, `forest`, `night`, `wind`, `river`, `lake`, `bog`, `indoor`, `rain`, `none`; allow 3 s for its fade |
| `hp` | character N's health |
| `mana` | character N's mana |
| `items` | the items in character N's grid |
| `worn` | the items on character N's doll |
| `broken` | character N's broken items, worn and in the grid (plan repair-skill) |
| `gold` | the party's gold |
| `points` | character N's skill points |
| `skills` | the sum of character N's skill levels (a raise on the Skills page adds 1) |
| `xp` | character N's experience |
| `level` | character N's level (plan training-hall) |
| `alive` | the living monsters on the map (plan monster-combat) |
| `corpses` | the corpses on the map not yet looted |
| `hostile` | the monsters chasing or biting the party |
| `hunting` | the monsters after their prey: wolves after a deer (plan wolves-hunt-deer) |
| `monster_x` | the x of the living monster nearest the party (plan creatures-fences) |
| `monster_z` | its z |
| `arrows` | the arrows in the air, or stuck where a free shot ended (plan free-shot) |
| `practice_arrows` | the arrows of an archer's practice, flying or stuck in his target (plan archer-practice) |
| `walkers` | the villagers walking the streets; 0 once attacked (they turn monster, plan village-walkers) |
| `plants` | the forage plants on the map not yet picked (plan foraging) |
| `chests` | the chests on the map not yet opened (plan dungeon-chests) |
| `chest_gold` | the gold in the open chest, -1 when none is open (plan chest-screen) |
| `chest_items` | the items in it, -1 when none is open |
| `traps` | the traps on the map still armed (plan traps-secret-doors) |
| `found` | the traps and secret doors on the map the party has perceived or used (plan traps-secret-doors) |
| `reputation` | the party's reputation with the faction of the land it is in, 0 in nobody's (plan reputation) |
| `quests` | the quests given and not done (plan village-quests) |
| `quests_done` | the quests done |
| `bounty` | text: the map's bounty: `offered` (drawn, its giver was asked), `taken`, `killed`, `paid`, `lapsed`, `none` (plan monthly-bounties) |
| `bounties` | the bounties collected |
| `npc` | text: the person talked to (npcs.tsv's id; plans village-npcs, village-walkers), `none` |
| `topic` | text: the topic shown (its id in the person's talk file), `none` for the greeting; a shop's page (plan village-shops): `buy`, `sell` or `identify` |
| `talk_page` | the talk's tile page shown, 1 to `talk_pages` (plan talk-tiles-fit); 0 with no talk open or on a shop's page |
| `talk_pages` | the talk's tile pages: 1 when the tiles fit; 0 with no talk open |
| `talk_scroll` | the lines the talk's text is scrolled by (plan house-text-overflow): 0 at its top, and with no talk open or on a shop's page |
| `clock` | the clock's minutes since midnight, 0 to 1440 (plan time-of-day; 17:30 is 1050) |
| `day` | the clock's day, 1 a new game's first (plan calendar: a rest over midnight moves it on) |
| `weekday` | the clock's weekday, 1 (First Day) to 7 (plan weekdays) |
| `food` | the party's food in days (plan food-as-days) |
| `hired` | the hired help with the party, 0 to 2 (plan hirelings) |
| `following` | the quest followers with the party |
| `sunlight` | the sun's share the weather leaves, 0 to 1 (plan weather-sunlight): 1 clear, down to 0.3 under a cloud over the sun, 0.3 overcast |
| `turn` | the turn mode's phase (plan turn-mode): 0 off, 1 the party's attack phase, 2 its walk phase, 3 the monsters' attack phase, 4 their walk phase |
| `viewport_w` | the width of the GL viewport last set, in pixels: a screen that skips `glViewport` keeps the old size after `resize` (plan create-screen-resize) |
| `viewport_h` | its height |
| `mouse_held` | 1 while the window holds the mouse (free look with no screen open; plan free-look-screen-turn) |

A new command: a row in `COMMANDS` with its parse function (`src/core/scenario_script.cpp`; the shared shapes are helpers
there), its run in `step()` (`src/game/scenario.cpp`), an example line in `tests/unit/scenario_script_test.cpp` and a
row above. A new field: a row in `FIELDS` (the same file), its getter in `GETTERS` (`src/game/scenario.cpp`; the build
fails without one) and a row above. `Scenario::View` grows only for what the exploration alone knows.
`tools/docs_check.py` (`make check`) fails until this page and the two tables name the same.

## Output

`tests/out/` (not tracked): shots and the scenarios' results (`tests/out/<name>/`; a run's save games in
`tests/out/<name>/saves/`, emptied at its start: plan save-load). `game.log` in the repo root: the
last runs' log (a run appends to it).
