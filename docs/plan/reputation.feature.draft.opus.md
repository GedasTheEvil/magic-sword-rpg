# Reputation with the faction a region belongs to

Status: draft 2026-12-17, size M, needs nothing first.

## Idea

The user, 2026-12-17: the party has a reputation per faction, and each region belongs to one faction. Examples:
Baltic, Slavic, Germanic (the homelands of [class-homelands](solved/class-homelands.feature.md)). What the party does
in a region moves its reputation with that region's faction.

## Plan

* A region names its faction: a `faction ID` line in `region.map` (Pagirys: `baltic`). The factions in a table
  (`factions.tsv`: id, name); the homeland ids are the first rows. `bin/mapcheck` errors on an unknown id.
  Indoor maps: the faction of the region their exit leads to (the implementer's choice, or an own `faction` line).
* The party holds one reputation number per faction (MM's way: a signed number, shown as a word band such as
  Hated, Unfriendly, Neutral, Friendly, Respected; bands and limits the implementer's choice). Starts at 0
  (Neutral) everywhere.
* What moves it (first set, the implementer may trim): a quest done in the region +; killing a villager of the
  region (design.md's "whatever walks outside can be killed") a large -, once per incident; open to more later.
* Where it shows: the region's reputation on the party / Stats screen (one line: faction and band), and a short
  message when it changes.
* Effects: none needed in the first cut beyond showing it. Hooks for later drafts: shop prices, teachers' fees,
  NPC greetings, guards hostile below a band ([path-hostility](path-hostility.feature.draft.opus.md) could set the
  betrayed side's reputation low instead of a flag).
* Saved with the party once save games exist (no save format yet).
* Glossary rows: faction, reputation.

Open questions (warn the user when reporting):

* Are factions the homelands only, or also the Christian orders, the duke's city, the devil worshippers?
* Does a character's homeland matter (a Baltic character gives a bonus with the Baltic faction)?
* Is reputation per faction (all Baltic regions share it) or per region? The user's words say per faction.
* Which effects come in the first cut (prices, dialogue, hostility)?

## Play-test

* To write once implemented.
