# Reputation with the faction a region belongs to

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-17, size L, needs [talk-options](talk-options.tooling.md) first.

## Idea

The user, 2026-12-17: the party has a reputation per faction, and each region belongs to one faction. Examples:
Baltic, Slavic, Germanic (the homelands of [class-homelands](class-homelands.feature.md)). What the party does
in a region moves its reputation with that region's faction.

The user, 2026-12-17: reputation is per faction, shared by every region of it: attack villagers or guards in one
Baltic village and the bad name follows the party to all Baltic regions. The grouping matters, not the name. The
factions: Baltic, Slavic, Germanic (the Christian orders are Germanic), and the duke (his city and the party's fort)
as a group of its own.

The user, 2026-12-17: the devil worshippers are not a faction: always hostile, no shops, no reputation. The path
choice moves reputation: the Christian path raises it with the order (`germanic`) and lowers it with the pagans
(`baltic`); the pagan path the other way round. Reputation is the whole party's; a character's homeland does not
matter.

## Plan

* A region names its faction: a `faction ID` line in `region.map` (Pagirys: `baltic`). The factions in a table
  (`factions.tsv`: id, name): `baltic`, `slavic`, `germanic` (the homeland ids; the orders' lands are `germanic`),
  `duke` (the duke's city, the party's fort). `bin/mapcheck` errors on an unknown id.
  Indoor maps: the faction of the region their exit leads to (the implementer's choice, or an own `faction` line).
* The party holds one reputation number per faction, shared by all its regions (never per region). Starts at 0
  (Neutral) everywhere (the user, 2026-12-17). Bands (MM's table, its sign flipped so that positive is good;
  confirmed by the user):

  | Band | Reputation |
  |---|---|
  | Liked | 25 or above |
  | Friendly | 6 to 24 |
  | Neutral | -5 to 5 |
  | Unfriendly | -24 to -6 |
  | Hated | -25 or below |

* Quests (the user, 2026-12-17): a quest's reward lists signed reputation changes, one or more factions. A neutral
  quest raises only its giver's faction; others may raise one and lower another (help the order against a grove:
  `germanic` +, `baltic` -). Proposal: a quest row's `reputation` column, `baltic:+3,germanic:-5`; no column: +N
  for the giver's faction. Its talk hints at the cost (no numbers shown), so the choice is made knowingly.
* Climbing back, also from Hated (the user, 2026-12-17): quests and temple donations. Donations (the user, 2026-12-17):
  at most +10 per 3 months (game time) per faction; within the window the donations needed double: point N
  costs 2^N donations more: +1 after 2, +2 after 2 + 4 = 6, +3 after 14, +4 after 30, +10 after 2046 in all (the
  user: reputation is expensive). A new window starts the count again. A donation is one temple action at the
  temple's fixed price, 20 to 100 gold by temple (its row). A Hated party donates
  where it always could (the user, 2026-12-17): a shrine or church is a building screen (healing, donations) that
  never bans the party, whatever its reputation; the party only has to get past the hostile guards to its door.
* What else moves it (first set, the implementer may trim): attacking a villager or a guard
  of the region (design.md's "whatever walks outside can be killed") a large -, once per incident; it then holds
  in every region of that faction. The path choice: Christian `germanic` +, `baltic` -; pagan `baltic` +,
  `germanic` - (large steps; `slavic` and `duke` unchanged unless the user says otherwise). The path choice is not
  in the game yet: give the rule a function and a unit test now, the quest line calls it later. Open to more later.
* Sacred forests (the user, 2026-12-22; [game-lore.md](../../game-lore.md#sacred-forests)): killing an animal in one
  drops the reputation with the Balts a lot. The forest is an area of the region's map (a line in `region.map`), its
  name shown on entering, so the party knows. Proposal: only a kill counts, not a hit, and never a beast that attacked
  the party first.
* Where it shows: the region's reputation on the party / Stats screen (one line: faction and band), and a short
  message when it changes.
* Effects (the user, 2026-12-17):
  * Prices: worse from any negative value, better from any positive one, in the faction's shops (buying, selling,
    a new skill's fee; never a rank trainer's price, that is fixed: the user, 2026-12-22). The scale is the implementer's choice (say 1 % a point, capped near the band ends); it stacks
    with the tongue rule's 30 % (design.md, Knowledge).
  * Hostile at Hated: the faction's people in its regions (walkers, guards) attack the party, as after an attacked
    villager (design.md, Monsters). [path-hostility](../path-hostility.feature.draft.opus.md) can then be a large
    reputation drop instead of a flag of its own.
  * Later drafts may add greetings or refusals per band.
* Saved with the party once save games exist (no save format yet).
* Glossary rows: faction, reputation.

## Play-test

`bin/game --play tests/play/reputation.txt` (Pagirys, Neutral, before Žieda's door with her herbs and a sword to sell),
`bin/game --play tests/play/reputation.hated.txt` (Kernavė, hated by the duke, before the temple, 300 gold)

* Žieda's forage quest done: "Reputation with the Balts rises"; a second quest makes it Friendly. The Stats page's
  Reputation line says the same; prices in the shops get a little better.
* Attack a villager (Q): "Reputation with the Balts falls", once, and they all attack; the shops still trade, dearer.
* Kernavė: the people attack at once. The temple still serves: two donations take the party from Hated to Unfriendly;
  a third and fourth change nothing yet. They calm when the party leaves and comes back.
* Medvėgalis' grove names itself on entering; a crow killed there costs reputation with the Balts.
