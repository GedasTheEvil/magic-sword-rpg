# Screens

Part of the [design](../design.md): the game's screens and keys (their look and parts: [ui.md](../ui.md)).

Decided in a refine (2026-12-11; plan party-ui). The 3D view fills the window; one framed party bar across the bottom:
four portraits (health and mana bars, the worst condition as the face and an icon, an info box with the numbers on a right-click), the
selected character (keys 1 to 4 or a click), a message line above it, a compass and a north-up minimap with a party
arrow in its right end (its zoom, for a party with cartography: a magnifying glass, [+] and [-], keys = and -: 48, 96 or 192 m across,
land not seen blank on the wider two; plan minimap-zoom; a click on the minimap opens the map screen, as M: the user, 2027-01-02), a spellbook button (key C). Every screen (the character's, the spellbook, a building's) takes the whole window above the bar, no world around it; only small prompts stay boxes over the view (plan [full-screen-screens](../plan/solved/full-screen-screens.feature.md)). The look: dark oak and iron (the user's pick at the play-test, 2026-12-11), with dark stained wood fields and light
bone text since plan [dark-character-screen](../plan/solved/dark-character-screen.feature.md) (the user, 2026-12-13: darker, like
MM6-8); the inventory grid granite setts, a cut stone a cell (marble was rare in the Baltic lands; granite paved the old
town streets). Granite, dark wood and iron is the UI's main design (the user, 2026-12-13): buttons are granite blocks,
the primary one red granite; panels framed in iron with rivets; the birch skin (birch bark, linen, Baltic woven ornament
bands in red and white) stays as `--ui-skin birch`. The pictures are PNGs, repainted without a rebuild ([ui.md](../ui.md)). Portraits (plan [portraits](../plan/solved/portraits.feature.md)): 24 faces of our own, 12 men and 12 women (`portraits.tsv`): 8 Baltic, 4 Germanic, 4 Slavic and 8 variety faces ([Looks of the peoples](setting.md#looks-of-the-peoples)),
tied to no class, any member any one (all four the same too); the portrait sets the sex, read-only on the creation
screen (plan [portrait-sex-name](../plan/solved/portrait-sex-name.bug.md)), rendered from the paper doll's figures (the user's word,
2026-12-12: `tools/portraits.py`, a brushed finish). Faces by people (the user, 2026-12-17): Baltic, Slavic and Germanic faces, a homeland's first on the creation screen, Baltic the default party's and the villagers'; the 8 faces of today stay for variety, not the default (plans [baltic-faces](../plan/solved/baltic-faces.feature.md), [slavic-faces](../plan/solved/slavic-faces.feature.md), [germanic-faces](../plan/solved/germanic-faces.feature.md)). Each has 7
expressions: neutral, hurt, afraid, sick, unconscious, dead, stoned; the face is the worst condition's (weak, poisoned,
diseased sick; afraid, insane, paralysed afraid; cursed neutral), and the hurt face for 0.7 s after any loss of
health while the character is awake. The portraits live (plan [living-portraits](../plan/solved/living-portraits.feature.md); the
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
[save-load](../plan/solved/save-load.feature.md); the user, 2026-12-18): ten slots and a quick save (F5 saves at once, F9 loads it, no question),
kept in the user's data dir (`~/.local/share/magic-sword-rpg/saves/`). Load (at the title and in the game) lists the
used slots newest first, Save (in the game, not while the party is down) all ten in order; each row its name, the
chosen one's picture of the view when saved, its map, game day and clock, play time, date saved and the party's
faces. Save asks the save's name (default the map and the date, or the slot's old name) and asks before overwriting a
used slot; after it the menu's main page again (Exit asks nothing). A broken file shows "Can't load" and can't be
chosen. Credits (plan [credits](../plan/solved/credits.feature.md)): a page of `content/credits.txt` (the team,
"inspired by Might and Magic", the assets from others with their authors and licences, the tools, the notice that names
and story are fictional), scrolled with Up, Down or the wheel; Enter, Escape or a click goes back. A plan that adds an
asset from someone else adds its line there.
Options (plan [graphics-options](../plan/solved/graphics-options.feature.md)) has three tabs, by a click, Q and E or Tab: Graphics (full
screen, resolution, brightness, UI scale, VSync, texture filtering off to 8x: the ground and walls seen aslant, Show
FPS: the frames a second in the view's top right corner, off by default, F3 in the game too), Sound (sound and music
volume), Controls (mouse sensitivity in free look, invert mouse, always run). Every quality setting to come gets
its row on Graphics. Apply takes the changes of all tabs, at once, and keeps the page open, Back drops what was not
applied; kept in
`~/.config/magic-sword-rpg/settings.ini`, command-line flags win. The UI scale (plan
[ui-scale](../plan/solved/ui-scale.feature.md)), 70% to 130%: the party bar, its messages and the buffs smaller or
larger. The screens get smaller with it; at 100% they fill the window's height already, so above that the bar grows and
they keep what is left over it (a little smaller, never over the bar). The menu, the creation and the loading screen
are never larger than at 100%.

