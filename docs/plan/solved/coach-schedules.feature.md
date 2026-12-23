# Coach schedules: the day of the week decides where the coach goes

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-22, size S, needs [weekdays](weekdays.feature.md), [coach-medvegalis](coach-medvegalis.feature.md) first.

## Idea

Today a stable sells every route it has, every day. The user, 2026-12-22: one stable per town, its destination changes
with the day of the week, as in Might and Magic 6 to 8. **The schedule is not listed anywhere**: the player finds it out
by coming back (the game keeps small secrets, design.md Items, Unidentified items).

## Plan

* `buildings.tsv`'s `coach` route gets its weekdays at the end, digits 1 to 7 (plan weekdays, 1 First Day):
  `REGION STABLE DAYS GOLD WEEKDAYS`, `pagirys laumkiemis_stable 1 20 1357`. Required, so no route is daily by mistake.
* A stable goes to at most one place a day: two routes of one stable sharing a weekday are an error in the table.
* The stable's screen (`LinkScreens::addCoaches`) has one tile, today's, by the clock's day. A day with none: no tile,
  the text says "No coach leaves today." and no more: not when the next one goes, nor where to.
* No text, tile, tooltip or note lists the days or another destination; a refusal for gold stays as it is.
* The days (the agent's, shown to the user):

  | Stable | To | Weekdays |
  |---|---|---|
  | Kernavė | Pagirys | 1, 3, 5, 7 |
  | Kernavė | Medvėgalis | 2, 4, 6 |
  | Laumkiemis | Kernavė | 1, 3, 5, 7 |
  | Medvėgalis | Kernavė | 2, 4, 6, 7 |

* **The seventh day (Sunday) is a day off for the coaches of Slavic and Germanic towns** (the user, 2026-12-22). The
  three stables above are Baltic: they run. The rule is for the later towns (plans order-town, slavic-town); `mapcheck`
  or the table's reader refuses a 7 in a region whose faction is `germanic` or `slavic`, once regions have one (plan
  reputation); until then only design.md says it.
* `bin/mapcheck`'s way back stays: a coach back on some day.
* Unit tests: today's route for each weekday, Medvėgalis' none on the first, the table's errors (no days, an 8, a day twice, two
  routes on one day). The scenario `coach` starts on day 1, a third day: the ride to Kernavė still runs, and the tile
  there is Medvėgalis' then (refused for gold as before).
* design.md (Walking and the coach) says it; the stable's building texts name no destination.

## As built

* The agent's choices where the plan left it open:
  * "No coach leaves today." replaces the stable's whole text: the texts speak of a wagon ready to go.
  * A ride locked by a quest (plan travel-locks) on its day shows the same: no tile, the same line.
  * Two rides of a stable sharing a weekday are an error also when a quest locks one.
* `CoachRoute::weekdays` (bits, `weekdayOf`'s numbering) and `coachOn` (the day's ride); the screen reads the game's
  clock (`LinkScreens::setClock`). Nothing new is saved.
* The building texts of Kernavė's and Medvėgalis' stables lost their destinations.
* Sunday off for Slavic and Germanic towns: design.md only, as the plan says.
* Tests: `tests/unit/travel_test.cpp` (the shipped week, the table's errors), scenarios `coach-schedules` and
  `coach-schedules-none`; `coach` and `coach-medvegalis` start on `day 1` and `day 2`.

## Play-test

* `bin/game --play tests/play/coach-schedules.txt`: at Kernavė's stable, 300 gold, a Third Day, 23:00. Space: one tile,
  Pagirys. Leave, rest till the next day (R), Space: one tile, Medvėgalis.
* `bin/game --play tests/play/coach-schedules.none.txt`: Laumkiemis' stable on a Second Day: no tile, "No coach leaves
  today."
* Nothing on the screen says when any other coach goes.
