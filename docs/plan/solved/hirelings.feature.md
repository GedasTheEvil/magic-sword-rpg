# Hired help: two hirelings with profession bonuses, quest followers

Status: solved 2026-12-24. Was: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs nothing first.

## Idea

The user, 2026-12-20 (grill on the Missionary's promotions): hired help, Might and Magic's way. People the party hires
follow it and help: skill bonuses, a spell they cast, more food, faster travel. The fort's church (plan
[fort-church](../fort-church.feature.draft.opus.md)) needs craftsmen walked to its site, so quest followers come here too.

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

## Decisions

The agent's, each easy to change (design.md, Hired help, has the rules and numbers):

* Six professions; for hire are townspeople who were there: Mingailė (cook, Laumkiemis), Tauras (guide) and Jost
  (craftsman) in Kernavė, Daumantas (healer, Medvėgalis), Gisela (scholar) and Volkmar (trader) in Ritterburg, Putyata
  (guide, Belozersk). Jost, Gisela and Volkmar speak only Germanic, Putyata only Slavic. No new portraits.
* The help is the whole party's: a skill's levels go to all four, known or not.
* The share: rounded up, at most half. Corpses only: nothing else holds found gold yet.
* The guide shortens journeys on foot, not the coach's.
* The healer: the Heal spell at level 5 expert, once a calendar day.
* Dismissed anywhere: at their old place at once, no walk home. The fee is lost; hiring again costs it again.
* Followers by talk lines (`follow`, `stays`, `needs follower:ID`), not by columns in quests.tsv. No content yet:
  fort-church will be the first.
* In a 4:3 window the bar has no room left of the party: the portraits stand above its left end, hidden under a screen.

## Play-test

Laumkiemis with 1000 gold, before Mingailė.

* F at her, "Hire for 150": she leaves the street, her small portrait stands left of the party's.
* Kill and loot a rat at the village's west end: the line names her share.
* F5, F9: she is still hired.
* Right-click her portrait, Yes: she is back in the street.
* `hirelings.healer`: Daumantas hired and a hurt party: a click on his portrait heals, a second one is refused.
