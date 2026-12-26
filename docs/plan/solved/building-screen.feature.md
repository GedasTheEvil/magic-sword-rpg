# The building screen: a picture of the inside, an action bar on the right

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-26, size L, needs nothing first.

## Idea

The user, 2026-12-26: the drawn house ("a child's drawing") of an empty house and a stable goes completely, and every
building's screen gets a new layout: a pre-rendered picture of the inside fills the main part, an action bar stands on
the right with Leave always at its bottom, and a text takes only the room it needs. Grilled the same day; everything
under Decisions is the user's word unless it says "agent's".

The user's mocks (not in git, only in the main folder): `docs/plan/screenshots/stable-UI-redesign.png`,
`tavern-UI-redesign.png`; the screens of today: `stable-placeholder.png`, `empty-house-placeholder.png`,
`tavern-window.png`. The mocks' pictures are cut from MM6 screenshots: they show the layout and the mood only. Never ship,
trace or rebuild them.

## Decisions

Layout:

* The picture fills the window from its left edge to the action bar, down to the party bar, no frame round it. The action bar is about
  37 canvas units wide (21 % of a 16:9 window), an iron band with rivets between the two. From its top: the building's
  name, the portraits (side by side, up to 3, the name under each, the picked one framed red), the buttons one below the other,
  Leave at the bottom, always there.
* The text box lies over the picture at its bottom left, on a field, as large as its text plus padding: at most 60 % of the
  picture's width, growing upwards to half its height, then it scrolls with the wheel (agent's numbers). No text, no box.
* No people in the pictures: the portrait says who is there. Animals may be (the stable's horses).

Text:

* On entering a building with people there is no text, and the first of them is picked. By themselves show only: "You don't
  understand Baltic.", "Members only.", and the greeting of those with more than one in their talk file
  (today exactly Vytenis, Daugirdas, Skirmantas, Mstislav, Konrad: Daugirdas' tells what the party must bring).
* Every other greeting shows on a click on the person's portrait. A topic's or quest's answer replaces it.
* The rooms' descriptions go. Nobody inside: "Nobody seems to be home". A stable without a ride today: "No coach leaves today.";
  with one: no text, the button says it. The Laumkiemis granary alone keeps a text of its own (the rats), and gets its own picture in plan building-pictures.
* The picture is always the inside, for an empty house too.

Buttons, from the top:

1. Paid services: food, a room, Trade, cure, heal, donate, steam bath, level training, ranks (expert, master,
   grandmaster), guild membership, hire, coach (the order within the group is the agent's).
2. "Learn skills", a submenu, only where something is taught: skills, tongues and knowledge (cartography, calendar, foraging, rune lore,
   letters, ...), for every teacher, not only shops. Not the ranks, not the membership.
   * Never greyed (the user's veto, 2026-12-26). With nothing left for the selected character it opens all the same: the text "I have
     nothing more to teach you", the buttons Back and Leave alone.
   * So a lesson they know, or their class cannot learn, has no button (agent's reading). One they cannot pay for or take right now
     stays, greyed, the price red or the reason as its title, as today.
   * Keys 1 to 4 and the portraits change the character inside the submenu too; it stays open, its list and text follow.
3. Quests, the finished ones last in this group.
4. Information: the topics.
5. Leave.

* This replaces plan [talk-tiles-order](talk-tiles-order.bug.md) (quests first): the user's new order.
* A submenu (Learn skills, Trade) shows only its own buttons, then Back right above Leave. Escape, Space, Enter and F: Back in
  a submenu, else Leave.
* Too many buttons: first slimmer ones (7 units high down to 5), then pages: "More (1/2)" as the list's last button, the
  wheel over the bar turns them too. Back and Leave are on every page.
* Trade: the wares (or the pack) cover the picture; the bar shows Buy, Sell, Identify, Repair (those the shop has), Back, Leave.

The agent's, open to change:

* A long title wraps to two lines, its button 7 high; a long building name wraps, then shrinks ("The bog iron digger's house").
* The picture covers its area at any window shape, cut at the edges, never stretched. One picture a place: no day and night, no animation.
* The FPS overlay goes to the top left while a building's screen is open: it would cover the name.
* The walker's talk box keeps its layout and takes the new order. The travel prompt and the rest screen stay.

## Plan

The picture first: show it to the user and wait for an OK on the style, it sets the one of all the others.

* **Renders**: `tools/blender/models/interiors.py` (a scene a function, its parts shared with the scenes to come: log walls, beams, floor,
  hearth, lamp) and `tools/interiors.py` (renders through `tools/render.sh`, `--only NAME`, `--sheet`), on the pattern of
  `paper_doll.py`. Reuse our models (`barrel`, `bench`, `market_table`, ...); furniture that is missing
  is built there. Warm light from a lamp, fire or window, dark corners, much detail near the eye.
* **Files**: `media/textures/interiors/<name>.png`, 1920 x 1080 (the area is 16:9 in a 16:9 window). Keep what matters inside
  the middle 65 % of the width (4:3) and 70 % of the height (21:9), and nothing important at the bottom left (the text).
* One picture only: `home_baltic`, the inside of a Baltic log house, the placeholder of every building (the user, 2026-12-26). Warm brown wood, not grey:
  it stands for houses new and old (plan [house-looks](../house-looks.feature.md)). The
  others: plan [building-pictures](../building-pictures.feature.draft.opus.md).
* **Table**: `buildings.tsv` gets a required `picture`, `home_baltic` on every row for now; `text` becomes optional and stays filled for the granary alone. An unknown or
  missing picture is a load error, so `make check` fails.
* **Rules** (`src/rules/talk_options.*`): the new order; a group per option; a `LearnMenu` option; `Learn` is a lesson or a
  membership by `isGuild` (`knowledge.cpp`). `talkGreeting` says whether it shows by itself.
* **Layout** (`src/core/dialog_layout.*`, GL-free): `buildingLayout` and `shopLayout` anew, from the area above the party bar in canvas units
  (they are no longer 160 x 100, centred), with the picture, bar, buttons, page, text box. `talkPages` stays for the talk box.
* **View** (`link_screens.cpp`, `shop_page.cpp`): draw it; delete `housePicture`. Only the open building's picture is
  kept in memory. `link_screens.cpp` is 747 lines already: a file of its own for the building screen is worth it.
* **Scenarios**: `tiles()` lists the submenus' buttons as not shown; lessons need `click tile learn` first. Fix the scenarios and
  play scripts that click by percent on this screen.
* **Tests**: the order and groups; which greetings show by themselves; the submenu, and with nothing left to teach; Back and Leave on every page; Vaidotas with
  two quests, calendar, membership and six topics; three people; 4:3, 16:9, 21:9 and UI scale 70 to 130 %: nothing overlaps, nothing
  below the party bar's top.
* **Docs**: design.md (People, "The building screen"; Links; Trade), ui.md (Talk tiles, Full screens, FPS overlay), glossary.md, where-is-x.md,
  testing.md. No save change.

## Play-test

* `bin/game --play tests/play/building-screen.txt`: Laumkiemis, by the stable. Go in: the log house's inside (every building's for now), "No coach leaves today."
  or the ride's button, Leave at the bottom right.
* The elder's house: two portraits, no text. Click Vaidotas: his greeting. His buttons in order; "Learn skills" opens the
  calendar with Back above Leave; Escape goes back. Learn it, or pick one who knows it: "I have nothing more to teach you",
  Back and Leave.
* The smithy: Trade covers the picture with the wares; Back shows it again.
* An empty house: its inside and "Nobody seems to be home". The granary: the rats' text.
* The drawn house is nowhere any more.
