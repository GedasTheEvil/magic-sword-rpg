# Calendar and rest: rough time for all, exact dates with the calendar knowledge

Status: draft 2026-12-15, size L, needs [time-of-day](time-of-day.feature.draft.opus.md), [knowledge](knowledge.feature.draft.opus.md) first.

## Idea

From the user (2026-12-15): two ways to tell the time.

* **Rough time**, for every party, needs nothing: the month and the part of it (early, middle, late), no day number,
  no year; the part of the day (dawn, morning, noon, evening, dusk, night), no hours.
* **Exact time**, with the knowledge **calendar** (the Christian reckoning; plan knowledge): the day, the month, the
  year, hh:mm.

A rest screen, as in Might and Magic 6 to 8, shows the time in the party's mode, and rests or waits.

## Plan

* **The calendar** (GL-free, `world/`, on time-of-day's game clock): the real months and their lengths, no leap years
  (implementer's choice). A new game's start date: late spring, a year around 1250 AD (implementer's choice; the year
  shows only in exact mode).
* **Month names**: Lithuanian month names in English, a little funny, the same in both modes:

  | Month | Lithuanian | In game |
  |---|---|---|
  | January | Sausis | Of Dryness |
  | February | Vasaris | Of Summer's Herald |
  | March | Kovas | Of Rooks |
  | April | Balandis | Of Doves |
  | May | Gegužė | Of Cuckoos |
  | June | Birželis | Of Birches |
  | July | Liepa | Of Linden |
  | August | Rugpjūtis | Of Rye Reaping |
  | September | Rugsėjis | Of Rye Sowing |
  | October | Spalis | Of Flax Shives |
  | November | Lapkritis | Of Falling Leaves |
  | December | Gruodis | Of Frozen Ruts |

  The user put Liepa at June; Liepa is July and Birželis June (fixed above). The wording is the implementer's to
  polish; it is table data (`content/tables/months.tsv`: id, Lithuanian, in game, days).
* **Rough time**: the month in three parts (days 1 to 10 early, 11 to 20 middle, the rest late): "Early, Of Rye
  Sowing". The day in six parts: dawn, morning, noon, evening, dusk, night; the bounds follow the day's sunrise and
  sunset (dawn about an hour round sunrise, dusk round sunset; the exact bounds are the implementer's choice).
* **Exact time**: "14 Of Rye Sowing 1251, 17:42" (implementer's format).
* **Seasons**: four (spring March to May, summer June to August, autumn September to November, winter December to
  February), named on the rest screen. The sun follows the date: sunrise, sunset and the sun's noon height change
  over the year as at about 55° N (around 4:45 to 22:00 at midsummer, 8:40 to 16:00 at midwinter). This replaces
  time-of-day's fixed 6:00 to 18:00 path; the dawn and dusk colours stay. A seasonal look (snow, bare trees) is not
  in this plan: a follow-up draft.
* **The sundial**: time-of-day's HUD clock becomes a sundial next to the minimap: rough mode shows the sun's (or the
  moon's) place only; exact mode adds hh:mm (as a tooltip or a line, implementer's choice, [ui.md](../ui.md) look).
  A click on it opens the rest screen.
* **The rest screen** (key R, or a click on the sundial; a full screen as plan
  [full-screen-screens](solved/full-screen-screens.feature.md) makes them; the world paused): the date and time in
  the party's mode, the season, the food left. Buttons:
  * **Rest** (everyone): 8 hours; health and mana back to full for every character not dead (implementer: which
    conditions a rest clears, as MM). Costs food.
  * **Wait 1 hour** and **Wait until dawn**: only with calendar; hidden without it.
  * While resting or waiting the clock runs fast on screen (the sundial turns), then the screen stays open.
* **Food**: a party count (`Party::food`), shown on the rest screen (and the party bar if there is room). A rest costs
  1 food per character (implementer's choice, balance later); without enough: refused, "Not enough food.". A new
  party starts with some (a few rests); more comes with plan [village-shops](village-shops.feature.draft.opus.md)
  (the tavern sells it), not this plan. Waiting costs no food.
* **Safe only**: no rest and no wait with a hostile monster near (in view or within a radius, implementer's choice):
  refused, "There are enemies nearby.". No random attack during rest.
* **The knowledge**: `calendar` in `knowledge.tsv`, taught by monks; to talk to a monk the party needs Latin or
  Germanic (plan [languages](languages.feature.draft.opus.md); not a dependency of this plan). For the test, a teacher
  in Laumkiemis.
* Scenario / play-script commands: `date DAY MONTH YEAR` (time-of-day has `time HH:MM`), `food N`.
* docs: design.md Time (written 2026-12-15), glossary rows (sundial, rough time, rest, food), testing.md (commands).
* Unit tests: date from minutes (month lengths, year turn), rough parts at their bounds, sunrise and sunset at
  midsummer and midwinter, rest heals and costs food, refused without food and with an enemy near, the wait buttons
  hidden without calendar, wait until dawn lands at the day's dawn.

## Play-test

* `bin/game --play tests/play/calendar.txt` (village, evening, some food, no calendar): the sundial shows the sun low.
  Press R: rough date ("Late, Of Cuckoos"), "evening", only Rest. Rest: the clock runs 8 hours, health and mana full,
  food down.
* `tests/play/calendar.knows.txt` (with calendar): R shows the exact date and hh:mm, Wait 1 hour and Wait until dawn
  work.
* Near a monster: R, Rest: refused with the reason.
