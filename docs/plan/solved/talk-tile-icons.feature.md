# Talk tile icons: quest and coin, paid tiles with price and state

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs [talk-tiles-fit](talk-tiles-fit.feature.md) first.

## Idea

Grilled with the user (2026-12-20). A talk's tiles are text only: a quest looks like a topic, and the paid tiles do
not say what they cost or whether the selected member can take them ("Train a level" says neither: "not really
good", the user). Icons mark what a tile is; the paid tiles name their price and state.

## Plan

### Icons

* Which tiles: **Quest** a quest icon; **coin** on the tiles that spend gold on the click: Learn (and Join), Train,
  Buy food. None on Topic, Trade (it opens the shop page, spends nothing), Leave, Back, More; shop page tiles
  (Buy, Sell, Identify) none.
* Quest: **one icon** for every step (Offer, Waiting, Ready, Done; a done quest keeps its tile and its icon). It says
  "this is a quest", not where the party is with it.
* Place: at the tile's **left, about a capital letter's height** (`ui::iconWell`), the text centred in the rest. The
  layout's width measure (talk-tiles-fit) counts the well.
* Full colour on Linen and Red tiles in every skin; on a Disabled tile the grey copy (as the spell icons').
* A coin only on a tile that can be paid now or is refused for gold alone (see below); refusals that are not about
  gold show no coin.

### Art: modelled and rendered

* `tools/blender/models/ui_icons.py` (Blender 5, docs/modeling.md): a **single gold coin** tilted to show its rim,
  a simple stamp (cross or sun); a **rolled parchment scroll with a red wax seal**. Not exported (no glb/MD3).
* `tools/ui_icons.py`: renders each headless in Blender 5, orthographic camera, 3/4 view, soft key light,
  transparent background, 128 x 128.
* **One file per icon**: `media/textures/ui/icons/coin.png`, `media/textures/ui/icons/quest.png`; `icons` a new
  media group (development.md Media groups, `tools/media_check.py`); later icons go there too.
* The HUD's painted coins (`ui/hud_icons.png`) stay; using the rendered coin there is not this plan.

### Paid tiles: price and state

All follow the **selected** party member and change at once when another is picked (1-4, party bar). Only the tile
that can be paid now is clickable; the others are `TileStyle::Disabled`, a click does nothing, and the refusal is the
tile's text (no hover message needed). A red price: the purse is short.

| Tile | Can | Refused |
|---|---|---|
| Train | coin "Train to level 3 for 100" | gold short: same text, disabled, price red, coin; experience short: "1855 XP needed for level 4" (the XP still missing), disabled, no coin; at the master's cap: "Can't train above level 10", disabled, no coin; not conscious: "Eglė cannot train now", disabled, no coin |
| Learn | coin "Learn Cartography for 500" | known: "Eglė knows Cartography", disabled, no coin; gold short: same text, disabled, price red, coin; not conscious: "Eglė cannot learn now", disabled, no coin |
| Join | coin "Join the Guild of Fire for 50" | a member: "Eglė is a member", disabled, no coin; gold short: as Learn; not conscious: as Learn |
| Buy food | coin "Buy food for 12" (the "(12 gold)" goes) | gold short: same text, disabled, price red, coin |

* Rules (GL-free): titles and states from `canTrainLevel` (training.h), `canLearn` (knowledge.h), the meal price
  (shops.h); `TalkOption` gains what the view needs (icon kind, enabled, the price's place for red, or a split title)
  and `talkOptions` takes the selected member. Unit tests per row of the table.
* **New rule**: `canLearn` refuses a member who is not conscious (a new `LearnCheck`), as Train does; learnText's
  line for it. Unit test.
* `trainText`/`learnText` message lines after a click stay as they are; `TRAIN_TITLE` and `foodTitle` change.
* The greeting's offer lines (trainOffer, learnOffer) stay.
* Scenarios: the training-hall and village-shops/teacher scenarios get `shot`s of the new tiles (can, gold short, XP
  short, cap, known, unconscious); a quest giver's shot for the quest icon (village-quests). Update their `expect`s
  that name old titles ("Train a level", "Buy food (N gold)").
* docs/ui.md (talk tile icons, the icons group), design.md (training hall, teachers, food tile lines), glossary rows
  "talk option" (icons, disabled paid tiles).

## As built (2026-12-22)

Plan skill-teachers came after this draft; the current code decided:

* Its "Learn Mace (100 gold)" tiles (a skill, `TalkOption::Kind::Skill`) follow the Learn row: "Learn Mace for 100" at
  the learner's own haggled price, "Egle knows Mace", "Egle cannot learn now"; one refusal more, a guild's: "Egle is not
  a member", greyed, no coin. A skill the class cannot learn stays unlisted.
* `talkOptions` took the selected member and the view rebuilt the tiles on 1 to 4 and a portrait's click already.
* A greyed tile does nothing in `act` (rules), so the message line's refusals no longer show from a tile; the texts stay.
* Not conscious, on a Join tile: "Egle cannot join now" (the table said "as Learn").
* The unconscious titles are rules and unit tests only: the game refuses to select someone who is not conscious
  ("Bruno is Unconscious") and moves the selection off one who falls, so no play-test or shot can show them.
* `textures/ui` stays ungrouped: its folders are the skins, which repeat names, so `icons/` is listed in development.md
  beside them, not in `media_check.py`'s GROUPS.
* The training-hall and village-shops scenarios are parked in `solved/`, with no old title in them: the new shots are in
  `tests/scenarios/solved/talk-tile-icons.txt` and `talk-tile-icons-tavern.txt`.

## Play-test

* `bin/game --play tests/play/talk-tile-icons.txt`, F, Gedgaudas: 1 "Train to level 2 for 50" with a coin; 2 "1000 XP
  needed for level 2", greyed, no hover, a click does nothing. Train 1 to level 10: "Can't train above level 10".
  Then 4: train once, the next price is red, the coin grey.
* There, Vaidotas: his quest has the scroll, his topics none. More: "Join the Guild of Fire for 50"; 4: "Eglė is a member".
* `bin/game --play tests/play/talk-tile-icons.tavern.txt`, F, Eitvilas, More: "Learn Cartography for 500"; 2: "Rūta knows
  Cartography". Buy it with 1; then Rimgailė: "Buy food for 8", greyed, the 8 red.
* `bin/game --play tests/play/talk-tile-icons.quest.txt`, F, Žieda: her quest keeps the scroll before, during and after.
