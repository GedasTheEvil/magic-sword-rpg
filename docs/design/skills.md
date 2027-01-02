# Skills

Part of the [design](../design.md): skills and ranks, who teaches them, what the ranks do, knowledge, magic guilds.

## Skills: a level and a rank

**Skills: a level and a rank**, MM's way. Skill points from character levels raise a skill's level; a trainer in a
town teaches the next rank (normal, expert, master, grandmaster) for gold once the level is high enough. Each class
has a maximum rank per skill (none: cannot learn it). Laumkiemis has three expert teachers: fire, air and alchemy
(the user, 2026-12-20; plan [rank-trainers](../plan/solved/rank-trainers.feature.md)): Ugnė, Audrius and Žieda; the
rest are in the towns. A trainer's talk file has `trains SKILL RANK` lines, a tile each for the selected character:
"Expert Fire magic for 500". The price is the rank's (`skill_ranks.tsv`: expert 500, master 2000, grandmaster 5000),
fixed: no Merchant haggle, no tongue, no reputation makes it cheaper or dearer (the user, 2026-12-22); a guild teaches its members alone. A refused tile says why: the class's maximum, the skill
or the rank before missing, the level too low, the gold; master and above of a magic school wait for the path. A
skill the class cannot learn at all has no tile.
A new skill (none to normal) is learned from its trade's teacher, MM7's way, no skill guild (the user, 2026-12-21;
plan [skill-teachers](../plan/solved/skill-teachers.feature.md)): a person whose talk file has `learn SKILL` lines, a
"Learn Mace for 500" tile each, for the selected character: level 1, normal rank, no skill points. A shop's keeper
without such lines teaches the weapon and armour skills of what it sells and no more. The price: [Lesson prices](#lesson-prices),
the same for every skill but Light and Dark magic. In a guild, learning too needs the membership, the learner's own. A skill known already or too dear is
refused on its tile ([paid tiles](people.md)). By trade: a magic guild its school and meditation; a smith and an armour merchant the
skills of their stock; a magic shop identify item and repair; a training yard (every place that trains levels; the user, 2026-12-28) armsmaster and bodybuilding; a herb woman
alchemy; a trader identify item, never merchant; a church, a temple or a monastery merchant (the user, 2026-12-22),
meditation, learning and identify item; a žynys learning and perception; a hunter perception and identify monster; a
tavern disarm traps. Laumkiemis: Ugnė fire and meditation, Audrius air and meditation, Tautvydas the smith mace and
dagger only (the user, 2026-12-21), Eitvilas the hunter perception and identify monster, Žieda alchemy, Rimgailė the
tavern keeper disarm traps, Gedgaudas in his training tent armsmaster and bodybuilding (the user, 2026-12-28). Kernavė's Baltic trades (plan kernave-shops): the smith Kęstas sword and axe (two, so
that Trade stays on the first page), the trader Saulius identify item, the innkeeper Aldona disarm traps. Kernavė's districts (plan kernave-districts; the agent's choice, by the trades above):
Hartwig armsmaster and bodybuilding, the merchant Wendel and the fur trader Radko identify item, the church and the
temple of the old gods merchant, meditation, learning and identify item (plan church-temple). A skill the character's class cannot learn is not
listed at all. The skills:

* Weapons: dagger, sword, axe, spear, mace, staff, bow, crossbow. **Bow and crossbow** are two skills (the user,
  2026-12-22; plan [crossbow-skill](../plan/solved/crossbow-skill.feature.md)); there are no slings. A crossbow hits harder and
  recovers slower (the crossbow 2d6 in 3.4 s, the bow 1d6 in 2 s; the steel crossbow 3d6 +2 in 3.2 s, the composite bow
  2d4 +2 in 1.8 s). Every class learns both: the Hunter to grandmaster, the Fighter to master, the Missionary crossbow to
  expert, the Sorcerer and Herbalist bow to expert, the rest normal. The Hunter's path favours one: the Warden of the
  Order crossbow +5, the Girinis bow +5. Crossbows are sold and taught only in the Order's town.
* Armour: light, medium, heavy, shield (by weight, not material: light is gambeson, padded linen, fur, leather;
  medium mail, lamellar, scale; heavy mail with plates, coat of plates; user 2026-12-13, plan character-skills-page).
