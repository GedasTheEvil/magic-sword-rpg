# Quests

Part of the [design](../design.md): quests, stages, promotions, the duke's errand, the steward; reputation.

Plan village-quests (2026-12-15; the agent's choices, open to change). `content/tables/quests.tsv`: a row per quest
(`tools/quest_graph.py` prints what unlocks what and the dead ends),
its giver (an npcs.tsv person), its tile's title, its award, its goal, its rewards and what is said. The giver shows a
tile per quest before all others, a finished one after the topics (plan talk-tiles-order); a click goes it a step on: not given, it is given (the offer; the message
line "New quest: ..."); given, its goal not met: the waiting text; met: the reward (the done text, "Quest done: 60
gold, 150 experience each, Healing potion"); done: the done text again, nothing more. Goals: `bring ITEM N...` (the
grids hold them; taken at the reward) or `kill MAP [MONSTER...]` (no monster of those ids, none named: any, lives on
that map while the party is there; met once, it stays met, even before the quest is given: "Quest goal met: back to
Vaidotas"). Plan fort-steward adds: `clear MAP KEY* [MONSTER...]`, a `kill` for the monsters whose key in region.map begins so (one
place of a map); `show ITEM N...`, a `bring` that takes nothing; `raise ITEM MAP PLOT`, the item put up on that plot with Space, which pays at once.
Plan fort-church adds: `build BUILDING MAP PLOT [by WHO...]`, that building standing on that plot, whoever ordered it. With `by` the party
walks the craftsmen there itself (`by eckart domazhir|dailius:2`: Eckart and one of two carpenters, the second twice as fast). Space on the
spot begins the work when one of each trade is with the party; the hint says who is missing. They stand beside it until it stands, then go home.
Plan fort-buildings adds: `keeper BUILDING [MAP]`, somebody won to keep that building of the fort; with the map it has to stand there too. Such a
quest with a map is opened by the order of its building, no tile before ([fort.md](fort.md)).
Plan bandit-lair adds: `escort NPC`, that person following the party to who asked; the reward ends it, they live where their `moves` says. A `bring` with
`pays GOLD` takes gold from the purse with the items; with less in it the giver waits. Reputation `none` moves nobody's. A quest whose `joins` person is
along already, or whose `during` quest is done, is asked for no more and leaves the log (freed by the sword: nothing to pay). Rewards: gold to the purse, experience to each member not dead (MM's, no split), an item to the selected
one's grid or the next one's with room (none anywhere: refused, nothing taken: "No room for the Bow: make room
first"), the award to all four. The log is in the party's [notes](screens.md#notes) (plan party-notes; only a party with letters reads it): "Current
quests", the quests given and not done, their log line, a right-click its offer; the done ones under "Completed quests" (their award).

Quest rules for a longer errand (plan [quest-deliver](../plan/solved/quest-deliver.feature.md); the agent's choices): a
delivery is `bring ITEM N` with a `to` person, no goal kind of its own: the item is handed to `to`, who shows the
tile once the quest is given. `needs QUEST...`: the giver shows no tile until all of those are done (a circle of
needs is an error). `advance N`: that much gold to the purse when the quest is taken, once ("New quest: ... (50 gold in
advance)").

## Story turns

**Story turns** (plan [saturn-signs](../plan/solved/saturn-signs.feature.md), 2026-12-30; the agent's): a point of the story that several quests done make,
named once in `content/tables/turns.tsv` (its quests, or turns above it). Reached, it counts as a quest done, for good and saved with the quests: a map line's
`from`/`until`, a talk gate `turn:ID` (or `quest:ID:done`), a quest's `needs`, an edge's or a coach's `needs` name it as a quest. Never in the log, no
message, no scene: the world changes on the party's next arrival. It is reached as the last of its quests is rewarded, and as a save loads (an older save
past it).

* `basic_fort`: the dwelling and the tavern with its cook. The link to Saturn opens: the taverns talk of the missing, a burnt cart lies on Kernavė's east
  road, a band of devil worshippers stands in each of the five regions, away from Laumkiemis ([game-lore.md](../game-lore.md#vilkakalnis), step 3). The duke
  leaves then (plan [duke-leaves](../plan/events.duke-leaves.feature.draft.opus.md)).
* `fort_cube`: and the guard's captain won, the mine's trade known. The steward finds a black cube on a stone in the fort's yard, the crescent and Saturn
  painted beside it; the raid follows (plan [fort-raid](../plan/events.fort-raid.feature.draft.opus.md)).
* The missing, named in the taverns (to be met again in plan [saturn-mine](../plan/dungeon.saturn-mine.feature.draft.opus.md)): Zhiroslav, a salt carter of Belozersk
  (the burnt cart is his), and Gorislava, a potter's widow of Belozersk (Lyubava); Jomantas, a tanner's boy of Kernavė (Aldona); Ortlieb, a wine carter
  on the south road (Kunigunde). Ringailė tells of the singing with no words by the bog, Rimgailė of a frightened pedlar, Mingailė of the salt carters.

## The month's bounties

Plan [monthly-bounties](../plan/solved/monthly-bounties.feature.md) (the user's idea; the numbers are the agent's, open to change).
In each region one person pays for a monster that came into it: Vaidotas in Laumkiemis, Daugirdas in Kernavė, Eirimas, the
bajoras' steward, in Medvėgalis, Brother Ludger in Ritterburg, Tverdislav in Belozersk.
* One a region and calendar month. The tile names the monster and the gold before it is taken ("Bounty of 400 gold:
  Pack leader"); a click takes it, and the giver says where it was seen: the ground, the way and the paces from their door.
* Which monster: `content/tables/bounties.tsv` (region, monster, the party's lowest level it takes), drawn when the giver is
  first asked in a month, never the same twice running; none of the desert.
* Where: drawn when it is taken, on dry ground the party can walk to, 80 m or more from every walker's way, door, plot,
  road's end and the region's start, 30 m from the other monsters, in no sacred forest, 60 m or more from the party. It may
  chase the party to the town, but it goes back to its place when it loses it.
* How long: to the month's end, 14 days at the least. Not killed by then it moves on, no penalty; never while the party has
  it within 60 m or fights it. Whoever kills it in time (a guard's arrow counts), the gold is the party's and waits.
* Taken late in a month it runs into the next; that month's own can be had once it is paid or gone.
* The gold: twice the monster's experience, to the nearest 50, 200 to 2000. No more experience than the kill's, no
  reputation. Asked again after it: "Come back next month."
* No quest counts it, and the region's monster reset leaves it alone. The info box marks it "Bounty".
* The notes: the taken ones among the current quests; "Bounties collected: 7, 3450 gold" last under the completed ones.

## Stages

**Stages** (the user, 2026-12-23; a rule for every long quest, promotion quests included). A quest of several steps is
built, paid and tested step by step (plan [promotion-quests](../plan/solved/promotion-quests.feature.md)). In `quests.tsv`:
parts are rows tied by `needs`; pieces are one row with a goal `pieces NAME WHAT | NAME WHAT...` (the forms in the
table's header; `later` for a piece the game does not have), its `part` text said when one is taken.
* Why: the player gets something early, not only at the end; and a stage can be built and play-tested before the others
  exist, which is how this game is built.
* Parts in order: the next opens when the one before is done (the Missionary's: the broken bell, then the craftsmen and
  the church).
* Pieces in any order, one by one or all at once: an item each (the Sorcerer's four proofs) or a group of items each (the
  Herbalist's: reagents, normal, expert, master potions).
* Each stage pays its share of the experience; the promotion, the award and the gold come with the last.
* The log says what is brought and what is missing.
* A stage whose place, person or system does not exist yet waits as a draft of its own; the stages before it ship.
  The giver's words must not promise a next step the game cannot give yet.
* Asked again, the giver takes every missing piece the party holds whole, and nothing of one it holds in part.

## Promotions to the second tier

**Promotions** to the second tier (the user, 2026-12-20 and 2026-12-23; plan promotion-quests): the reward `promote
CLASS_ROW` moves every party member of the class at once (MM's), counts health and mana back over the levels and gives
the award "Promoted to ..."; a party with no member of the class can do the quest too and gets "Honorary ..." (all four).
A whole quest pays 8000 experience each, about what a party of level 10 needs for its next.
* Fighter to Champion, "Proof of bravery": Sieghard, the master of arms in the commander's hall in Ritterburg; every dead of
  the bog cave in Pagirys; 1000 gold.
* Hunter to Tracker, "The old bear": Tikhon, a hunter in the forest over the ford from Belozersk, neutral: for neither
  the Order nor the Balts; one old giant bear (`bear_old`) among the rocks west of his glade; 1000 gold. Best with arrows.
* Missionary to Cleric, in parts: Father Dietmar in Kernavė. Part one, "The broken bell": a church bell of 7 x 8 cells
  by the north road, beside a broken cart, picked up once, there from the first day; 2000 experience. Part two, "A church of stone" (plan
  [fort-church](../plan/solved/fort-church.feature.md)): once the bell is brought and the village of Vilkakalnis is cleared he gives 1000 gold for a
  mason and a carpenter, and the party walks both to the knoll. Eckart of Ritterburg costs 800 (Germanic only); the carpenter is Domazhir
  in Kernavė's Slavic lane, 200, or Dailius, the master in Medvėgalis, 1000, who halves the 20 days and whose name is in the award. When the church
  stands, Dietmar makes the Clerics; 6000 experience, no gold (the allowance was it), +3 with the Order.
* Sorcerer to Elementalist, "The four proofs", a quarter each: Girstautas, an old sorcerer in Kernavė's temple of the old
  gods, who does nothing else there (the user, 2026-12-28; plan proofs-giver). Only the Proof of fire can be had so far, and
  only it has a hint topic; the others: plan [sorcerer-proofs](../plan/quests.sorcerer-proofs.feature.draft.opus.md). Done, it brings +1 with the duke and
  +2 with the Balts (the user, 2026-12-28).
* Herbalist to Alchemist, "Spirit of Alchemy", a quarter each: Milda, the žiniuonė of Medvėgalis. A reagent of each of the five
  colours; five different normal potions; one of every expert potion; two different master potions,
  bought from Skaistė in Kernavė (plan [alchemy-master](../plan/solved/alchemy-master.feature.md)), who is no master
  yet. Promoted, they learn the master's rank from Milda.

## Promotions to the third tier

**Promotions** to the third tier: the reward `promote CLASS path` (a tier 2 class; plan path-choice) moves its members on
to the tier 3 row of the party's path, with that row's awards; it is offered only once the party has a path. Each proves the class's own ideal by several
deeds, for a biased giver; base level 25, three levels' experience for the promoted, two for the others (the user, 2027-01-02). The
quests and their givers: plan [third-promotions](../plan/mechanics.third-promotions.feature.draft.opus.md).

## The first map's quests

The herb woman Žieda, 5 chanterelles and 5 bilberries (60 gold, 150 experience, a healing potion);
the elder Vaidotas, the rats round the granary and the barns (150 gold, 300 experience); the hunter Eitvilas, every
bat in the bat cave (200 gold, 500 experience, his bow); the weaver Butvilė, her wedding brooch, a silver ring with two grass snakes, gone with a robbed cart:
in the last chest of [the bandit camp](places.md#the-bandit-camp) (200 gold, 800 experience, +3 with the Balts; from the start, plan [bandit-camp](../plan/solved/bandit-camp.feature.md)).

## The ransom

Plan [bandit-lair](../plan/solved/bandit-lair.feature.md) (the user, 2026-12-28; the names and texts the agent's). Bandits hold Jogailė, the daughter of
Medvėgalis' trader Rimtautas, for 6000 gold; he has 4000, in a sealed chest he gives the party (a quest item, not sold, not opened). Two ways, both 4000 experience and +5
with the Balts, paid once when she is home:
* **Pay:** the go-between Kiaunė before [the lair](places.md#the-bandit-lair) takes the chest and 2000 gold of the party's own (`ransom_paid`); she follows the party.
* **Fight:** she follows from the cell in the last room, the lair's gold is the party's.
* **The chest** back to him with his seal on it: he gives the party the 4000 (`ransom_chest`), also when it was paid first and taken back from the captain's room, with the 2000.
She goes with nobody her father did not send, takes no slot and no share, cannot die, and lives in his house afterwards. Kiaunė attacked fights alone, as a
bandit: nobody holds it against the party; then only the fight is left.

## The duke's call

A quest with no giver is the party's from a new game, with no tile (plan
[invitation-letter](../plan/solved/invitation-letter.feature.md)): "Answer the duke's call", its bring goal's item (the
duke's letter) in the first character's grid; it stays current until the duke takes the letter. A quest's `to` person
(plan kernave-duke) shows its tile once it is given, its giver before (none: the giver throughout): the duke Vytenis in
his hall in Kernavė's castle shows "Answer the duke's call", takes the letter (1000 experience each, no gold) and thanks
the party with a hint of a task: his errand.

## The duke's errand

**The duke's errand** (the user, 2026-12-19; plan [dukes-errand](../plan/solved/dukes-errand.feature.md)): after the call the
duke's one tile, "The errand", gives three letters and 300 gold for the road, and four quests: a letter to
Skirmantas in Medvėgalis, to Konrad in Ritterburg and to Mstislav in Belozersk, in any order, and their answers to the
duke. Each lord understands only his own tongue; he takes his letter, gives a sealed answer, 1500 experience each and
+3 reputation with his people. The three answers bring 1500 more and the deed of Vilkakalnis (a quest item to read), no
gold: the land is the reward. Each lord reads his letter and is pleased, and nobody, the duke included, ever says what stood in the letters or the answers
(the user, 2027-01-02). The way there opens with it: Laumkiemis' woodcutters have cut the old
road free (plan vilkakalnis-region). With each letter goes something the lord wants (plan [errand-gifts](../plan/solved/errand-gifts.feature.md)); without it he
asks for it and answers nothing, and the letter stays with the party: Konrad a piece of amber (60 gold at Rimtautas', the trader
of Medvėgalis), Mstislav a sable fur (Radko in Kernavė); the log and the duke say so before the party leaves. Skirmantas
wants no gift but a favour, asked on the spot: his clay pot to Vaidotas in Laumkiemis for embers from the oak's altar and
back (a stage of its own, 500 experience, +1 with the Balts). In `quests.tsv`: `during QUEST`: offered only while that quest is
given and not done; `with
QUEST`: taken together with that quest, no tile of its own before; `gives ITEM...`: handed over when it is taken (no
room for all of it: not taken, "No room for the Letter to Skirmantas: make room first").

## The steward

**The steward** (the user, 2026-12-26 and 2026-12-28; plan [fort-steward](../plan/solved/fort-steward.feature.md); his name, the words and the
numbers are the agent's). Mantrimas, a dry, proud townsman, stands in the duke's hall from the errand on. With the deed he is the party's, and asks:
* "A roof for the steward": a folded tent, shown, kept by the party (Saulius in Kernavė, 200 gold, one at a time; not for sale, not thrown away).
  500 experience, and he follows: no share, no hireling's slot. The road to Vilkakalnis opens, only with him and the tent until it stands.
* "The way up", given on arrival (he speaks up himself): every `fort_*` enemy dead. 500 gold, 2000 experience.
* "The tent": put up by the old fire pit on the hilltop, on the plot `dwelling`. 500 experience; the road is open for good. He lives inside it from then on
  (`moves` in npcs.tsv: a building and the quest that moves a person there): a person the game needs is never a walker, who could be killed (the user, 2026-12-28).
* "The village", asked for in the tent: every nykštukas of `village_*` dead, not the rats and bats. 500 gold, 2500 experience; a rest on the land eats
  1 food from then on.

* "The old mine", after the village (plan [vilkakalnis-mine](../plan/solved/vilkakalnis-mine.feature.md)): every nykštukas in the mine dead, not the vermin. 300 gold, 2000 experience.
* "What was carried out": the four clues of the mine, which he keeps: he says what he makes of each and does not guess who bought. 400 gold, 2500 experience. This one done is "the mine
  is done" for the raid.

* "The engineers", "The dwelling", then a quest for each building ordered, to find its keeper (plan [fort-buildings](../plan/solved/fort-buildings.feature.md)):
  1000 to 2500 experience, no gold. All of it: [fort.md](fort.md).

A place cleared before it is asked for is paid at once. A follower offers a map's quest only on that map.

## Reputation

Plan [reputation](../plan/solved/reputation.feature.md) (the user, 2026-12-17 and 2026-12-22; what is marked so is the agent's choice, open to
change). The party has one number per faction, from -50 to 50 (the limit: the agent's choice), 0 at the start, shared by
all lands of that faction; it is the whole party's, a character's homeland does not matter. The factions
(`content/tables/factions.tsv`): the Balts, the Slavs, the Order (`germanic`) and the duke. The devil worshippers are none.

| Band | Reputation |
|---|---|
| Liked | 25 or above |
| Friendly | 6 to 24 |
| Neutral | -5 to 5 |
| Unfriendly | -24 to -6 |
| Hated | -25 or below |

## Whose land

A region's `faction` line; an indoor map has its exit region's unless it names its own. The agent's
choice: Pagirys and Medvėgalis the Balts', Kernavė the duke's (his city). The fort Ąžuolkalnis lies on Pagirys' map and is
the Balts' (the party's own is Vilkakalnis).

## What moves it

**What moves it** (the sizes: the agent's choices):

* A quest: its row's `reputation` (quests.tsv, `baltic:+3,germanic:-5`); an empty cell is +3 with the faction of the land
  it was given in. A quest that lowers one hints at it in its offer, without the number.
* Donations at a temple or church, for the faction of the land it stands in: at most +10 per 91 days, which start with
  the first donation; point N costs 2^N donations more (2, 6, 14, 30 ... 2046 in all). A Hated party donates as any other.
* An attack on a villager or a guard: -20, once per incident (they all turn at once).
* An animal killed in a sacred forest: -10 with the Balts. Only a kill, and never of a beast that attacked first. A
  forest is a `sacred X Z RADIUS NAME...` line of region.map, its name shown on entering; `animal` in monsters.tsv says what
  counts as one. So far: the grove of Medvėgalis, with three crows (the agent's choice).
* The path (`choosePath`, `pathChosen`; plan [path-choice](../plan/solved/path-choice.feature.md)): Christian +20
  with the Order and -20 with the Balts, pagan the other way round. Whether the refused side turns hostile follows from
  this number alone, no rule of its own (the user, 2026-12-28): from 0 it falls to Unfriendly, from -5 or below to Hated.

## What it does

Prices: 1 % a point, at most 25 %, on buying, selling and repairs, on top of the
haggle and the tongue's 30 %; a shop never buys for more than it asks. Lessons and guild memberships by a formula of their own, up to three times the
base price at Hated ([Lesson prices](skills.md#lesson-prices)). Everything with a fixed price stays (a rank
trainer, healing, donations, identifying, food, beds). At Hated the faction's walkers and guards attack on
sight; keepers behind a door still serve. They calm on the party's next arrival once it is Hated no more, but a
village the party attacked stays hostile (Combat, Monsters' temper).

## Where it shows

The Stats page's Reputation line (band and faction, of the land the party is in), and a message
when it moves: "Reputation with the Balts falls: Unfriendly".