The character's screen (plan inventory-screen; rework decided with the user 2026-12-12): a click on the selected character's portrait (or key I) opens it over the whole view, no world around it (MM's way; the user,
2026-12-14, plan [full-screen-screens](../plan/solved/full-screen-screens.feature.md)), the bar stays. MM7's layout: the grid on the left, a tall
paper doll panel on the right (a rendered room behind the figure), buttons under the grid: Stats, Skills, Inventory,
Exit. Info shows on a right-click only, MM6-8's way: no hover tooltips; the info box shows while the right button is held and goes on release (user 2026-12-13, plan
right-click-info). The paper doll is MM6's: no slot wells, a figure per portrait (the head matching the face), items drawn on
the body; armour looks the same on every figure (one base body, pose and proportions; not MM7's per-sex armour). The
bodies, items and room are rendered in Blender from one camera so the layers line up (`tools/paper_doll.py`). Drawn
back to front: the cloak and the ranged weapon (slung on the back), the figure, body armour, boots, gloves, belt,
amulet, helm, shield, the main-hand weapon held upright in the right fist (the fist drawn again over it); the figure stands relaxed, MM8's way (arms down, turned a little, the weight on one leg); rings are
too small for the body and stand in a column at the panel's right edge (MM shows none). Items drag with the pointer
(taken by the cell clicked) within the grid, onto the doll anywhere (to the item's slot; a ring to the first free
ring), off the doll by the topmost picture under the pointer (its pixel, not its box), onto a portrait (that
character's first free cell). A refused drop puts the item back and the message line says why (no skill, the rank too
low, the wrong slot, no room). A worn item dropped on a taken slot swaps (the user, 2026-12-14, plan
[inventory-ux](../plan/solved/inventory-ux.feature.md)): what is in the way (a two-handed weapon takes off the sword and the shield; a shield the
two-handed weapon) goes into that character's grid, first free cell each, not onto the pointer; no room for all of them:
refused, nothing changes. A potion dropped on the doll is drunk by that character (its effect, the potions table's
`effect` and `amount`: heal, cure_poison; might and resist for a time, [Alchemy](alchemy.md)), even when it does nothing now (MM's way); on
a portrait it goes into that character's pack. The dead cannot drink. Stats and Skills show their page in the grid's place (plans
character-stats-page, character-skills-page). A portrait shows that character. An Awards page (plan [awards-page](../plan/solved/awards-page.feature.md), MM's; the fourth button, key A): the character's
own knowledge (plan knowledge-per-person), the party's path (plan path-choice) and promotions, a heading per kind, each in the order earned; a
right-click on a row its longer text; a long list scrolls with the wheel. A quest done is awarded to all four (it shows in the [notes](#notes)), a
promotion to the one promoted (`content/tables/awards.tsv`; granted by the quest and promotion code; `honorary_*` to all four of a party without the class).

The Skills page (plan character-skills-page, MM6's look; user 2026-12-13): "Skills for Name" and the skill points in
a header, two panels: Weapons then Magic left, Armour then Misc right; each group a heading with "Level", then only the
skills the character knows (MM's way: unlearned ones hidden; a group with none its heading alone), the rank after the
name (none for normal), the level right. MM7's rule spends the points: a skill from level N to N+1 costs N+1 points, no
level cap (a rank caps only what a trainer teaches); a skill the points can raise now shows green, a click raises it,
else the message line says why ("Needs 5 skill points"). A right-click: the skill info box, on a teacher's or trainer's tile too
(the user, 2026-12-30; plan [skill-info-box](../plan/solved/skill-info-box.feature.md), MM8's): the name, what the skill
is, a line for what each rank does, and "Bonus: +5" when the level has one. A rank that needs a promotion first is orange,
one the character can never reach (the path chosen counts) red. No level, cost or next rank in it.

## An open chest

(Plan [chest-screen](../plan/solved/chest-screen.feature.md); the user, 2026-12-28: as in Might and Magic 6 to 8, the party chooses what to take and what
to leave.) The chest's wooden inside takes the whole view, the bar stays; the world stands still. Its things lie in a grid of a pack's
14 x 9 cells, the gold a heap of coins with its amount on it (three sizes: below 100, below 800, more).
* A click takes an item into the selected one's pack, else the next one's with room; the message line says who took it. Dragged onto a portrait: into that one's
  pack alone; dragged within the chest: moved. No room: it stays, and the message line says so. 1 to 4 and a click on a portrait select.
* The gold, clicked or dropped on any portrait, goes into the purse whole, less the hired help's share.
* Space takes everything that finds room, and closes the screen when nothing is left. Exit or Escape closes it; a thing on the pointer stays in the chest.
* The right button: the info box as in the inventory, an unidentified item identified by the selected one if they can.
* Nothing can be put in. The storage chest at home (plan [fort-buildings](../plan/solved/fort-buildings.feature.md)) is to use this screen with putting in allowed.
* Corpses keep the old way: gold and one item at once.

## Notes

The party's notes (the user, 2026-12-30; plan party-notes): one screen for the whole party, key N or the button beside the spellbook's, three tabs.

* **Who reads them**: a party with a conscious member who knows letters. Without: "Nobody here can read or write." Everything is noted all the same
  and shows once somebody learns letters. A quest given, met or done still says so once on the message line.
* **Quests**: the current ones, the bounties taken, the followers; the completed ones, the bounties' sum. They are not on the Awards page.
* **Potions**: each mix that worked, by anyone, a heading a rank. Explosions are not noted.
* **Trainers**: who teaches a rank (expert, master, grandmaster), noted when the party talks to them and they understand each other, also ranks no member
  can learn: "Ieva: expert Earth magic, in south-east Kernavė". The part of the town is worked out from its houses' doors. No knowledge, no `learn`, no
  guild memberships, no training halls.