* Magic: fire, air, water, earth (the elemental schools), spirit, mind, body (the self schools), light, dark (light
  and dark after the third promotion, by the path: [The path](party.md#the-path)).
* Misc: alchemy, identify item, identify monster, repair, merchant, perception, disarm traps, bodybuilding (health), meditation (mana),
  learning (experience), armsmaster (all melee weapons). (Foraging is a knowledge: [Alchemy](alchemy.md).)

A skill's effect comes with the plan that uses it; the table lists them all. What each skill, rank, spell, condition and
resistance does today, who teaches it and which plan fills the gap: [skills-audit.md](../skills-audit.md).

**Bonus** (the user, 2026-12-30; plan [skill-info-box](../plan/solved/skill-info-box.feature.md)): the class's, the hired
help's and the items' bonuses to a skill's level add up, and the box shows the one sum. Items do not stack with each other:
of several worn items with a bonus to the same skill only the highest counts (no item has one yet).

## Who teaches which rank

**Who teaches which rank** (plan [skill-trainers](../plan/solved/skill-trainers.feature.md); by trade, open to change). L
Laumkiemis, K Kernavė, M Medvėgalis, R Ritterburg, B Belozersk. New at normal: bow Eitvilas (L), staff Tarvydas (M), light
armour Radko (K). Fire, air, water and body at expert: their guilds; alchemy: Žieda (L), at master Milda (M).

| Skill | Expert | Master |
|---|---|---|
| sword | Kęstas K | Sieghard R |
| dagger | Tautvydas L | Lyubava B (boatmen's knives) |
| axe | Kuzma B | Tverdislav B |
| spear | Gailius M | Sieghard R |
| mace | Gailius M | Hartwig K |
| staff | Tarvydas M | Almantas M |
| bow | Radko K | Tikhon B |
| crossbow | Reinhold R | Reinhold R |
| light armour | Kęstas K | Tikhon B |
| medium armour | Kuzma B | Kęstas K |
| heavy armour | Reinhold R | Reinhold R |
| shield | Kuzma B | Sieghard R |
| earth | Visvaldas M | [by the path](party.md#the-path) |
| spirit | Father Gerold R, Austėja M | by the path |
| mind | Brother Ludger R | by the path |
| identify item | Saulius K | Dieter R |
| identify monster | Radko K | Tikhon B |
| repair | Skaistė K | Gailius M |
| merchant | Father Savva B | Brother Ludger R |
| perception | Radko K | Tikhon B |
| disarm traps | Lyubava B | Kunigunde R |
| bodybuilding | Hartwig K | Tverdislav B |
| meditation | Morta K (members) | Almantas M |
| learning | Ambrosius R | Austėja M |
| armsmaster | Hartwig K | Sieghard R |

Master of a magic school is taught by the path (The path, above), grandmaster of any skill waits for the third tier. Every rank up to there has a
teacher in a house (`skill_trainers_test.cpp`): no walker, no one for hire.

## What the ranks of the weapon and armour skills do

**What the ranks of the weapon and armour skills do** (plan
[weapon-armour-ranks](../plan/solved/weapon-armour-ranks.feature.md), after MM7; numbers open to change). L is the level
with the class's bonus. Normal: attack + L with the weapon, armour class + L with the armour worn. Each rank adds to the
ones before:

| Skill | Expert | Master | Grandmaster |
|---|---|---|---|
| sword | L speed points off the recovery | a second sword in the off hand | armour class + L |
| dagger | a dagger in the off hand | damage + L | damage + L again |
| axe | L speed points off | damage + L | pierces armour |
| spear | damage + L | the two-handed spear in one hand | armour class + L |
| mace | damage + L | pierces armour, stuns | damage + L again, holds |
| staff | armour class + L | damage + L, stuns | damage + L again |
| bow | L speed points off | two arrows a shot | damage + L |
| crossbow | L speed points off | damage + L | pierces armour |
| light armour | its L x 1.5 | x 2 | fire, air, water, earth resistance + L |
| medium armour | x 1.5 | x 2 | a third off physical damage |
| heavy armour | x 1.5 | x 1.5, a quarter off physical damage | half off physical damage |
| shield | x 1.5 | x 2 | half off a missile's damage |

A mace's and a staff's stun (plan [monster-conditions](../plan/solved/monster-conditions.feature.md)): L % of the hits,
at most 30, for 2 seconds; a grandmaster's mace holds for 5 instead. The Stats page's damage box says the chance.

A speed point is 2% (as Armsmaster's), all of them never below 30% of the recovery. Piercing: 2% of the target's armour
class a level does not count, at most half. A weapon in the off hand adds its dice and its attack bonus, the recovery is
the slower weapon's; dropped on the paper doll it goes to the hand it is nearer to. The skill info box (a right-click on
the Skills page or a teacher's tile) says what each rank does ([screens.md](screens.md)).

## Misc skills

Misc skill rules (the user, 2026-12-20), MM7's with its rank factor (normal 1, expert 2, master 3, grandmaster 5;
power = level x factor): Bodybuilding + power x the class's health gain, Meditation + power x its mana gain (maxima
only); Learning + (9 + power) % experience; Armsmaster, any melee weapon (not a bow or crossbow): normal attack + level, expert also shorter
recovery (the level in speed points off it), master also damage + level, grandmaster attack and damage + 2 x level;
the fist gets none; the maxima follow the skill at once, current health and mana stay; the Stats page shows all of it (plan
[passive-skills](../plan/solved/passive-skills.feature.md)). Repair: some monsters' hits (and later spells) break
a worn item, which then gives nothing until mended; mended as Identify item identifies, or by a smith for a fee
(plan [repair-skill](../plan/solved/repair-skill.feature.md); [Items](items.md), Broken items).

## Knowledge

**Knowledge** (the user, 2026-12-14; plan [knowledge](../plan/solved/knowledge.feature.md); new to MM): what a
character knows without a level or rank: tongues, letters (reading), rune lore, cartography, foraging (a herbalist's
from birth: [Alchemy](alchemy.md)). Each character's own,
MM3-5's way (the user, 2026-12-17; plan [knowledge-per-person](../plan/solved/knowledge-per-person.feature.md)): the party can use
it while a conscious member knows it (conscious: not unconscious, dead, stoned or paralysed); reading is the reader's
own (plan [letters-runes](../plan/solved/letters-runes.feature.md)): a book or letter in letters needs letters and its
tongue (Latin for the church's books and every spell book, Germanic for the Order's letters), a rune staff, painted
cloth or rune stone rune lore; the right-click shows the text only to one who reads it ("Eglė cannot read this: it
needs Letters and Latin"), a rune item's signs to anyone, and a spell is learned only from a book or stone its learner
reads.
Known from birth by homeland (`knowledge.tsv`'s `start`): every character the Olden tongue (placeholder, the ancients'
common tongue, never taught), a Balt the Baltic tongue and rune lore, a German the Germanic tongue and letters, a Slav
the Slavic tongue; by class, a Missionary Latin (the clergy's tongue: he reads his spell books) and a Herbalist foraging.
A new caster's first spell item is one it reads (the rune stone, else the book); reading neither (a Slavic Hunter's
air and earth), it knows that first spell from the start (plan letters-runes). No Balt in the party: no one speaks Baltic. Learned once from a teacher for gold
only, by one character (the selected one), no skill points; listed on that character's Awards page, not the Skills
page. Every tongue costs the same, every other knowledge too ([Lesson prices](#lesson-prices)). A tongue gates talk (plan
[languages](../plan/solved/languages.feature.md): a person speaks the tongues of npcs.tsv's `speaks`, default Baltic;
the Order's people will speak only Germanic, taught outside their towns). With no conscious member who knows one, the
person's only words are "You don't understand Baltic." (their first tongue): no topics, quests or Learn tiles, the
Trade and Buy food tiles stay; trade without a shared tongue works at 30 % worse prices (buy x 1.3, sell x 0.7, on top
of the merchant skill's haggle, a grandmaster's too), the shop's heading says why. The first teacher of tongues:
Brother Anselm, a Germanic missionary in a lone house on the river road north of Laumkiemis (Olden, Baltic and
Germanic; teaches Baltic and Germanic, and letters and Latin: plan letters-runes): a party without a Balt learns Baltic
there, nothing forces it. Kernavė's teacher of tongues (plan kernave-districts; the agent's choice): Milena the
interpreter, in the Slavic district (Slavic, Germanic and Olden; teaches Germanic and Slavic). Rune lore: Audrius, the wind reader of Laumkiemis's Guild of Air (a seer; guild or not). Letters keep the party's [notes](screens.md#notes) (plan party-notes) and gate books and spell books (sold only in Christian towns and in Kernavė, which serves both faiths: the user, 2026-12-20), rune lore the
Baltic signs and rune stones (plan [letters-runes](../plan/solved/letters-runes.feature.md)), cartography the map screen (M: the area the party is in, only what it has seen; plans
[cartography](../plan/solved/cartography.feature.md), [map-screen](../plan/solved/map-screen.feature.md); without it M shows only the world map, the minimap and compass stay for
everyone). The world map (the user, 2026-12-22; plan [world-map](../plan/solved/world-map.feature.md)): a fixed picture of the
whole world in high abstraction, as the paper map in an old game's box: no clicks, travel, zoom or party mark, the same
from the start for every party, no cartography needed; a "World map" tile on the map screen opens it. It names
Pagirys with Laumkiemis, Kernavė, Medvėgalis, Ritterburg, Belozersk and Vilkakalnis (east of Pagirys) and the lands of
the Order, the free Balts and the Slavs; the far south-east is sand under a haze, without a name. Lore: [game-lore.md](../game-lore.md#tongues-and-letters).
A teacher is a person whose talk file has a `teaches ID` line: their dialog offers it under the greeting ("I can teach
you Cartography for 120 gold.", the selected character's price) and as a "Learn X" tile; the selected character takes it, the price from the purse, once (known
already or too little gold: the tile says so, greyed); not while unconscious (plan talk-tile-icons). The first teacher: Eitvilas the hunter (cartography).

## Lesson prices

What a teacher or a guild's seller asks (the user, 2026-12-28; plan
[lesson-prices](../plan/solved/lesson-prices.feature.md)), by the learner's own Merchant skill, the reputation with the
land's faction and the land's tax. In Laumkiemis (`lesson_prices.tsv`):

| Kind | Lowest | Base | Highest |
|---|---|---|---|
| Guild membership | 40 | 60 | 150 |
| Knowledge (letters, rune lore, cartography, calendar, foraging) | 75 | 120 | 250 |
| Tongue (Baltic, Slavic, Germanic, Latin) | 175 | 300 | 700 |
| New skill | 250 | 500 | 1500 |
| Light or Dark magic | 1000 | 2000 | 6000 |

* **Tax:** a region's `tax` line, percent on all three numbers: Pagirys 0 (the starting village is the cheapest place to
  learn), Kernavė 10, Medvėgalis, Ritterburg, Belozersk and Vilkakalnis 20; indoors the exit region's.
* **Between them:** the base is reputation 0 without Merchant. The haggle (0 to 30) and a good reputation bring it down to
  the lowest, a bad one up to the highest: `s = haggle / 30 + (reputation / 50 above 0, reputation / 25 below it)`, the
  reputation held within -25 to 25 and `s` within -1 to 1; 1 is the lowest price, 0 the base, -1 the highest. Liked without
  Merchant is half the way down; a full haggle below grandmaster pays the base at Hated.
* **A grandmaster of Merchant** pays the lowest price in every region, even Hated.
* Then the tax, then rounded down. One function for any such price: `rangePrice` (`src/rules/price_range.h`).
* Not by it: the ranks (fixed, no tax), training, healing, food, beds, and the shops' wares ([trade.md](trade.md)).
* A start without a Balt keeps its 200 gold though Baltic costs 300: it earns the rest first (loot; the shops trade without
  the tongue; the user, 2026-12-28).

## Magic guilds

**Magic guilds** (the user, 2026-12-17; plan [magic-guilds](../plan/solved/magic-guilds.feature.md)): a guild per
school (Guild of Fire, ...); membership per character, cheap ([Lesson prices](#lesson-prices)), flavour: only a member buys or learns
its spells. The guild is the magic shop itself (the user, 2026-12-19): its keeper sells its school's rune stones (books
in the Christian towns) to members only; a non-member is refused on the message line. A party without a member of the guild
gets only "Members only." from its keeper and can only leave: no topics, no Learn, no Trade (the user, 2026-12-19). Memberships are sold by other
villagers, never at the guild, and never by walkers (they can be killed): in Laumkiemis the elder sells the Guild of
Fire's, Butvilė the weaver the Guild of Air's; the selected character joins. Each guild has its own house (its own
model): Laumkiemis has the Guild of Fire and the Guild of Air; Kernavė (plan
[kernave-guilds](../plan/solved/kernave-guilds.feature.md), the user, 2026-12-20) all but Light and Dark, each with a
highest rank (`shops.tsv` `rank`: no spell above it is sold, no rank above it taught): Fire, Air, Water, Body expert,
Earth, Spirit, Mind normal; its guilds sell rune stones and books, the expert spells too where the rank allows (spirit
and mind at expert only from Ambrosius's books, plan [magic-expert](../plan/solved/magic-expert.feature.md)). Their keepers (names are the agent's choice): Gintarė fire,
Vėjas air, Rusnė water, Žygaudas earth, Hedwig body, Morta spirit, Lubomir mind; each teaches its school and meditation,
the expert guilds the expert rank. The memberships: the steward Daugirdas Fire and Air, Milena Water and Mind,
Skirgaudas Earth and Spirit, Father Dietmar Body; one bought in Laumkiemis counts here too. Self schools (spirit, mind, body) have guilds on both
sides, Baltic ones only in larger Baltic towns. The other path's guilds serve on after the path choice, at the
prices of the party's [reputation](quests.md#reputation). Membership shows on the Awards page, under Guilds.
Medvėgalis (plan [pagan-shops](../plan/solved/pagan-shops.feature.md); the agent's choice) has the Guild of Earth, the school of
its proving grounds, its rank grandmaster (he teaches so far; its wares stay at expert): Visvaldas sells the Stone Skin and Tremor rune stones and rune sticks, no books; Gedvydė, in her
house by the green, sells the membership (the same one as Kernavė's).
