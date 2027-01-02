# Party

Part of the [design](../design.md): the four characters, classes and promotions, the path, attributes, training halls, conditions, inventory.

Decided in a grill (2026-12-11; plan party-stats). The numbers (bases, gains, thresholds, costs) are table data
(`content/tables/`), balanced there, not here; two are code constants: the experience a level needs,
1000 x (L - 1) x L / 2 for level L (`experienceFor`), and the training price ([Levels](#levels-at-a-training-hall), `TRAINING_PRICE`).

## Four characters, fixed

**Four characters, fixed** (MM6's way): made at the start, the party for the whole game, no hiring or dismissing them. Hired
help beside them, MM's way (the user, 2026-12-20; plan [hirelings](../plan/solved/hirelings.feature.md)): two
hireling slots, a one-time fee and a share of the gold found, a bonus by profession (a skill, a spell, food, travel);
quest followers (craftsmen walked to a site) without limit, bonus or share ([Hired help](people.md#hired-help)). All human: no races. A character: name, portrait, class and its promotion tier,
sex (the portrait's, read-only: picks the voice and how a class or title reads; no effect on the numbers). A portrait
step on the creation screen draws a random name of that sex from `names.tsv`, none another member has (the player may
type over it). Names are not unique (the user, 2026-12-15): a
character, a villager and anyone else may share one; Lithuanian names, UTF-8.

## Classes with promotions

**Classes with promotions** (MM6/7's way), five, each from a homeland whose names it takes (the user, 2026-12-17;
plan [class-homelands](../plan/solved/class-homelands.feature.md); lore: [game-lore.md](../game-lore.md#classes-and-homelands)):
Fighter (any land, the player picks Baltic, Germanic or Slavic; the best melee, heavy armour, no magic) → Champion →
Paladin / Leitis; Hunter (Slavic; bow, light armour, a little Air and Earth) → Tracker → Warden of the Order /
Girinis; Missionary (Germanic, the priest; Spirit, Mind, Body) → Cleric → Inquisitor / Vaidila (f. Vaidilutė);
Sorcerer (Baltic, one name for both sexes; Fire, Air, Water, Earth) → Elementalist → Magus / Raganius (f. Ragana);
Herbalist (Baltic, druid-like, alchemy and foraging; Body, Earth, a little Water) → Alchemist → Master Alchemist /
Žiniuonis (f. Žiniuonė). Two promotions each: the second tier by a quest ([Quests](quests.md), Promotions; the givers live in the three regions of the duke's errand,
the Missionary's in Kernavė's church), the third follows the party's path, its
Christian name the Order's word, its Pagan name a Baltic one. The Missionary's third: the
fort's church dressed by the path, crosses and a priest or Baltic signs, an eternal fire and a Krivis (plan
[fort-temple](../plan/looks.fort-temple.feature.draft.opus.md)). The Fighter's third is more than a name (the user, 2026-12-17; plan
[tier3-perks](../plan/solved/tier3-perks.feature.md)): the Paladin gains mana (by personality), Spirit, Mind, Body and Light to
expert and +5 heavy armour; the Leitis no magic, more health a level (8, the Paladin 6), +5 spear, medium armour and shield. A **skill
bonus** (`classes.tsv` `skill_bonus`) raises the level every effect reads, shown as "4 +5" on the Skills page; it does
nothing on a skill not known, and the trainers' level checks and the price of the next level do not count it. A change of class
counts its health and mana over all the levels at once (MM's). A character's homeland
shows on its Stats page; a portrait step draws a name of its sex and homeland.

## The path

**The path** (the user, 2026-12-15; MM7's way): midgame the whole party makes one story choice, the Christian path or
the Pagan path. It is made by an oath before one of two lords, after the raid on the party's fort; one side and not both, for with the duke gone each suspects the other ([game-lore.md](../game-lore.md#the-dukes-peace)) (the user, 2026-12-26;
[game-lore.md](../game-lore.md#vilkakalnis), plan [path-envoys](../plan/events.path-envoys.feature.draft.opus.md)), and cannot be changed. The Christian path leans on the self schools (spirit, mind, body) and Light. The
Pagan path leans on the elemental schools (fire, air, water, earth) and Dark, the old gods' school (not Velnias's: the
pagans worship Perkūnas). Light and Dark are MM's names here: Dark is **Ancient magic** in the game (the user, 2026-12-29), Light's placeholder is "holy", its real
name later (the user, 2026-12-17). Their symbols: Light a golden cross with a sun on top, Dark a dark-green flame (the user, 2026-12-29). What Dark is: [game-lore.md](../game-lore.md#beliefs-and-magic). Every character's third
promotion follows the party's path. The path gates:
* Normal and expert ranks of every magic school are open before the choice.
* Master: every magic school (Light and Dark aside) has two master teachers, one on each path, and each teaches only a
  party on its own path: before the choice, or to the other path's party, the master refuses and says why. No
  master rank before the choice. The pagan masters of the self schools come from their
  patrons (Laima, the žyniai, the herb women); the monks have studied the elements up to master on their own
  (the user, 2026-12-15).
* Grandmaster of an elemental school is taught only to a party on the Pagan path, grandmaster of a self school only to
  one on the Christian path. Class maximums still apply to every rank.
* Weapon, armour and misc skill teachers ignore the path: every rank, grandmaster included, is taught to either path and
  before the choice, as far as the character's class and promotions allow (the user, 2026-12-15).
* Light and Dark are learned only after the third promotion: Light on the Christian path, Dark on the Pagan path,
  never both.
* Built (plan [path-choice](../plan/solved/path-choice.feature.md); the agent's choices): the party's path is none until a
  quest with the reward `path christian|pagan` (quests.tsv) sets it, once; the reputations move with it. Such a quest is
  not offered, and not rewarded, to a party that has a path. A talk file's master of an elemental or a self school names
  its teacher's side (`trains fire master pagan`). The Awards page shows the path to everyone, first under Promotions. No
  quest sets it yet (plan [path-envoys](../plan/events.path-envoys.feature.draft.opus.md)).
* The teachers (the user, 2026-12-27; plan [magic-master-teachers](../plan/solved/magic-master-teachers.feature.md); towns as
  in the table of [who teaches which rank](skills.md#who-teaches-which-rank)). Slavic priests count for the Christian path.

  | School | Pagan master | Christian master | Grandmaster |
  |---|---|---|---|
  | fire | Tarvydas M | Brother Ludger R | Tarvydas M |
  | air | Tarvydas M | Brother Ludger R | Tarvydas M |
  | water | Tarvydas M | Father Savva B | Almantas M |
  | earth | Visvaldas M (members) | Ambrosius R | Visvaldas M (members) |
  | spirit | Almantas M | Father Gerold R | Father Gerold R |
  | mind | Austėja M | Father Gerold R | Brother Ludger R |
  | body | Milda M | Father Dietmar K | Father Dietmar K |

  A refused tile names its lesson: "Master Fire magic: only on the Pagan path", "Master Fire magic: not before the party
  chooses its path"; each teacher has a topic that says whom they teach. The grandmasters of the weapon, armour and other
  skills are not there yet.
* Light targets the undead and the demons above all (the user, 2026-12-20; [game-lore.md](../game-lore.md#creatures)):
  its spells hit them hardest or work only on them. A demon is marked like an undead (the column `kind` in
  monsters.tsv, `devil` or `worshipper`, when the first demon comes: plan [saturnians](../plan/enemies.saturnians.feature.draft.opus.md)). Spirit's Turn Undead is the weak version; Light's are far
  stronger: massive damage to every undead in sight, or one undead destroyed outright. Weapon enchantments against
  undead or demons come too (later drafts).

## Six attributes

**Six attributes:** might, intellect, personality, endurance, accuracy, speed. No luck: every bonus is a visible number
(what luck did in MM, criticals and resistances, comes from visible numbers or goes). Intellect drives the elemental
schools, personality the Spirit, Mind and Body ones, the Herbalist both. An attribute's bonus follows MM's stepped
table (data). Making a character: the class gives base attributes and their min and max, a pool of bonus points is
spread over them; two starting skills fixed by the class, two picked from its list. The creation screen (plan
party-create) comes before the game, preset with a default party: Fighter (Baltic), Herbalist, Missionary, Sorcerer.
A new party has 200 gold (plan [knowledge-per-person](../plan/solved/knowledge-per-person.feature.md)); a tongue costs more
([Lesson prices](skills.md#lesson-prices)).
There a character gets a portrait (any of the 24, its homeland's first, [Looks of the peoples](setting.md#looks-of-the-peoples); it sets the sex and draws a name), a name, a class; Accept needs a
name and two picks, unspent bonus points are allowed (plan party-create's choice). A character starts with the item of each of its four
skills (skills.tsv's `start_item`; plan skill-starting-items): a staff for the staff skill, a round shield for shield, ...,
in the grid, never worn: the player puts them on (the user 2026-12-16). Nothing else: party_default.tsv's
`items` (a place's extras, kept whatever class is made there) are empty (the user 2026-12-16).

## The level curve

The user, 2027-01-02 (the second and the third promotion's levels and the end's; the steps between are the agent's, confirmed). What is built today is not all on it yet: plan
[level-curve](../plan/balance.level-curve.feature.draft.opus.md).

| Story step | Level |
|---|---|
| The first region, the duke's errand | 1 to 10 |
| The second promotion | 15 |
| The fort built, its mine, the signs | 15 to 20 |
| The raid, the oath | 20 to 24 |
| The third promotions (one: three levels; all five: about 34) | 25 to 34 |
| The nykštukai's city, the sword's cave, its restoring | 35 to 45 |
| The south-east: the land, the mine, the gate | 45 to 60 |
| The cube and the great one | 60 to 70 |

## Levels at a training hall

**Levels at a training hall** (MM's way): experience piles up, a hall in a town trains the next level for gold (a hall
has a highest level it trains). A level brings skill points (5 + the new level / 10, MM6's; the user,
2026-12-20) and more health and mana (the current ones rise with the maxima). A hall is a master, a person whose talk
file has `trains MAX`; a level costs 50 gold times the level the character has (plan
[training-hall](../plan/solved/training-hall.feature.md)). The master's tile says the next level's price, or why the
selected character cannot train: "1855 XP needed for level 4", "Can't train above level 10". Laumkiemis's: Gedgaudas, the old warrior,
trains up to level 10 (the user, 2026-12-20) in a tent of his own in the hill fort Ąžuolkalnis (the user, 2026-12-28; plan
[training-tent](../plan/solved/training-tent.feature.md)). Every place that trains levels is a training yard and teaches armsmaster and bodybuilding as new skills (the user, 2026-12-28); it raises no skill's rank from plan [rank-teachers-at-home](../plan/skills.rank-teachers-at-home.feature.draft.opus.md) on. Kernavė's: Hartwig, the master at arms in the Germanic
district's drill hall, up to level 20 (the agent's default; the user, shown it, did not object). Health: the class base plus,
per level, its gain and the endurance bonus (MM's). Mana: the same with the casting attribute (intellect, personality,
both for the Herbalist, none for the Fighter).

**Training takes time and rests the party** (the user, 2026-12-31; plan travel-training-heal): a level takes 1 day below
level 15, 2 below 30, 3 from 30 on (by the level before it), and eats no food. The whole party rests meanwhile: full health
and mana, weak goes, every other condition stays. A second tile, "Train party up to level N for PRICE", shows when all
four can train a level now (gold aside): N is the highest level all reach with their experience, at most the hall's cap;
whoever is there already gains none. They train side by side, so it takes as long as the longest member's levels, and
costs 5 % less than one by one (rounded down). No tile or message says how long.

## Conditions

**Conditions**, several at once, the portrait shows the worst: good, weak, afraid, poisoned, diseased, cursed,
insane, paralysed, unconscious (health at 0 or below), dead (health at minus endurance or below), stoned. Monsters
give them (plan [party-conditions](../plan/solved/party-conditions.feature.md)): a hit that lands, by the row's percent
(monsters.tsv `inflicts`) less the character's resistance to the condition's type (`conditions.tsv` `resist`: poison;
body for weak and diseased; mind, spirit: a character has none). The plague rat and the bog walker disease, the vampire
bat weakens, the bog ghost frightens, scorpion, cobra and spider poison. A monster's spell
has its own (`shot_inflicts`, [Combat](combat.md)): the bog ghost's breath paralyses, the withered keeper's embers curse, the
thorn bush's thorns poison; no bite paralyses, nothing stones (too harsh; the agent's default). What they do (numbers in `conditions.tsv`; the agent's defaults):
poisoned loses 1 health every 10 game minutes, diseased 1 every 30, never the last point, so no rest or journey kills;
diseased gets no health from a rest; afraid strikes no blow (it still shoots and casts); cursed: 30 % of its blows,
shots and spells come to nothing, the recovery and mana gone; insane casts nothing and its blows land on any monster in
reach; paralysed, stoned: no action. Paralysis wears off by itself 120 game minutes (2 real ones) after it set in (`wears`,
plan [monster-spells](../plan/solved/monster-spells.feature.md)). Cures: a rest for weak, afraid and paralysed, the road and a training for weak ([Levels](#levels-at-a-training-hall), [Travel](travel.md)), Free Limbs, Cure Weakness, Steady Mind, the Antidote; the herb
woman Žieda weak, poisoned and diseased for the whole party for 30 gold (`buildings.tsv` `cure`; her tile shows only
when needed); a church or temple everything. Weak: half damage, spells included (the user, 2026-12-22): every blow,
shot, weapon enchantment, oil (the Wasting oil's drain too) and damage spell is halved, rounded down, at least 1, each
part by itself and before the monster's resistance, by the condition as it leaves; healing, buffs, the hit chance,
recovery and mana are not; the Stats page shows the halved range in red (plan
[weak-half-damage](../plan/solved/weak-half-damage.feature.md)). **Resistances**, six for a character: fire, air, water, earth,
poison, body (a class base, gear and spells add); mind, spirit, light and dark have none, but a
Light tier 3 class (Paladin, Magus, ...) has flat percentages: 50 mind, 20 spirit, 15 dark (the user, 2026-12-13; plan
[light-path-resistances](../plan/solved/light-path-resistances.feature.md); classes.tsv), to which no gear or spell adds.
They cut that damage and, as the six do, the chance to catch a condition of the type (mind: afraid, insane, paralysed;
spirit: cursed); the Stats page shows them under the six for those who have them. Monsters keep one per damage type, in percent ([Combat](combat.md)). Every hit on a character goes one way (plan fight-damage-paths): its resistance to the hit's damage type cuts it as a monster's percent does, 100 and up none; physical (bites, arrows) meets only what the worn armour's rank cuts. A point is one percent, always, no roll (MM rolls instead; ours stays without hidden luck: plan [monster-spells](../plan/solved/monster-spells.feature.md)). **Age**: a starting age per character, shown
only, no ageing yet. **Current / base**: worn, identified items' enchantments raise attributes, health, mana, armour
and resistances (plan character-stats-page); attack and damage follow MM7's formulas ([Combat](combat.md)).

## Inventory per character

**Inventory per character**, MM's way: each carries a grid of its own (the 64-pixel cells of [Items](items.md)); items
move between characters. Gold is one party purse. The default party starts with its skills' items in its grids
(party_default.tsv's `items` are empty; see above). Food: a party count a rest uses ([Time](time.md)).
