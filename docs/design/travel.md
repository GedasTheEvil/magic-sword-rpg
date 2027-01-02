# Travel

Part of the [design](../design.md): doors and links, church and temple, bathhouse, walking and the coach, locked ways.

## Links

A door's target is a building screen (`screen <building-id>`: a picture of its inside with buttons and text; houses, shops, temples, guilds, taverns have no 3D interior, MM's way) or an indoor map (`map <name>
entrance <id>`). Indoor maps have named entrances, and their exits lead back. A region names its neighbour on each edge
and the travel days; walking off the edge asks to travel. Stables and boats are building-screen services (in the
building data, not the map).

## Church and temple

**Church and temple** (the user, 2026-12-20; plan [church-temple](../plan/solved/church-temple.feature.md)): both faiths
alike, a building screen with two paid tiles, each at the building's fixed price
(`buildings.tsv` `heal`, `donate`; no haggle, no membership, no shared tongue needed). Heal: the whole party back to full
health with no condition, the dead and the stoned too (MM's temple; the agent's choice), mana not; greyed when nobody
needs it. Donate: 20 to 100 gold, a thanks; it raises the party's
name in that land ([Reputation](quests.md#reputation)).
Kernavė: the church (Father Dietmar) and, across the square by the oak, the temple of the old gods (Skirgaudas the
žynys, who also teaches rune lore), 50 gold for either service; both teach merchant, meditation, learning and identify
item. Belozersk's church (Father Savva) is the same: 50 gold for either, the same four skills.
In Kernavė's temple sits a second person, Girstautas, with the four proofs and no service: a building's services are those of
the first of its people in npcs.tsv (plan proofs-giver).
Laumkiemis: the grove's temple (Girdvainis the vaidila), the same service and lessons, 40 gold to heal, 20 to donate.

## Bathhouse

**Bathhouse** (the user, 2026-12-19 and 2026-12-22; plan [pirtis](../plan/solved/pirtis.feature.md)): our own service, not
MM's. A building screen with one paid tile, a steam bath for the whole party at the building's fixed price (`buildings.tsv`
`steam`; no haggle, no shared tongue needed): two hours pass, everyone gets their health back and is no longer weak (the
agent's choices). Mana stays a rest's, poison and disease the herb woman's, the rest the church's; no help for the dead or
the stoned, the diseased only wake. Greyed when nobody needs it. The Baltic one is the pirtis, a smoke bath without a
chimney, its bath whisks (vantos) drying under the eave: Kernavė's on the river bank by the north road (Žygintas, 15 gold),
Medvėgalis' by the bog track (Daugailė, who speaks only Baltic, 10 gold). The Slavic one is the banya (plan
[banya](../plan/solved/banya.feature.md)): the same rule, a bright log house with a whitewashed stove chimney, a blue and white carved
gable and green whisks on its porch: Belozersk's on the bank between the landing and the lake (Bratila, who speaks only
Slavic, 15 gold).

## Walking and the coach

**Walking and the coach** (the user, 2026-12-20 and 2026-12-22, plan [coach](../plan/solved/coach.feature.md)). The
nearest place is 5 days away on foot, 1 or 2 only by coach: that is the coach's appeal. Pagirys - Kernavė 5 on foot, 1 by
coach; Kernavė - Medvėgalis 7 on foot, 2 by coach (the user, 2026-12-22; plan
[coach-medvegalis](../plan/solved/coach-medvegalis.feature.md)). Every coach from Kernavė costs 20 gold a day (the user, the same day and
plan: Pagirys 20, Medvėgalis 40); Kernavė - Ritterburg 7 on foot, 2 by coach, 40 gold (plan order-town); Kernavė - Belozersk
the same (plan [slavic-town](../plan/solved/slavic-town.feature.md)). Walking costs food: each day eats 1 (plan food-as-days), the
prompt says so ("Travel to Kernavė? It takes 5 days and 5 food."). Short of it (the agent's choice): never refused; the
prompt warns, the food goes to 0 and everyone who eats arrives weak. A
stable's coach rides from stable to stable, for gold (from Laumkiemis 30 the party, from Medvėgalis 40), with no food
and no danger on the road (once there is any).

**The nights rest the party** (the user, 2026-12-31; plan travel-training-heal): on foot and by coach all arrive with
full health and mana, by a rest's rules (nothing for the dead and the stoned, the diseased only wake, the unconscious
wake). Weak goes: on foot only with food enough (short of it everyone who eats arrives weak), a coach needs none. Every
other condition stays, afraid too; the road's drains of poison and disease are taken before the heal. A way of no days
(a door, a waking, Way Home) heals nobody.

## Coach schedules

**Coach schedules** (the user, 2026-12-22; plan [coach-schedules](../plan/solved/coach-schedules.feature.md)). One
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

## Locked ways

**Locked ways** (the user, 2026-12-22; plan [travel-locks](../plan/solved/travel-locks.feature.md)): travel that is not
granted yet is not offered. An edge (`edge SIDE REGION DAYS needs QUEST`) or a coach route (`REGION STABLE DAYS GOLD
WEEKDAYS needs QUEST`) names the quest that opens it: until that quest is done there is no prompt, no name on the map, no tile
and no hint, as if there were no neighbour: at either the party only says "We don't want to go there." (Link details). Opened, it stays open (the quests done are saved). First use: the way to
Vilkakalnis, the party's own land (`steward_roof`): Pagirys' east edge. Behind `needs`, an edge can ask for company
(plan fort-steward): `with NPC` following and `carrying ITEM` in the packs, `until QUEST` is done; else that person (or
the message line, when they are not there) says what is missing, and nobody leaves.

## Link details

**Link details** (plan map-links). Maps name each other by their directory in `content/maps/`. Outdoors `door X Z
screen ID [yaw DEG]` or `door X Z map NAME entrance ID [yaw DEG]`: the yaw is the way out, the party coming back out
stands 2 m in front of the door that way, looking that way. Indoors on a sector's wall: `door SECTOR EDGE screen ID`,
`door SECTOR EDGE map NAME entrance ID` (another indoor map), and `exit SECTOR EDGE map REGION [entrance ID]` back out,
to the region's door that leads to this map (to that entrance, if named; else the first). A door is used within 2.5 m
of it (a wall door from its sector's side and floor), within 60 degrees of the way the party looks; its name shows on
the message line when it comes in reach. The party's ground ends at the walk limit, 8 m inside the region on all four
sides (plan region-borders); the strip past it and the borderland beyond are only seen. Walking to within 0.6 m of the
limit at an edge with a neighbour asks once; after a no it asks again once the party went 3 m from it. At an edge
without one, or a locked one, the message line says "We don't want to go there.", as often (the user, 2026-12-29: the
same words for both, no hint why). Yes arrives 2 m inside the neighbour's opposite limit, as far along it, looking the
same way. Every arrival moves to the nearest walkable ground (a footing, no wall or box, no water deeper
than it wades). The travel days pass on the clock ([Time](time.md)); on foot they eat food. The building screen shows the building's people ([People](people.md)).
A `walker ID X Z [radius R] [path X,Z;X,Z...] [yaw D] [practice X,Z]` line places a villager in a region's street (plan village-walkers;
`yaw`: the way one that only stands looks, plan leitis-guards):
an npcs.tsv row with a model; the checker wants its place and path points within reach of the party.
