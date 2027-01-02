# People

Part of the [design](../design.md): the people's tables, the building screen, portraits, walkers, guards; hired help and quest followers.

Plans village-npcs and village-walkers (2026-12-14; the agent's choices, open to change). MM's people: the ones inside
a building show on its screen, walkers go about a region's street. Names Lithuanian in sound and our own (the elder
Vaidotas, the herb woman Žieda, the smith Tautvydas, the tavern keeper Rimgailė, ...; [game-lore.md](../game-lore.md#the-first-village)).

## Tables

`buildings.tsv` (id: a door's `screen`, its name, the text before anyone is picked, all that shows with
nobody inside: the granary) and `npcs.tsv` (id, name, role, the right-click's info, portrait, building or none, talk,
and a walker's model, texture, height, facing and pace). What a person says: `content/talk/<talk>.txt`, plain lines:
`greeting`, `line` (a pool, one at random: the nameless villagers share one file) and `topic ID TITLE`, each followed
by its text; quests and shops add their tiles there. A `needs` line right under a greeting or a topic gates it (plan
talk-options): `needs quest:ID` (given), `quest:ID:done` (rewarded), `turn:ID` (a story turn reached, plan saturn-signs), `item:ID` (a member carries it), `follower:ID` (the person follows the party); a gated greeting
replaces the plain one while it holds (the first that holds). `admit GATE...` lines (plan kernave-duke) put a person
behind a door keeper: they show on their building's screen only while every gate of one `admit` line holds (the duke
Vytenis: `admit item:invitation_letter`, `admit quest:answer_call:done`; his steward Daugirdas, alone on the screen
otherwise, turns the party away).

A door in reach names its building on the message line: "The boyar's terem: Space to enter" (plan
[door-prompt-names](../plan/solved/door-prompt-names.bug.md)); the held right-click too: "Door to the boyar's terem".

## The building screen

**The building screen** (full screen; the user, 2026-12-26; plan [building-screen](../plan/solved/building-screen.feature.md)). Left a rendered
picture of the building's inside (`buildings.tsv` `picture`), from the window's edge to the action bar and down to the
party bar; nobody is in it, the portraits say who is there. Right the action bar behind an iron band: the building's name, its people's
portraits side by side, their names under them, the buttons one below the other, Leave always at the bottom.

## The insides

**The insides** (plan [building-pictures](../plan/solved/building-pictures.feature.md); the list and the grouping are the
agent's choice): a trade's picture is told from another's at a glance, and the people by how they build. The user,
2026-12-26: Balts and Slavs are equally well off, both above poverty, the Germans may be a bit richer. The higher the status, the
better the room and its floor: clay in the common people's homes, of every people, and in every stable (tiles or boards there never: the horses would not like them); tiles or boards may lie in shops;
boards, tiles or brick in the halls of the duke, the boyar and the bajoras; tiles or brick in churches. It is a fantasy game, not a history lesson: colour and mood come first.

| Kind | Pictures (`buildings.tsv` `picture`) |
|---|---|
| Homes, and every house with no picture of its own | `home_baltic` (brown logs, open hearth), `home_germanic` (dark timbers and lime, brick fireplace), `home_slavic` (yellow logs, whitewashed stove) |
| Trades, one a people | `stable_`, `tavern_`, `smithy_`, `store_` with `baltic`, `germanic`, `slavic` |
| Churches, temple, baths | `church_planks` (Kernavė), `church_brick` (Ritterburg), `church_domes` (Belozersk); `temple_baltic`; `pirtis`, `banya` |
| Guilds, both of a school share one | `guild_fire`, `guild_air`, `guild_water`, `guild_earth`, `guild_body`, `guild_spirit`, `guild_mind` |
| Halls | `hall_duke`, `hall_chief`, `terem`, `hall_commander` |
| Of their own | `granary`, `herb_house`, `charm_house`, `scriptorium`, `drill_hall`, `steward_tent`, `training_tent`, `cave_cell` |

The first person inside is picked, and nobody speaks by themselves, but for a refusal ("You don't understand Baltic.",
"Members only.") and those with more than one greeting in their talk file (the rulers and the duke's steward: it tells
what follows from what the party did). A click on a portrait picks that person and shows their greeting. What is said stands in a box
over the picture at its bottom left, as large as the text needs, at most 60 % of its width and half its height, then the
wheel scrolls it. Nobody inside: "Nobody seems to be home."; a stable with no ride today: "No coach leaves today."; the
Laumkiemis granary has a text of its own. A right-click on a portrait: who they are.

The buttons, in one order for everyone:

1. the paid services: food, a room, Trade, cure, heal, donate, a steam bath, training, ranks, a guild's membership,
   hire, a coach;
2. **Learn skills**, where a skill, a tongue or a knowledge is taught: a submenu with the lessons the selected character
   does not have and their class can learn. Never greyed: with none left the person says "I have nothing more to teach you.";
3. quests, the finished ones last;
4. topics; then Leave.

A submenu (Learn skills, Trade) shows its own buttons alone, Back right above Leave. Escape, Space, Enter or F: Back in a submenu,
else Leave. Too many buttons get slimmer, then go on pages: "More (1/2)" under the list turns the page (the last back to
the first), the wheel over the bar too; Back and Leave are on every page. The page stays while its buttons are taken;
another person starts at the first.

The walker's talk box keeps its own layout, with the same buttons in the same order: four slots to a row, a title too long for one takes
two (to the next row when its row has one left), at most two rows, then pages (plan talk-tiles-fit).

Icons (the user, 2026-12-20; plan [talk-tile-icons](../plan/solved/talk-tile-icons.feature.md)): a quest's tile has a
sealed scroll, the same at every step, done too; a tile that takes gold on the click (Learn, Join, a rank, Train, Buy
food) a gold coin and its price ("Learn Cartography for 500"). A paid tile follows the selected character and can be clicked
only when it can be paid now; else it is greyed and does nothing: short of gold alone, the coin stays and the price is
red; for any other reason no coin, and the title is the reason ("Egle is a member", "Egle is not a member", "Egle cannot
learn now"). Topics, Learn skills, Trade, Back, Leave, More and a shop page's tiles have no icon.

Kernavė's Baltic district (plan kernave-shops; names the agent's choice): the innkeeper Aldona, the trader Saulius,
the smith Kęstas; in the lanes Ramunė, the boatman Tauras and old Jūratė.

Kernavė's districts (plan [kernave-districts](../plan/solved/kernave-districts.feature.md); names and trades are the
agent's choice): the Germans Wendel (merchant), Hartwig (master at arms), the cooper Jost and the baker Mechtild; the
Slavs Radko (fur trader), Milena (interpreter), the miller Zhdan and young Zlata. The townsfolk and the two traders speak
only their district's tongue (a trader knows the Olden tongue's basics: trade at 30 % worse prices, no talk); Hartwig and
Milena speak the Olden tongue too. The church has its priest, Father Dietmar
([Church and temple](travel.md#church-and-temple)).

## Portraits

**Portraits** of the people: `media/textures/npcs/<id>.png`, the party portraits' look (MPFB busts from
`tools/blender/models/villagers.py`, `tools/portraits.py --npcs`), villagers' clothes: the men in white linen shirts.
Every new NPC's portrait (the user, 2027-01-02, plan family-easter-egg; the older ones stay until redone; how: [modeling.md](../modeling.md#a-new-npcs-portrait)):

* **The head turned a little**, each another way: up to about 14 degrees aside, 6 tilted or nodding. Only the party's portraits must look straight
  at the viewer. The eyes stay on the viewer.
* **A place behind them**, not one flat colour: the inside of their building (`media/textures/interiors/`), the doll's room, outdoors a picture
  from the game (`media/textures/scenes/`). A little blurred, darker than the face.
* **Eyes with a pupil**, a soft light, room above the hair.
* **Age by the face**: a child's has no grown man's skin, no painted lashes and no smile folds.
* A walker looks like its portrait: same head, hair and beard.
* A real person as a model: their photos stay out of the game and the repository, no surname, no age; they (for a child, a parent) have the last word on the face.

Only essential people (quest givers) need a face of their own (the user, 2026-12-28). Anyone else can reuse somebody
else's (`npcs.tsv`, `portrait`): the same people, sex and about the same age, if possible not from the same town.

## Walkers

**Walkers** (plan village-walkers): MPFB villagers (`tools/blender/models/villager.py`) with a walk and an idle
clip. Each walks to a random point within its radius of its place (or along its path's points, there and back) over
the walkable grid (the monsters': no deep water, no steep slope, round the houses), stands 4 to 8 s, walks again. The
party or another walker within 0.6 m in front of it stops it; after 3 s waiting it gives up that goal. It blocks the
party (a box, never stood on). Space or F within 2.5 m (and 60 degrees of the look), or a click on one in reach, opens
its talk box over the view (its portrait, name, greeting, topics); it turns to the party. Attacked, they all turn
monster (Combat, Monsters' temper); clips `att` and `die` for it. Not yet: day and night (plan time-of-day), walkers
fleeing monsters.

## Village guards

**Village guards** (plan [village-guards](../plan/solved/village-guards.feature.md); the user, 2026-12-20: a Baltic village's are
hunters with a bow, an axe and fur armour): in Laumkiemis Norbutas stands on the west road, Dargis on the track east,
Gintaras walks the street. Walkers like the others, one talk file for the three. Attacked, they shoot, come nearer and strike
with the axe: stronger than the party at the start. They do not help against monsters yet.
Two more keep the hill fort Ąžuolkalnis (plan [fort-guards](../plan/solved/fort-guards.feature.md)): Skomantas walks from the fort to
the village well and back, the archer Vykintas stands in the fort by his target; a tent there is theirs. The big one with the red pennon is Gedgaudas', who trains
levels (plan training-tent; [party.md](party.md#levels-at-a-training-hall)), two practice posts and the spears before it. **Practice** (plan archer-practice, the user 2026-12-26: "sometimes attacks it,
sometimes stops"; numbers the agent's): his `walker` line names the target (`practice X,Z`: a decor there, a clear line of flight, an archer
by his npcs.tsv `fights`; the checker looks). He shoots 3 to 6 arrows, 1.5 to 4 s apart, stands easy 20 to 40 s, and again. The arrows stick in
the face for 20 s; they are for the eye and the ear alone, harm nobody and are not saved. He holds his shot while the party or a
walker is within 1.2 m of the line, lowers the bow when talked to, and attacked fights as the other guards do. Other work at one's place
(a smith at the anvil, a wood chopper, guards sparring) can follow with the same state (`WalkerState::Act`); each needs its clip.
Medvėgalis has seven, the bajoras' warriors (plan [medvegalis-fort-life](../plan/solved/medvegalis-fort-life.feature.md)): two at the
fort's gate, one walking along its wall, two before the hall, one at each gate of the bailey. They speak Baltic, let everybody pass as the
bajoras told them, and fight as Laumkiemis' guards do.

## Hired help

Plan hirelings (the slots, the pay and the followers are the user's, 2026-12-20; the numbers and the rest the agent's,
open to change). `hirelings.tsv`: a profession's fee, share and work; a person works as it when their talk file has a
`hire PROFESSION` line. Rules: `src/rules/hirelings.h`.

| Profession | Fee | Share | Work |
| --- | --- | --- | --- |
| cook | 150 | 2% | a rest eats 1 food less, never below 1 |
| guide | 250 | 3% | a journey on foot takes 2 days less |
| craftsman | 250 | 3% | Repair +5 |
| scholar | 300 | 4% | Identify item +5, Learning +1 |
| trader | 350 | 4% | Merchant +5 |
| healer | 400 | 5% | Heal (level 5, expert) on the one worst hurt, once a day |

* **Hiring:** a tile in their talk, the fee and the share in the greeting. Refused with two hired or too little gold.
  They leave their place at once. Nobody who gives or ends a quest or keeps a shop is for hire (checked at the start).
* **Pay:** the fee once, then the share of the gold found on corpses, both slots' added, rounded up, never over half.
  Quest rewards and sales pay no share. The message line names it: "7 gold from the Rat, 1 of it to the hired help".
* **Work:** a skill's levels go to all four, also to one who does not know the skill (at normal rank). Two of a
  profession add up. A rest never eats less than 1 food, a journey never takes less than a day; a coach keeps its
  time.
* **The bar:** their portraits, the quest followers' after them (the user, 2026-12-28), smaller, left of the party's, the third and fourth a row higher; in a 4:3 window above the bar's left end, hidden while a
  screen is open. A click: the healer heals (greyed until the next day), another says what they do. A click on a follower talks to them, not with
  enemies near; they cannot be sent home. A right-click on a hired one asks whether to send them home; then they stand at their old place again. The fee is not paid back.
* **Quest followers:** in a talk file, right under a topic: `follow ID` makes a person join, `stays ID X Z` leaves them
  at that place of the map for good, `needs follower:ID` gates on them. "Following: ..." stands in the quest log
  (Awards page). `price GOLD` beside `follow` is what it costs ("Hire Eckart for 800"); `keeps BUILDING NPC` (plan fort-buildings) sends the speaker to keep that building of the
  fort as that `npcs.tsv` row, `takes ITEM` is a gift the party gives for it; `needs away:ID` gates on a person who follows, is
  hired or stays somewhere else. A quest's `joins NPC` does the same from its reward on. First use: the steward Mantrimas
  ([Quests](quests.md), The steward). One a quest `escort`s (plan bandit-lair: Jogailė) joins only while it is open, also out of a dungeon's cell, a building
  screen on a door in its wall (`door SECTOR EDGE screen ID`).
