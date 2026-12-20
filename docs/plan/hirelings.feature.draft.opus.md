# Hired help: two hirelings with profession bonuses, quest followers

Status: draft 2026-12-20, size M, needs nothing first.

## Idea

The user, 2026-12-20 (grill on the Missionary's promotions): hired help, Might and Magic's way. People the party hires
follow it and help: skill bonuses, a spell they cast, more food, faster travel. The fort's church (plan
[fort-church](fort-church.feature.draft.opus.md)) needs craftsmen walked to its site, so quest followers come here too.

## Plan

* **Two hireling slots** (the user): their portraits in the bar beside the party's (smaller). A hireling: a person
  (`npcs.tsv`, a walker or someone in a building) with a profession and a fee.
* **Pay, MM's way** (the user): a one-time hiring fee, then a share in percent of the gold the party finds (looted
  corpses, chests; not quest rewards or sales); the shares of both slots add up. The message line names the cut.
* **Professions:** a table `hirelings.tsv` (id, name, fee, share, bonus): a skill bonus (a smith: repair, a scholar:
  identify item, learning), a spell they cast once a day (a healer: heal; a click on the portrait), food (a cook:
  a rest eats less), travel (a guide: travel between regions takes fewer days, once travel exists), prices (a
  trader: merchant). A first set of four or five; more come with the towns. Agent's choice of numbers, MM's spirit.
* **Hiring:** a person's talk offers "Hire" when they have a profession (a `hire PROFESSION` line, as `teaches`):
  the fee and the share shown; refused with both slots full or the gold short. The walker leaves the street.
* **Dismiss:** a right-click on the portrait offers it; the person goes back to their place (a walker to their spot).
* **Quest followers** (the user): no limit, no bonus, no share. A quest step makes one follow (`follow NPC` in a
  quest's reward or a talk line) and another drops them at their place ("Hans the stonemason stays at the site").
  Not in the bar: a "Following: ..." line on the party screen (or a stack of small icons), agent's choice.
* **Save:** the slots, the followers, the people gone from their places: a new tag, empty for old saves.
* Unit tests: the fee, the share of a loot, two slots full, the bonus applied and gone on dismiss, a follower
  dropped at its place, an old save.

## Play-test

* A play script in Laumkiemis with gold: hire a person with a profession (a test row), their portrait shows; loot a
  rat: the share is taken; dismiss them: they walk home.
