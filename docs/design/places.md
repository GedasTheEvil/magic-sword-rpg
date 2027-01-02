# Places

Part of the [design](../design.md): the first map; who lives and trades in Ritterburg, Medvėgalis and Belozersk; plots and stages, Vilkakalnis.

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
village. At the grove's north edge stands the village's temple of the old gods (the user, 2026-12-22;
plan [grove-temple](../plan/solved/grove-temple.feature.md)), a round room of oak trunks in a ring of columns: Girdvainis the
vaidila heals the party for 40 gold, takes donations of 20 and teaches what a temple teaches
([Church and temple](travel.md#church-and-temple)); no membership.
The village's yard (plan [laumkiemis-yard](../plan/solved/laumkiemis-yard.feature.md); the agent's choices): the road of the start runs on to the
pier, where Gaudrimas has two log boats and a net rack; five kitchen gardens of split rails behind the houses, one way into each; the
stable with horses at its rail and the coach beside it, behind the start's back; signs at the stable, the tavern and the smithy; Linas has a
little sister, Eivilė. On the far, south-west shore of the lake Laumežeris stands an easter egg (plan family-easter-egg): a father and two sons by a cold
fire. Nothing in the game points there; build nothing over the spot (139, 427). The hill fort's sides are turf, rock shows at the bat cave and in small patches.

## The bandit camp

**The bandit camp** (the user, 2026-12-28: the first lair, small, for a party of level 4 to 5; plan [bandit-camp](../plan/solved/bandit-camp.feature.md); the place,
layout and numbers the agent's, open to change): in Pagirys' forest over the river, about 100 m south of the old road, on a shelf in a ridge's west side; a trodden
path leads in from the forest's edge. A fire, two tents, the robbed cart, a watchman, and behind them the plank door of the cave
(`content/maps/dungeons/bandit-camp/`, open from the first day): the mouth, the hall round its fire, the stores south, the sleepers' place north, the
leader's den east, and a tight way round from the sleepers to the den.
* 7 bandits (one outside), 2 archers, the leader; about 1000 experience each. Wear by `tools/balance.py`: 73 % of a level 4 party's health, 63 % at 5; with first aid and Fire Bolt mostly one rest (measured: plan bandit-camp, Built).
* Gold: about 310 in purses, 820 in the two chests (the leader's trapped, a needle of 4), 270 of furs, wax and jewellery; what the chests and corpses roll comes on top.
* **What every lair keeps to** (the other four are plans of their own): the gold of its row in plan
  [bandits-thieves](../plan/solved/bandits-thieves.feature.md), held within 20 % by a unit test; the last chest holds the quest's item; raided once: those outside
  carry `once` and a key of their own (`id camp_...`); no word of the devil worshippers in Pagirys (the user, 2026-12-17).

## The bandit lair

**The bandit lair** near Medvėgalis (the user, 2026-12-28: a ransomed daughter, for a party of level 9 to 10; plan [bandit-lair](../plan/solved/bandit-lair.feature.md); the place, layout and
numbers the agent's, open to change), the largest of the five: in the southern woods, on a shelf in a knoll's west side, 50 m south of the sorcerer's house, a
trodden path from the back of his barn. The go-between Kiaunė sits there by a fire, nobody hostile; behind him the plank door
(`content/maps/dungeons/bandit-lair/`): the mouth, the hall round its fire, the sleepers north with a tight way on to a nook, the pens with stolen cows and the
stores south, the guard room, the captain's room, and behind a plank door the cell with Jogailė ([Quests](quests.md#the-ransom)).
* 15 bandits, 7 archers, 2 leaders, the captain, 2 cutthroats. `tools/fight_sim.py`: its bot (no potions, doors or area spells) wins 85 % with the play-test's
  promoted party of level 9, 55 % with one of the starting classes, one or two rests; the hall is the hard fight.
* Gold: about 900 in purses, 4650 in four chests (levels 3 and 4), furs, amber and jewellery on top. Once the ransom is paid it lies in the captain's room too.
* The captain's note: two carts on the eastern road are gone, and they were not his; no name, no explanation (plan saturn-signs).

## Ritterburg's people

**Ritterburg's people** (plan [order-commander](../plan/solved/order-commander.feature.md); names but Konrad's and all
characters are the agent's): in the castle's hall (`commander_hall`, the convent house's door) the commander Konrad von
Wolfsee, who understands Germanic only, and his scribe Brother Ludger, who speaks the Olden tongue and tells a party
without Germanic where to learn it. Five men-at-arms at the castle's gate and yard and the south and east gates; nine
townsfolk in the streets, who speak only Germanic; outside the walls four of the conquered Balts, who speak only Baltic.
All walkers stand under the town's law: attack one and all fight, the men-at-arms among them.
By the church walk two of the Order's monks (plan [monk-walker](../plan/solved/monk-walker.feature.md)): Brother Anno,
tonsured, a grey-brown habit with the white mark and a rope belt, and the novice Kuno, blonde, the same habit without the
mark. Both speak the Olden tongue.

## Ritterburg's church and trades

**Ritterburg's church and trades** (plan [order-shops](../plan/solved/order-shops.feature.md); names, stock and prices the agent's):
the church (Father Gerold, Germanic and Latin; heals 50, donation 50, teaches what a church does), and in the square's and
the main street's houses four traders who speak Germanic and the Olden tongue: Ambrosius the scrivener (a spell book of
every normal spell of the elemental and self schools, two of each, and of every expert and master one, one of each, to anyone: the Order keeps no guilds; a book still
needs the school's skill, letters and Latin), Kunigunde's inn the Crossed Keys (food 10 gold for 10 days, bed 8, disarm traps), the
merchant Dieter (potions, clothes, jewellery, prayer books; identify item), the armourer Reinhold (crossbows, plate, the
knight's plate, mail hauberks; repairs and buys armour and bows; teaches crossbow, heavy armour and shield, the
only teacher of the three). None rests on the seventh day, as no shop does.

## Medvėgalis' people

Bajoras Skirmantas sits in his hall on the fort; the krivis Almantas and the vaidilutė Austėja in the sanctuary, an oak
temple behind the grove's eternal fire, where the young Rasa keeps the day watch (plan
[pagan-chief](../plan/solved/pagan-chief.feature.md)). They speak Baltic, the krivis the Olden tongue too. In the
sanctuary Almantas teaches staff, meditation, spirit and water, Austėja spirit, learning and mind ([Skills](skills.md#who-teaches-which-rank));
it has no healing and takes no donations.
Round the grove's ring of stones walks the vaidila Mintautas with a bowl, his goat near him (plan
[vaidila-walker](../plan/solved/vaidila-walker.feature.md); the look after an old drawing): a straw wreath, a white knee-long
tunic with blue woven bands and tassels, bare legs, dark ankle wraps. A vaidila does the daily rites, the krivis the great
ones.

## Belozersk's people

Belozersk's people (plan [slavic-prince](../plan/solved/slavic-prince.feature.md); names the agent's, but Mstislav): the boyar
Mstislav and his steward Tverdislav in the terem; the groom Ratibor in the kremlin's yard; in the trading quarter the
market woman Dobrava, old Nekras, the carter Putyata and young Milava; the fisherman Gostomysl at the landing. They speak
only Slavic, the steward the Olden tongue too: he tells a party without Slavic where to learn it.
In the kremlin's yard walks Father Iona (plan [orthodox-priest-walker](../plan/solved/orthodox-priest-walker.feature.md)),
an Orthodox priest who goes to those who do not come to Father Savva's church: long dark hair and beard under a soft
cap, a dark blue-grey robe over a red-collared linen shirt, a wooden cross. He speaks Slavic and the Olden tongue.
Plan [belozersk-town-life](../plan/solved/belozersk-town-life.feature.md) (the agent's choices, open to change) adds the
boyar's **druzhina**: Vyshata and Radim at the kremlin's gate, Stanil before the terem (a pointed helm, mail over a red
kaftan, a long red shield with a pale sun, a spear; once attacked a `slav_guard`, as strong as a man-at-arms of the Order;
they stop nobody); Gostomysl's wife Nezhdana, the salt trader Gleb (the Olden tongue too), the carter Khoten, the boy Tretyak.
The town: a yard behind board fences for every house of the three streets, with one gap for the cart, fields behind rails,
the market with the boyar's scales, two river boats at the landing. It stays without a wall.

## Belozersk's trades

Belozersk's trades (plan [slavic-shops](../plan/solved/slavic-shops.feature.md); names and trades the agent's): in three izbas
round the square Zavid's stores, the tavern by the square (Lyubava) and Kuzma's forge; in the kremlin the church of five
domes, Orthodox, its priest Father Savva (bare-headed, a long beard, a black robe: no Latin monk). All speak Slavic,
the trader Zavid the Olden tongue too. No Sunday rest: no shop of any town has one yet (only the coaches).

## Plots and stages

**Plots and stages** (plan map-stages; the user, 2026-12-26: the party builds a village and a fort at Vilkakalnis, a building
takes 5 to 30 days, a raid can burn it). Map content that follows the story, on regions only:

* `plot ID X Z yaw DEG [fixed BUILDING]`: a place for a building, 13 x 13 m, level (half a metre at most), nothing else on it, its front to the
  south at yaw 0. It is a `ruin` until a building is ordered, a `scaffold` until its day comes, then `built`: its door, keeper and picture are the
  building's (buildings.tsv). It can burn (`burnt`) and be built again. Which buildings, their models and days:
  [plot_buildings.tsv](../../content/tables/plot_buildings.tsv), where burnt `never` is a building of stone, which no fire takes, and `scaffold` one's own scaffold (plan fort-church); one of each on a map; a `fixed` plot takes its own alone. A craftsman set for the
  building is the only one inside; none set: whoever npcs.tsv puts there.
* `from QUEST` and `until QUEST` at the end of a `decor`, `monster`, `walker` or `door` line: there once the quest is done, until it is done.
* `camp MODEL screen BUILDING from QUEST` at the end of a `plot` line (plan fort-steward): an old fire pit lies before the plot; from that quest on the decor model, its door to that building's screen, stands there in the ruin's
  place, a camp, until a building is ordered: the plot stays free for it. By a camp the party rests and waits, enemies near or not.
* `aside X,Z` after it (plan fort-buildings): where the camp stands while the plot's building goes up or lies burnt, off every plot.
* What stands changes when the party arrives or has let time pass (a rest, a wait, a night at an inn), never before its eyes: the map is then
  loaded anew round it, so the boxes, the walk grid and the monsters' ways follow. Orders are given on the steward's page ([fort.md](fort.md)); raids come with plan
  fort-raid. The rules are `orderBuilding`, `pullDown` and `burnPlot` (`src/world/map_stages.h`).
* `bin/mapcheck` checks such a region twice: as a new game finds it (ruins, no quest done), and with every quest done and a house as large as the
  plot on every plot, its front in reach. The table's check holds each building to that: its boxes on the plot, the way to its door free.
* The save keeps each plot's building, craftsman, day and fire (`plot`); an older save has ruins.

## Vilkakalnis

**Vilkakalnis** (plan [vilkakalnis-region](../plan/solved/vilkakalnis-region.feature.md); the user, 2026-12-26 and 2026-12-27; the layout and numbers
the agent's, open to change): the party's own land, east of Pagirys, 5 days on foot, a coach once its stable stands. Its story: [game-lore.md](../game-lore.md#vilkakalnis).

* **The road.** Old, from the ford of Pagirys round the bog to its east edge. Until the duke's errand is done young trees stand on it (`until`)
  and nothing is offered; then stumps and stacked wood lie beside it (`from`), and Rimvydas and Butrimas speak of it.
* **The place.** A stream (Vilkupis, waded knee-deep), old fields under young birches, the burnt village round its green, the hill 32 m above it
  with a burnt palisade on its rampart, one ramp along its south flank (9 degrees; walked, never jumped) to one gate, the old hall on top. Burnt
  35 years ago: black beams, moss, birches inside the houses, no ash.
* **Plots** (all empty now, the ground level and kept clear by `decor.py`): `village_west`, `village_road`, `village_north`, `village_east`, `fort_west`,
  `fort_south`, `fort_east` for any building; `dwelling` on the hilltop; `church` by the village, on the burnt holy building's place. The steward's tent stands on `dwelling` until it is built.
  `church` takes `fort_church` alone (plan fort-church); `dwelling` takes `fort_dwelling` alone.
* **The church** (plan [fort-church](../plan/solved/fort-church.feature.md)): field stones, a shingle roof, a plank door, bare inside and out, no sign of either
  faith, no keeper and no services, until plan fort-temple dresses it. The arch over its gable is empty. The old fire bowl beside it stays cold.
* **Who holds it.** The village (plan village-horde; the user, 2026-12-28: "a real infestation"): 17 nykštukai, 15 diggers, a fighter
  and a smith, in groups that do not see each other (each fair at level 9), rats, bats. The ramp, the gate, the yard and the hall (fair, a rest between two
  fights): diggers, fighters, smiths, the headman. By the mine's mouth two diggers and a fighter. Wolves in the north-east. Every enemy has a key that begins
  with `village_`, `fort_` or `mine_`: a quest that wants a place cleared asks for the keys, since the same kinds live in all three.
* **Clues of the scouts**, no name to them: a fire a year or two old in the wood behind the hill, by it a foreign buckle; a scroll in an unknown
  tongue in the headman's hoard.
* **The mine's mouth**: a plank door in the hill's north side (330 118), open from the first day (Monsters, The old mine).
