# Reputation with the faction a region belongs to

Status: draft 2026-12-17, size M, needs nothing first.

## Idea

The user, 2026-12-17: the party has a reputation per faction, and each region belongs to one faction. Examples:
Baltic, Slavic, Germanic (the homelands of [class-homelands](solved/class-homelands.feature.md)). What the party does
in a region moves its reputation with that region's faction.

The user, 2026-12-17: reputation is per faction, shared by every region of it: attack villagers or guards in one
Baltic village and the bad name follows the party to all Baltic regions. The grouping matters, not the name. The
factions: Baltic, Slavic, Germanic (the Christian orders are Germanic), and the duke (his city and the party's fort)
as a group of its own.

The user, 2026-12-17: the devil worshippers are not a faction: always hostile, no shops, no reputation. The path
choice moves reputation: the Christian path raises it with the order (`germanic`) and lowers it with the pagans
(`baltic`); the pagan path the other way round.

## Plan

* A region names its faction: a `faction ID` line in `region.map` (Pagirys: `baltic`). The factions in a table
  (`factions.tsv`: id, name): `baltic`, `slavic`, `germanic` (the homeland ids; the orders' lands are `germanic`),
  `duke` (the duke's city, the party's fort). `bin/mapcheck` errors on an unknown id.
  Indoor maps: the faction of the region their exit leads to (the implementer's choice, or an own `faction` line).
* The party holds one reputation number per faction, shared by all its regions (never per region) (MM's way: a signed number, shown as a word band such as
  Hated, Unfriendly, Neutral, Friendly, Respected; bands and limits the implementer's choice). Starts at 0
  (Neutral) everywhere.
* What moves it (first set, the implementer may trim): a quest done in the region +; attacking a villager or a guard
  of the region (design.md's "whatever walks outside can be killed") a large -, once per incident; it then holds
  in every region of that faction. The path choice: Christian `germanic` +, `baltic` -; pagan `baltic` +,
  `germanic` - (large steps; `slavic` and `duke` unchanged unless the user says otherwise). The path choice is not
  in the game yet: give the rule a function and a unit test now, the quest line calls it later. Open to more later.
* Where it shows: the region's reputation on the party / Stats screen (one line: faction and band), and a short
  message when it changes.
* Effects: none needed in the first cut beyond showing it. Hooks for later drafts: shop prices, teachers' fees,
  NPC greetings, guards hostile below a band ([path-hostility](path-hostility.feature.draft.opus.md) could set the
  betrayed side's reputation low instead of a flag).
* Saved with the party once save games exist (no save format yet).
* Glossary rows: faction, reputation.

Open questions (warn the user when reporting):

* Does a character's homeland matter (a Baltic character gives a bonus with the Baltic faction)?
* Which effects come in the first cut (prices, dialogue, hostility)?

## Play-test

* To write once implemented.
