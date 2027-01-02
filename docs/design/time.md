# Time

Part of the [design](../design.md): the calendar, the clock, light, weather, sounds and music, the two years' reset.

Decided 2026-12-15 (plan [calendar](../plan/solved/calendar.feature.md); the clock and the sun: plan
[time-of-day](../plan/solved/time-of-day.feature.md)). Every party tells the time roughly: the month and its part
(early, middle, late), no day and no year; the part of the day (dawn, morning, noon, evening, dusk, night), no hours.
The knowledge calendar (the Christian reckoning, taught by monks) shows the day, the month, the year and hh:mm.
Months bear Lithuanian names in English ("Of Dryness", "Of Linden"). Four seasons; sunrise and sunset follow the date
(about 55° N). The sundial by the minimap shows the time; it or R opens the rest screen: Rest (8 hours, health and
mana back, costs food; only where no enemy is near) for all, Wait 1 hour and Wait until dawn only with calendar.

## Weekdays

Weekdays (the user, 2026-12-22; plan weekdays): seven, in an unbroken row over months and years, named as the
Lithuanian ones in English: First Day (pirmadienis, Monday) to Seventh Day. Day 1, 25 May 1250, is a Third Day (a
Wednesday). Only the calendar's exact date has them ("Third Day, 25 Of Cuckoos 1250, 17:42"); the rough time has none.

## The date, food and rest

Implemented 2026-12-15 (plan calendar): day 1 is 25 May 1250; the real months, no leap years. The sun at 55° N: its
highest at 12:20 at midwinter, 13:20 at midsummer (a smooth turn between, the user's clock: up 4:38 to 22:01 at
midsummer, 8:45 to 15:54 at midwinter). Dawn and dusk: 45 minutes either side of sunrise and sunset; noon an hour
either side of the sun's highest. The party's food is days (the user, 2026-12-28; plan food-as-days), whoever eats:
a day on foot eats 1, a rest 1 in a region, 2 in a hostile one (`hostile`, [Maps](maps.md): Vilkakalnis until its village is cleared), 3 in an
indoor map; a hired cook makes a rest eat 1 less, never below 1. A new party has 5. A tavern fills the store up to its
days ([Trade](trade.md)). A rest heals every one of them to full health and mana and clears weak, afraid and unconscious; no rest or wait with a
hostile monster within 30 m or any chasing the party. The rest screen runs the clock at 160 game minutes a real second
(8 hours in 3 s). Calendar is taught by Vaidotas until monks come (plan languages).

## The month's bounties

