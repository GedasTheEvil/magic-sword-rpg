# Magic

Part of the [design](../design.md): the spells, learning and casting them, the spellbook, buffs, scrolls, the magic shop.

The spells of the elemental (fire, air, water, earth) and self (spirit, mind, body) schools: the normal rank (plan
[magic-normal-spells](../plan/solved/magic-normal-spells.feature.md)), then the expert and master ones (below). One row per spell in
`content/tables/spells.tsv`: school, rank, mana, recovery, target and the per-rank amount, size and length. Names and
effects are our own.

| School | Spells |
|---|---|
| Fire | Torchlight (a light round the party), Fire Resistance, Fire Bolt |
| Air | Far Sight (monsters on the minimap), Feather Fall, Sparks (balls in a fan that bounce and lie as mines) |
| Water | Water Resistance, Water Jet, Life Water (maximum health up) |
| Earth | Stone Skin (armour class), Tremor (hurts the monsters on the ground near) |
| Spirit | See Life (the monsters' health and states in their info), Bless (attack), Turn Undead |
| Mind | Steady Mind (guards against fear), Mind Blast, Strong Mind (maximum mana up) |
| Body | First Aid, Cure Weakness (a recent one), Heal |

The expert rank (plans [magic-expert](../plan/solved/magic-expert.feature.md) and
[magic-expert-effects](../plan/solved/magic-expert-effects.feature.md); names and numbers the agent's, open to
change): learned and cast by an expert of the school and above.

| School | Spells |
|---|---|
| Fire | Bursting Flame (a bolt that burns everyone near where it hits), Circle of Flames (the ring), Burning Blade (fire on one's weapons), Quickening (haste) |
| Air | Air Resistance, Thunderbolt (the soonest ready again, the dearest), Wind Wall (half of every arrow) |
| Water | Ice Spear, Icy Breath (every monster ahead), Water Walk (over deep water, [Movement](movement.md)) |
| Earth | Earth Resistance, Flying Stone (the hardest; hits flyers, as Tremor does not), Heavy Feet (slows), Knock Down (stuns) |
| Spirit | Lift Curse, Battle Song (the damage of every blow and shot), Held Soul (no blow kills) |
| Mind | Free Limbs (paralysis, the bog ghost's), Dread (frightens), Calm |
| Body | Body Resistance, Cure Poison, Blight, Slow Mending (health back every 10 minutes) |

* An expert bolt (Thunderbolt, Ice Spear, Flying Stone, Blight) does more damage a second than its school's normal one, at
  every rank, and less a point of mana: the normal one stays the choice of a long day. Not so Bursting Flame on one
  target: at skill 5 it does 6.1 a second against Fire Bolt's 6.7 and passes it from skill 7; its worth is the others near.
* The cures take off a condition set in at most an hour a level ago (a day at master, any age at grandmaster).
* Bursting Flame: 3 m round where it hits (4 at grandmaster), a wall too; whoever has something between is spared. No spell
  of the party's ever hurts the party (the ring: the user, 2026-12-22; the burst: the agent's choice).
* Circle of Flames: 6, 8, 10 m, flyers too, through every wall. Icy Breath: 8, 10, 12 m, 30 degrees to each side of the
  look, only what is in sight.
* Burning Blade is a weapon's coat, as an oil's ([Alchemy](alchemy.md)): one takes the other's place.
* Quickening takes speed points off every recovery (blows, shots, spells). When it ends each one is weak, MM's price: a rest
  or Cure Weakness helps; one that ended a night ago on the road is slept off.
* Held Soul: health stops a point above the death; its end kills no one. Slow Mending works on the unconscious (they can
  wake), over a rest and a journey.
* **Conditions on a monster** (plan [monster-conditions](../plan/solved/monster-conditions.feature.md); real seconds, not
  saved): slowed (a half, a quarter, an eighth of its speed by rank, twice as long between two blows; in turns it strikes
  every second round), stunned and held (it stands, no blow, no shot, no spell), frightened (it flees, then comes back or
  goes home; a hit ends it), calmed (it goes home and does not notice the party; a hit on it ends it, one on its kin does
  not). Calm alone does not anger. The resistance to the spell's type cuts the length, under a second it does not take;
  the undead resist mind. Calmed people stay provoked: when the calm ends they fight on.
* Each further stun, hold, fright or calm on the same monster lasts half the one before, each kind counted by itself,
  forgotten once it has been free of that kind for 60 seconds: no boss is held without end (a stun 3 + 1.5 seconds a
  minute). A slow does not wear off so: it still fights.
* Ice Spear and Icy Breath slow whom they hurt by half for 5 seconds.
* The master rank (plan [magic-master](../plan/solved/magic-master.feature.md); names and numbers the agent's, open to change): learned
  from books (plan [magic-master-teachers](../plan/solved/magic-master-teachers.feature.md)), the elements' from stones too once plan
  [rune-stones-master](../plan/magic.rune-stones-master.feature.draft.sonet.md) is built, or cast
  from scrolls and rune sticks at level 7, master.

| School | Spells |
|---|---|
| Fire | Falling Fire (12 balls out of the open sky round a target), Sea of Flames (every monster in sight, inside alone), Burning Cloak (burns every enemy within 3 m, every 3 seconds) |
| Air | Crushing Air (one in sight, at once, past any tree), Unseen (no monster notices the party) |
| Water | Ice Burst (a burst that slows), Way Home (to a town's coach stop) |
| Earth | Stone Rain (a burst), Soften Stone (one turned to stone; nothing does that yet, nobody sells it) |
| Spirit | Call Back (one dead at most a day a level: 1 health, weak), Shared Bread (the party's health in one pot, some more on top, dealt out evenly), Soul Lash (one within 4 m, at once) |
| Mind | Clear Mind (one insane; nothing drives anyone so yet, nobody sells it), Great Dread (every enemy in sight runs), Mind Storm (a bolt) |
| Body | Cure Disease, Heavy Hand (a bolt), Ward of the Flesh (keeps ills off each one, one a level) |

* Falling Fire's balls fall within 8 m of the target, denser in the middle, one after another for 4 seconds; each burns all
  within 2 m of where it lands. A roof takes a ball: whoever is under it is spared. Never the party.
* Burning Cloak leaves alone whatever means no harm (beasts, guards, villagers) and the calmed. In turn mode once a round.
* Unseen: no monster comes, one that hid keeps hiding, a shy beast stays; the hated party is let be. A blow, a shot, a spell at
  a monster, a burn of the cloak or a chest opened ends it; refused while one is after the party. It hides from no trap, and
  a rest near enemies stays refused.
* Way Home asks which town: those of the regions the party has been to that have a coach stop, the one it is in too. No
  day, no food, no gold; out of a cave as well; helpers and followers come along. Refused with an enemy within 30 m (the
  rest's rule). No quest shuts the party in a place today; one that does must refuse this spell too.
* Spirit, mind and body (plan [magic-master-self](../plan/solved/magic-master-self.feature.md)) have master scrolls only, no sticks.
* Call Back raises no one of stone and no one dead longer than its limit: they are the temple's. The dead keep the minute
  they died. With the whole party down nobody is left to cast it: it fades and wakes as after any fight.
* Shared Bread counts whoever lies unconscious (below 0) and wakes them; not the dead, not the stoned. With less than 1
  health for each it is refused.
* Ward of the Flesh keeps off weak, poisoned, diseased, paralysed and stoned, from monsters and traps; each ill kept off is
  one less, counted for each character alone. The haste's weakness still comes.
* Great Dread leaves out beasts, guards and villagers that mean no harm.
* Left out of MM's list on purpose: the great leap (a dungeon's way must stay the checker's) and recharging wands (none).
* Rune stones, up to expert: fire, air, earth, water and Cure Poison (built so far; the rule: [Where spells come from](#where-spells-come-from)); each has a rune stick too. Books and scrolls: all. A
  master's book, under gilt bands, is sold by Ambrosius in Ritterburg and, for a party that would rather not go to the Order, by
  the merchant Wendel in Kernavė, one of each a week, whatever the party's path (the agent's choice); no shop has Soften
  Stone's and Clear Mind's while nothing turns to stone or insane. A book costs 40
  gold a mana, at least 160; a stone 15 % less; a scroll or a stick a third of the book or the stone. A master's scroll
  costs 13 gold a mana (Crushing Air and Stone Rain, bought as they can be, 20: a week's one must not fell the old bear
  cheaply), its stick 15 % less, and has a look of its own (gilt). The charm house in Kernavė has one each of Way Home, Sea of Flames, Crushing Air, Great Dread and the Stone Rain stick,
  the scriptorium in Ritterburg Call Back, Cure Disease and Shared Bread; the rest are found.

## Where spells come from

The user, 2026-12-15: spells are learned from two sources. The Christian towns sell spell books (letters and a tongue to read
them). The Baltic magic shops sell **rune stones** (rune lore to read them) for fire, air, water and earth at normal and
expert rank, for the normal spells of spirit, mind and body (the user, 2026-12-20) and for Cure Poison (an expert spell).
**Rune stones: the elements up to grandmaster, the self schools up to master. Books: the elements up to master, the self
schools up to grandmaster** (the user, 2026-12-30; this replaces "the self schools from expert up only from books", a line
of 2026-12-15 kept on by mistake). Not built yet: the self schools' expert stones besides Cure Poison (plan
[rune-stones-self-expert](../plan/magic.rune-stones-self-expert.feature.draft.sonet.md)), the master stones (plan
[rune-stones-master](../plan/magic.rune-stones-master.feature.draft.sonet.md)) and the grandmaster rank (plan
[magic-grandmaster](../plan/magic.magic-grandmaster.feature.draft.opus.md)). Grandmaster ranks and Light / Dark follow the party's path
([The path](party.md#the-path)).

## Learning

**Learning:** a spell book (`teaches` column) or a rune stone (`runes.tsv`: every school's normal spells, spirit, mind and body too, plan [self-runes](../plan/solved/self-runes.feature.md))
dropped on a character's paper doll teaches its spell when the character has the school at the spell's rank; the item
is used up. Learning plays one generic sound for every school (a chime), no character voice: voices come later as a voice set per character, if ever (the user, 2026-12-21; plan [action-sounds](../plan/solved/action-sounds.feature.md)). A spell book or rune stone takes **2 x 2 cells** of the inventory grid (the user, 2026-12-19). **One look per school and rank** (the user, 2026-12-16): every normal fire book looks the same, every
normal fire rune stone the same; expert fire books share another look, expert fire stones another, and so on for every
rank and every school. A book's or stone's picture never tells its spell (its name and info do). The **rune stones' looks** (plan
[rune-stone-looks](../plan/solved/rune-stone-looks.feature.md)): rendered stones, the school's symbol large in its
colour, the rank in the stone and in the signs cut below the symbol, fixed per school (never per spell): normal a rough
grey river stone, the symbol alone; expert dark slate ground smooth, one sign in chalk; master polished dark stone with
pale veins, two signs in silver; grandmaster near-black, mirror polished, amber veins and an amber inset in gold, three
signs in gold. Pictures for every school up to master, the elements at grandmaster too (25, `tools/rune_stones.py`). The **spell books' looks** (plan
[spell-book-looks](../plan/solved/spell-book-looks.feature.md)): rendered closed books, the leather in the school's
colour, the school's symbol on the cover, the rank in the binding: normal plain worn leather, the symbol pressed in and
painted, a strap with a wooden toggle; expert raised bands on the spine, silver corners, the symbol inlaid in silver;
master tooled leather with gilt lines, gilt corners and bands, a clasp, gilt page edges; grandmaster a gold frame set with
amber, the symbol in gold relief, two clasps. Spirit's pale leather takes darker metals (old silver, old gold). Books exist
for every school from normal to master, grandmaster for spirit, mind and body (24 pictures, `tools/spell_books.py`). Each school a class starts with brings its first spell's book or stone in the grid. Its reader needs its
letters and tongue, or rune lore ([Knowledge](skills.md#knowledge); plan letters-runes).

## The spellbook

**The spellbook** (the user, 2026-12-16; MM6's look, plan magic-normal-spells): a parchment page, one school shown at
a time. A 3 x 4 grid: the school's framed picture in the first cell, its spells in the other 11, each in a fixed slot
(the school's rows in spells.tsv's order); a square picture (no circles, no ovals) with the spell's name under it in a
small font; an unknown spell's slot is empty parchment. The hovered spell shows in full colour, the others in grey at
0.75 opacity. The known schools' bookmarks down the page's right edge: a picture only, the school's name in a tooltip
on hover. The right button held on a spell: MM6's info box (left the picture, the school, the mana; right the name,
what it does, a line per rank). Buttons along the bottom: Quick spell (then a click on a spell sets it; Z on a hovered
spell does too) and Close.
**Casting:** C opens the spellbook; Z sets the quick spell. A click casts: a monster spell aims (a click on a monster, Q the closest, Escape cancels), a
character spell asks whom (a portrait or 1 to 4), the others cast at once. Z casts the selected character's quick
spell (the next ready one's when it recovers): at the closest monster, on the caster for a character spell. A spell
costs its mana and its caster waits its recovery (less the speed bonus, as a blow). Bolts fly as glowing balls in the
school's colour, light round them; a wall, a tree or a building stops them. Damage is the school's type, resisted by
the monster's resistance.

## Walls

**Walls** (the user, 2026-12-22): a spell that flies (the bolts, Sparks) is stopped by walls and the ground, or bounces
off them. A spell that hits all round the party (Tremor; the expert fire ring Circle of Flames) works through every wall: each monster in its radius is hit,
seen or not, and the party is not hurt.

## Buffs

**Buffs:** a spell that lasts is a buff with an end time in game minutes, on the party (Torchlight, Far Sight,
Feather Fall) or on characters (the resistances on each, Stone Skin, Bless, Life Water, ...). The party's show as
icons at the view's top left, a character's along its portrait's top; a hover tells the minutes left. A cast again
renews, never stacks. The message line says when one ends.

## As built

**As built** (plan magic-normal-spells, the implementer's choices, open to change):
* Without See Life a monster's info hides its health ("? / max", an empty bar) and, below expert, its states.
* The minimap shows monsters only under Far Sight, across its whole square at any zoom, on land not seen too (plan far-sight-dot-colours): red the living ones that threaten
  the party (hostile, or on it just now); light green the other living ones and the walkers; yellow the unlooted corpses;
  from expert blue the items on the ground (lying ones, and plants while the party can forage); from master light blue the
  armed traps and the chests with something in them (a trapped chest one dot); at grandmaster white the shut secret
  doors. Traps, chests and doors show whether perceived or not, behind a shut secret door too.
* Torchlight's radius by rank: 15, 20, 25, 30 m (the lantern of every night outdoors: 10 m, weaker; Time). Feather Fall prevents a fall's damage (Movement,
  Falling).
* Turn Undead (the `undead` column of monsters.tsv): the undead in sight within 30 m flee for its length; at normal
  only the unhurt; any hit ends it.
* Steady Mind refuses a new fear while it lasts.
* Sparks (the user, 2026-12-16; MM6-8's): thrown in a fan, they fall and bounce off the ground and walls, then lie
  glowing on the ground for 4 seconds of real time (4 game minutes), like mines: the first monster that comes near
  (0.8 m past its edge) or that one meets in flight takes a spark's damage; unused ones fade.

## Spell scrolls

**Spell scrolls** (the user, 2026-12-20; plan [spell-scrolls](../plan/solved/spell-scrolls.feature.md)): a spell
cast once from an item, by anyone, no mana. The Christian form a scroll (2 x 1 cells), the Baltic one a rune stick (1 x 2,
read with rune lore), the same otherwise. Dungeons whose puzzles need a spell (the Sorcerer's proving grounds:
plan [sorcerer-proofs](../plan/quests.sorcerer-proofs.feature.draft.opus.md); the first, the fire proving grounds in Pagirys,
needs Fire Bolt; the other three in the three regions of the duke's errand: water Belozersk, earth Medvėgalis, air Ritterburg) have a magic shop in their town that sells the scrolls.
As built (the implementer's choices, open to change):
* Every normal spell has both, `scroll_<spell>` and `rune_stick_<spell>` (`items/scrolls.tsv`), cast at level 5,
  normal rank (an expert spell at expert, a stick only where it has a stone); one look per school and rank. The price: about a third of the book's or the stone's.
* The looks are rendered (plans [spell-scroll-looks](../plan/solved/spell-scroll-looks.feature.md),
  [rune-stick-looks](../plan/solved/rune-stick-looks.feature.md)). A scroll: rolled parchment, its spiral at
  the left end, a ribbon in the school's colour, a large wax seal with the school's symbol pressed in; normal rough
  parchment and a thin ribbon, expert finer parchment, a broad ribbon and wooden rods, master vellum, gilt rods and a
  gilt rim round the seal, grandmaster gold rods set with amber, a brocade ribbon, a gold seal case. A touch per
  school: fire singed, water damp stains, earth sand, spirit gilt letters at the loose edge, body herbs between the
  turns. 24 pictures (`tools/spell_scrolls.py`): every school to master, spirit, mind and body at grandmaster. A rune
  stick: the school's wood (fire charred at the top, air thin and twisted, water dark alder, earth a knotted bent
  root, spirit pale ash with a bird at its head, mind black elder, body honey-coloured lime), the symbol on a peeled
  face, the signs of the school's rune stone of the rank cut above and below; normal a raw branch in its bark, expert
  peeled, cord at the ends, master oiled old wood, silver rings and cuts, grandmaster near-black polished wood, gold
  rings and cuts, an amber knob. 20 pictures (`tools/rune_sticks.py`): a stick where a stone is, the elements to
  grandmaster.
* Cast by dropping it on the paper doll of who reads it (as a potion is drunk): the screen closes, an aimed spell is
  aimed as from the spellbook. It is gone only once cast: Escape, or no monster in view, keeps it.
* A scroll needs Letters and Latin (as the spell books), a rune stick rune lore: a Baltic Fighter reads sticks, not
  scrolls. The insane, and who cannot act or is still recovering, cannot; a cursed one's fumble loses it.
* The Guild of Fire in Laumkiemis sells sticks of Fire Bolt and Torchlight, the Guild of Air all three air ones, to
  members as their other wares. Every guild buys scrolls. Kernavė's guilds sell none, the magic shop there does.

## Magic shop

**Magic shop** (the user, 2026-12-21; plan [magic-shop](../plan/solved/magic-shop.feature.md)): open to all, not a
guild; sells scrolls or rune sticks, rings, amulets, belts, boots, gloves and cloaks, some enchanted, some plain. Shops
never sell unidentified items. It teaches identify item and repair. Most towns have one; Pagirys does not.
As built (the implementer's choices, open to change): the first is Kernavė's, Skaistė's charm house in the Baltic
district by the square. The town serves both faiths, so it sells scrolls and rune sticks. Six enchanted pieces lie beside
the plain stock, rolled on its rings, amulets, belts, gloves, boots and cloaks from `enchantments.tsv` (treasure level 1 to 3, the great Might, Intellect, Personality and Accuracy among them),
one of each, dearer by the enchantment's price factor. The roll hangs on the party's names and the week: other pieces
each First Day ([Trade](trade.md), Restocking). It buys and identifies scrolls, jewellery and armour. With none in Pagirys, the sticks of Fire Bolt for the
fire proving grounds come from Laumkiemis' Guild of Fire (its members), or from Kernavė by coach.
Skaistė also has two Potions of the falcon and two of oak bark ([The master potions](alchemy.md#the-master-potions); plan alchemy-master).
