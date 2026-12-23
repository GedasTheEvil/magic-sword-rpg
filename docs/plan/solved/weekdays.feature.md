# Weekdays: seven named days

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-22, size S, needs nothing first.

## Idea

The calendar (plan calendar) has days, months and years, no weekdays. The user, 2026-12-22: seven weekdays. First use:
[coach-schedules](../coach-schedules.feature.md).

## Plan

* `world/calendar.*`: `weekdayOf(int gameDay)`, 0 to 6, from the clock's day alone (the days before day 1 too), in an
  unbroken row over months and years. Day 1, 25 May 1250, is the third day (a Wednesday, as in the real, Julian year).
* Names in a table `weekdays.tsv` as months.tsv has them, the same way: the Lithuanian names in English (the agent's
  default; pirmadienis is "first day"): First Day, Second Day, Third Day, Fourth Day, Fifth Day, Sixth Day, Seventh Day.
* Shown with the knowledge calendar only: the exact date begins with it ("Third Day, 25 Of Cuckoos 1250, 17:42"). The
  rough time stays without a day (design.md Time): a party without the calendar does not know it, and nothing says so.
* Scenario and play scripts: a setup command `day N` (the clock's day, 1 a new game's first; docs/testing.md), and
  `weekday` for `expect` (1 to 7). The coach plan's play-test needs it.
* Nothing saved: it follows from the clock.
* Unit tests: day 1, a week on, over a month's and a year's end, a day below 1; the exact text has it, the rough not.
* The longer text fits wherever `timeText` is drawn (the rest screen, the sundial's box): a shot.

## As built

* `weekdayOf` and `START_WEEKDAY` in `world/calendar.*`; names in `content/tables/weekdays.tsv` (ids monday to sunday,
  `parseWeekdays`). `exactDate` and `timeText` take the weekday table; both the rest screen's date line and the
  sundial's box begin with the weekday.
* Scenario `day N` (N 1 or more; the agent's choice: no days before the start from a script) sets the date of that day,
  so the later of `day` and `date` wins; field `weekday`, 1 to 7.
* Scenarios `weekdays`, `weekdays-long` (the longest names), `weekdays-rough`; unit tests in `calendar_test.cpp` and
  `scenario_script_test.cpp`.

## Play-test

* `bin/game --play tests/play/weekdays.txt`, a party with the calendar: right-click the sundial, the date starts with
  Third Day. Rest over midnight: Fourth Day.
* The same start without the calendar (`tests/play/weekdays.rough.txt`): the rough date as before, no weekday.
