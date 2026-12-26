# Scenarios click a talk tile by its name

Status: solved 2026-12-24. Was: draft 2026-12-24, size S, needs nothing first.

The game does not change and the scenario parser's unit tests cover the new command: may be implemented without the
user.

## Problem

Scenarios pick a talk tile by its place in percent of the window: `click 53.8 69`
(`tests/scenarios/solved/promotion-quests-sorcerer.txt:15`). The 41 kept scenarios have 68 such clicks in 28 files, most of
them on talk tiles; nothing in the script says which tile is meant. A tile more, another order or a second page moves
them. errand-gifts, alchemy-master and coach-schedules each had to correct a click in a scenario of another plan, and
the queue asks for a new order (quests and services first, `tmp/queue-notes.md`), which moves most of them at once. A
click that lands on the wrong tile shows up only when a later `expect` happens to notice it.

## Plan

* A run command `tile NAME`: clicks the shown tile whose title is NAME (the whole title, case ignored) or whose id is
  (`TalkOption::id`, `src/rules/talk_options.h`: a quest's or topic's id). On another page: the wheel's page change
  first, as a player does it. None or two that match: the line fails and lists the titles there.
* It pushes a real click on the tile's middle, so hit test and page logic stay under test. The rects come from the
  layout the screen uses (`ui::talkOptionAt`'s `TalkLayout`, `src/game/link_screens.cpp`), handed over in
  `Scenario::View`; also for the shop page's Buy, Sell and Identify, and the travel prompt.
* Move the talk clicks of `tests/scenarios/*.txt` to it. Keep clicks that test the layout itself, and those on items,
  the paper doll and the party bar. Leave `tests/scenarios/solved/` alone: history.
* The rows docs/testing.md asks for (its unit test fails without them), with the advice: a tile by `tile`, never by
  its place.

## Must not change

The old `click`; the ticks a click takes.

## Check

* `scenario_script_test.cpp`: the parse, a name with blanks, an empty one refused.
* One scenario that opens a person with two pages and picks a tile on the second by its name; every moved scenario
  passes.

## Saves

Fixing clicks in foreign scenarios for every plan that gives a person one more tile: the coming quests, trainers,
guild ranks and towns. Do it before the new tile order, or right after it.

## Risk

Low. A title that changes breaks the line, with a clear message: use the id where there is one.

## Done

* As planned, and: a person on a building's screen is a tile too (by id or name), a service has a name of its own
  (`trade`, `steam`, `heal`: its title holds the price), a kind before the id where two are alike (`topic:steam`,
  `service:steam`, Kernavė's pirtis).
* A `click` that lands on a tile prints `WARN` at the run's end with the `tile` line to write; no failure.
* 51 clicks in 27 kept scenarios moved with that list; `tests/scenarios/tile-by-name.txt` picks a tile on a second page. All
  shots as before, but where the pointer's place shows (a ware under it).
