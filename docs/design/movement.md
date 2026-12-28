# Movement

Part of the [design](../design.md): walking, looking, jumping, swimming, what blocks.

Smooth, as MM6-8: a free position and facing, slopes, no grid, indoors and outdoors alike. Footsteps sound by the
surface walked on (grass, stone, wood, water, ...), so every walkable surface in a map has a surface kind.

Two camera modes, switched by a key: free look (the mouse turns the view, as a shooter) and fixed, MM6's classic mouse
(the view keeps its pitch and turns by the keys only, the mouse is a pointer: click a portrait for the inventory, click
the world to interact; the right button held on the world shows the info box of what is under the pointer: a monster's
or a villager's, a door's (where it leads), a plant's or a decor's name; nothing there, no box. Plan
[classic-mouse-mode](../plan/solved/classic-mouse-mode.feature.md), the user 2026-12-14).

Keys (plan first-person-movement; changed by plan [key-rebind](../plan/solved/key-rebind.feature.md), the user
2026-12-14): W S or up and down walk, left and right turn, A D strafe, Shift runs, X jumps, Page Up and Page Down look,
End looks ahead, Tab switches the camera mode, I opens the character screen, R rests, 1 to 4 select a character, Escape opens the menu, F5 quick saves and F9 quick loads, Z casts the quick spell, C opens the spellbook, Space (or F) uses a door, talks to a walker or takes an item (plan map-links; in the fixed mode a
click on the view too), Q attacks, M opens the map screen (the area with cartography, else the world map; plans [map-screen](../plan/solved/map-screen.feature.md), [cartography](../plan/solved/cartography.feature.md)), Enter switches the turn mode ([Combat](combat.md)); F does what Space does (plans village-npcs,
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
Under Water Walk (plan [water-walk](../plan/solved/water-walk.feature.md)) the party walks on the water, its soles 0.15 m under the
surface, from where it is that deep; monsters still stop at the shore. 10 game minutes before the end, out over deep water, the
message line warns. When it ends there the water carries the party back to where it last stood on the ground of this map
(saved; else the nearest shore), also from the foot of a bank too steep to climb: a short fade, a tenth of everyone's maximum health lost, never the last point.
Water walking comes as the expert water spell Water Walk (the user, 2026-12-15).

Blocking (the user, 2026-12-11): trees, decor and living monsters block the party, which goes around them. Each has
a collision box (footprint and height, turned with the object); the party steps onto a box within its step, jumps over
one its jump clears, and is stopped by a taller one (plan object-collision). A tree blocks with its trunk only (the spruce with its low boughs' middle; reeds and ferns block nothing, the hazel bush only low, plan forest-flora). A building blocks with its walls (a box or several: the smithy's open front lets the party in, the gate's way is free; a porch floor and a pier's deck are a step up, plan village-buildings). A
monster is never stood on: it blocks a walk however low it is, a low one is jumped over; a dead one blocks nothing.
