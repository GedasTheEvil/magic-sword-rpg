# Kernavė: the palisade closed round the north, a north gate, what it encloses

Status: solved 2026-12-24. Was: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-24, size M, needs nothing first.

Found by the town audit of 2026-12-24 (docs/queue.md, step 6).
No decision of the user is needed: it finishes what stands, every choice below can be undone.
Coordinates are X Z in metres.

## Idea

The user, 2026-12-23: "Kernave does not have a full fence around it. It has a half circle and then it ends for no reason.
That means there are more things missing in it that should be in there."

What is wrong:

* The palisade's east arm ends at 381,277 on open grass. From there to the duke's hill (its north-east foot about 256,238)
  the town is open for 125 m. The west arm is right: it runs into the hill's side at 245,267.
* The road to Ritterburg leaves at 349,258 with no gate. The duke says "a palisade, three gates" (`vytenis.txt`); that was
  before the north road (plan order-town) was built.
* Behind the opening lies nothing: 305 to 345, 240 to 262 is lawn.
* Only the south gate has a guard (Budvydas). 15 of the 21 houses have a door that does nothing.
* Two granaries cross each other: 299.4,270.92 (the inn's) and 299.94,270.19 (Skaistė's).
* The hill forts' sides are bare grey rock and look like slag heaps; Medvėgalis' fort has turf and looks right.

## Plan

* **The wall** (`palisade`, 6 m pieces as the rest): from the hill's foot at about 256,240 (the first piece reaches up the
  slope to 250,239, so no gap is left) east along z 240 to 345,240; `palisade_gate` at 349,240 yaw 0 on the road; on to
  366,243, then round by 377,254 and 382,266 to the old end at 381,277. The ground there is nearly flat (5.8 m falling to
  3 m), so the pieces need no terrain work. The pirtis (334,177) and the river stay outside.
* **What it encloses**:
  * the duke's horse paddock, fenced, a gap for its gate, about 306 to 330, 243 to 256: the stable's text gives the
    duke horses of his own. Plan [town-horses](town-horses.feature.md) puts the horses in; until then the
    donkey of 306,259 and hay stand there;
  * two Baltic yards of craftsmen by it (`baltic_yard_small`, about 283,250 and 335,250, moved so that nothing crosses);
  * one more Germanic yard by the road's west side inside the gate, about 339.5,250 if it fits beside them, else leave it out.
* **Guards**: one at each of the west (236,307), east (384,313) and north gate (345,244), Budvydas' model `guard_1`, new
  names, one shared talk file with lines at random as `leitis.txt` has. The duke's and Budvydas' texts: four gates.
* **Doors**: every house gets a `door`. Four to six show a short text of their own (whose house, what they do), the rest a
  shared building row per people ("Nobody answers..."). Several doors may name one building
    (only a stable's is looked up by its id). No new people inside.
* **Fences**: a kitchen garden or a yard fence at the houses round the square, closed on all sides but a gap: today every
  house stands on one lawn.
* Move the inn's granary to about 312,266. The hill forts' slopes (35,207; 95,203; 152,210; 218,222) painted `grass`
  with `terrain.py paint`, rock only where it is steepest and ragged.
* The head comment of `region.map` and design.md: the wall closed, four gates.
* The market square stays for plan [town-props](town-props.feature.md).

Check: `mapcheck`; on foot in from the north edge and out again; the ramp to the castle still free; the walkers' paths.

## As built

Choices of the implementer (Opus), all in `region.map`, the tables and the two PNGs, so easy to undo:

* The north arm bows to z 235 in the middle instead of a straight z 240, so that the paddock, a lane and the yards fit. Its two
  pieces at the hill are stepped up the slope (no gap; the ground there is too steep to climb). The gate stands at 350,240.
* A lane (surface road) from the north road past the paddock to the ramp road, a branch to the two Baltic yards: the potter's
  (274,246) and the duke's horsemen's (290,245.5). Two Germanic yards by the gate, west (340,249.5) and east (360,250).
* The paddock: 304 to 330, 240.5 to 254.5, its gap at 321,254.5. The donkey stands in it.
* Guards Visgirdas (west), Gedvilas (east), Eimantas (north): own portraits, Budvydas' model, `gate_guards.txt`.
* 19 doors: ten houses with a text of their own, nine share `baltic_house`, `germanic_house`, `slavic_house`.
* Thirteen fenced kitchen gardens with a dug bed. The hill forts' sides turf, with small patches of rock and moss.
* The spots kept free for the later town plans stand at the head of `region.map`.
* `kernave_north_wall_test.cpp` walks the party's body over the town: with the four gates shut there is no way out.

Measured on the AMD Radeon (renoir), 1920 x 1080, offscreen, old map against new, alternating, other lanes running; the
least disturbed of three runs, GPU ms a frame: Germanic street 9.4 / 10.7, the new lane 9.3 / 11.3, before the north
gate 8.2 / 9.6.

Left: an empty house shows the stub picture of a house (as every building without people); creatures and walkers
use a 2 m walk grid that a 0.45 m palisade or fence does not always close, so a hen or a wolf can pass one (older than this plan).

## Play-test

* Walk round the whole town outside the wall: it closes everywhere, at the duke's hill too.
* Come down the north road: a gate, a guard who answers, the paddock and houses behind it.
* Try the doors of any five houses: each says something.
* From the square the hill forts look like grown hills, not like heaps of stone.