A bounty ([Quests](quests.md#the-months-bounties); plan monthly-bounties) goes by the calendar month, whether or not the party
knows the calendar: it lasts to the month's end, 14 days at the least, and the giver says how long is left ("before the
month is out", "within 5 days"). The next one comes with the next month.

## The clock

The clock (plan time-of-day, implemented 2026-12-15): one game minute per real second (a day is 24 real minutes, MM's),
held while a screen is open (the character's, the spellbook, a building or a talk); travel adds its days. A new game
starts on day 1 at 9:00. The sun's path follows the date (plan calendar, above). Dawn and dusk: a warm, low sun and a red-orange horizon. Night: a dark blue sky
with stars and a moon across the sky from the sun, whose cold light casts; never black, the terrain near by still
shows. Indoors nothing changes but the clock. The party bar shows the sundial right of the minimap (a stone dial seen
aslant, the style's shadow on the hour, none at night; hh:mm on its edge with calendar; its info box the time told).

## Lights of the night

Lights of the night (plan night-lights, the implementer's choices, open to change), all following the sun under the horizon:
* The party carries a lantern outdoors, always on in the dark, for free: weak, 10 m, no shadows. Torchlight takes its
  place, brighter from its first rank and 15 m or more; indoors there is no lantern, a dark dungeon stays Torchlight's.
* Windows glow in the houses of every people (`windows` in decor.tsv): homes from dusk to a bedtime of their own between
  22:30 and 0:30, and again before a dark dawn; taverns, guilds, halls and the watch all night; churches and temples
  dimly all night; barns, stores and mills never.
* Outdoor fires (an altar, a brazier) light half as strongly again and half as far again at night.

## Weather

Weather (the user, 2026-12-17; plan [weather-sunlight](../plan/solved/weather-sunlight.feature.md)): visual only, no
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
one. Rain (plan [rain](../plan/solved/rain.feature.md)): 60% of the overcast hours fall, as snow in the winter months
(December to February): streaks (rain) or slowly swinging flakes (snow) in a box round the eye, drifting with the day's
wind, hidden by roofs and walls, none indoors; the haze nearer while they fall. Rain sounds outdoors (a synthesized
loop, its level by how much falls); snow is silent. No snow on the ground.

## Action sounds

Action sounds (plan [action-sounds](../plan/solved/action-sounds.feature.md), `game/action_sounds.*`): the party's own
actions outside the fight are heard, one short sound each, not placed in the world: a potion drunk (one sound for every
colour), a mix brewed, a mix that explodes (louder by its tier), a spell learned (one chime for every school), an item
picked up, put down, put on (cloth or metal), the spellbook opened. A drop that is refused (a spell not learned, an item
not worn, no room) says a dull no; a cast refused (mana, not ready, no target) fizzles. All synthesized
(`tools/audio/actions.py`), at the fight's level or below it, a strong explosion above it.

## Soundscape

Soundscape (plan [soundscape](../plan/solved/soundscape.tooling.md), `game/soundscape.*`): the map's `music` track and
looped ambience layers, each on a channel of its own so they add up, not replace each other. A sound at a place (an
animal: [Monsters](monsters.md)) is heard by distance (full within 3 m, silent past 40 m or its own reach) and panned by its side; at
most 4 play at once.

## Nature

Nature (plan nature-ambience): a region with `ambience nature` sounds by where the party stands, the hour and the
season. By day the birds of the open land, in the wood (by the share of forest floor round the party) a denser song and
leaves; at night crickets and now and then a tawny owl; one passes into the other over dawn and dusk, by the sun's real
hours. A height over the land (a hill fort's top) stands in the wind. A river murmurs, a lake laps, a bog's frogs croak
(loudest at night) by the distance to it (`sound` lines), silent 45 m past it. Rain lies over it all and hushes the birds
and crickets by up to 0.8. Spring is the loudest; in autumn few birds and crickets, in winter none, nor frogs: a breeze
is left. The caves have a bed of their own: `cave` (drips, a draught; the bat and the bog cave), `cave_dry` (the draught
alone; the fire proving grounds, the mine). In a house (a building's screen) nature is silent. Everything fades over 2.5 s. The
ambience has the effects' volume, no slider of its own.

## Music

Music (plan map-music): one looped track per map, calm and half ambient, no tavern jigs, by the people of the land:
`baltic_1` Pagirys, `baltic_2` Kernavė and Medvėgalis, `medieval_1` Ritterburg, `slavic_1` Belozersk (a medieval
stand-in until a Slavic one is found), `dungeon_1` the bat cave, `dungeon_2` the bog cave and Vilkakalnis, `dungeon_3` the
fire proving grounds and the mine; `medieval_2` and `slavic_2` wait for new maps. `menu` plays on the title and in the party's creation; the main
menu over a game keeps the map's track, a house its region's. Tracks fade into each other (1.5 s). A map without a line:
`medieval_1` outdoors, its exit region's or `dungeon_1` indoors; `music none`: silence (the test maps). A missing file:
`medieval_1`, one line in the log. Only CC0 tracks.

## Reset

A region's monsters, animals and plants come back every two years (the user, 2026-12-28; plan region-monster-reset):
730 days on the clock, counted from the first visit to the map. An arrival in a later period than the last one's brings
them back, once however many periods went by; never under the party's eyes, and with no message. Each stands at its place, at full
health; the old corpses and what was on them are gone. **Only villagers, guards and chests do not come back** (the user).
The stables' lucky horseshoes lie there again (plan map-items). Lying quest items, doors, traps, the explored map and buildings stay as they are. Dungeons never reset. Story monsters stay dead by their
line's `once` ([Maps](maps.md)): Vilkakalnis' nykštukai and vermin, or they would overrun the rebuilt fort, and Belozersk's old bear.
A kill goal once met stays met; one not met starts over with the monsters. A load is no arrival; in a save from before this the
two years start at the next arrival.
