# Alchemy

Part of the [design](../design.md): the colours, mixing, elements, master and grey potions, weapon oils, foraging.

Foraged things (mushrooms, berries, herbs, roots) are reagents from the start, not only quest items: alchemy turns them
into potions, simple ones first, better ones later. Not the focus of the first map, but the items it gives are real
reagents. The mixing rules (the user, 2026-12-20; plans [alchemy-base](../plan/solved/alchemy-base.feature.md),
[alchemy-elements](../plan/solved/alchemy-elements.feature.md), [alchemy-grey](../plan/solved/alchemy-grey.feature.md),
[alchemy-grandmaster](../plan/items.alchemy-grandmaster.feature.draft.opus.md), [weapon-oils](../plan/solved/weapon-oils.feature.md)):
five basic colours, after printer ink, each from a reagent in an empty bottle by anyone, no skill: sky-blue (the Essence of
magic), rose (the Essence of health), yellow (the Essence of poison: an element, no use alone), white and dark (the polarity). A raw essence drunk restores 3 mana or health, whatever its power. An
essence with white protects or cures, with dark harms or arms (health + white: a Healing potion, magic + white: a
Mana potion, yellow + white: an antidote; yellow + dark: a poison
oil for weapons, a few minutes of poison damage). Mixing two potions needs Alchemy; a table `alchemy.tsv` (input1,
input2, result, rank) says every mix. The empty bottle: a glass bottle sold only by shops; a drinker with Alchemy at
expert or above keeps it, careful with potions, anyone else breaks it. Held item dropped on another in the grid. A
potion's power comes from the brewer's Alchemy power, their level x its rank's factor (1, 2, 3, 5): e.g. a Healing potion +5
health, +1 per 2 power; the two power rules: The elements, below.
The same potion on itself does nothing, it is one potion in two bottles: refused with a message, both kept (the user,
2026-12-26).
A wrong mix explodes, MM's way: inputs lost, the brewer hurt by the tier. White + dark makes grey, at master alone
(below, it explodes): grey with an essence gives effects over time, grey + sky-blue mana regeneration, grey + rose
health regeneration, for a while (Grey potions, below). A grandmaster alchemist remembers each pair that exploded in their hands
since reaching grandmaster and refuses it after (the first try still explodes).

## The base rules as built

**The base rules as built** (plan alchemy-base, the agent's choices, open to change). The reagents per colour:
sky-blue from bilberries and linden blossom, rose from lingonberries, St John's wort and chanterelles, yellow from fly
agaric and wormwood, white from snowdrops, dark from nightshade (two new reagents: snowdrops in the forest between the
river and the bog, nightshade at the bog's edge). Drunk alone, white and dark do nothing but a message ("it tastes of
nothing", "it burns the throat"); yellow poisons the drinker. A held reagent or potion dropped on an empty bottle or a
potion in a character's grid is brewed by that character (any other drop on an item is no room, as before); the
result takes the target's cell, the drop's message names it ("Rūta brews the Healing potion"); an unconscious one
cannot brew. A fighter with no Alchemy brews colours all the same, of the reagent's power alone, their
effects flat; a bought or found one has its row's fixed power (potions.tsv `power`: the Healing and Mana potions 10,
so +10 as before). The Mana potion: +5 mana, +1 per 2 power. The item box shows "Power: N". The explosion's damage by
the higher input's tier, physical, no resistance: a reagent, the bottle or a colour 2d4; a normal mix (or a potion no
row makes, as the Potion of might) 4d6; expert 6d8; master 10d10; grandmaster 20d10 (it can kill). The bottle an
expert keeps goes back where the potion was (else the first free cell; none: lost). The herb woman sells 12 bottles.
The look (the user, 2026-12-20): the empty bottle is the basic one; every potion is the same bottle with its coloured
liquid inside.

## The elements

**The elements** (the user, 2026-12-22; plan [alchemy-elements](../plan/solved/alchemy-elements.feature.md)). Five
elements now, fire, air, water, earth, body (the poison resistance later), no reagents of their own: colours mix as
printer ink. The rows (the mapping, the ranks, all numbers and prices the agent's, open to change):

| Essence | Colour | Mix | Rank | with white (expert) | with dark (expert) |
|---|---|---|---|---|---|
| fire | orange | rose + yellow | normal | Potion of fire resistance | Fire oil |
| earth | green | sky-blue + yellow | normal | Potion of earth resistance | Earth oil |
| body | violet | rose + sky-blue | normal | Potion of body resistance | Body oil |
| water | turquoise | green + sky-blue | expert | Potion of water resistance | Water oil |
| air | indigo | violet + sky-blue | expert | Potion of air resistance | Air oil |
| health | rose | a reagent | none | Healing potion (normal) | Wasting oil |

No row yet, they explode: yellow-green (green + yellow), kept for the poison resistance; sky-blue + dark, a mana drain
once monsters have mana. Drunk alone, an element's essence does nothing but a message. Only the grandmaster's
potions will be all black or a glowing black (the look open).

* **Power** (the user): a reagent has a power of its own (reagents.tsv `power`; the basic ones 1, stronger ones come
  with later regions). In a bottle: the brewer's Alchemy power + the reagent's. Two potions mixed: MAX(the brewer's
  Alchemy power, (power 1 + power 2) / 2), rounded down (the agent's).
* **Timed potions** last 30 game minutes a power (the user; tuned later). A resistance potion: + 5, + 1 per 2
  power, to its resistance; the Potion of might: + 5 might (a bought one's power is 10, 5 hours; one from an old save
  has none and lasts as power 1). Their bottle shows on the portrait, "Potion of might ends" when over. The same
  resistance from a spell and a potion does not add up: the stronger counts, the other goes on under it. The same
  potion drunk again replaces the first, a weaker one too (the agent's, as a spell cast again).
* **The elements' oils** are weapon oils as the Poison oil, the same numbers and length, damage of their element.
* **The Wasting oil** (rose + dark; the user: dark is damage, a sort of poison, a negative regeneration): the coated weapon's
  hit is no stronger, but the monster loses 1 health, + 1 per 10 of the oil's power, every 3 seconds for 30 (the
  agent's numbers). A new hit renews it, never adds up: the stronger amount stays, the ticks keep their time. It is a
  poison: the poison resistance cuts it, down to 1 a tick; the immune (ooze, bog ghost) do not waste. A death by it is a
  kill as any: experience, corpse, message. No one turns on the party for a tick. In turn mode it runs with the world,
  in the monsters' walk phase. The monster flashes at each tick, its info names it "Wasting" to who sees its states.
  It is kept with the map over a trip and in a save (a monster's wounds are not, as before).

## The master potions

**The master potions** (the user, 2026-12-22; plan [alchemy-master](../plan/solved/alchemy-master.feature.md); the names, mixes and
numbers the agent's, open to change). Each a mix at master; the first four timed as every timed potion:

| Potion | Mix | Does |
|---|---|---|
| Potion of the falcon | fire + air | attack + 5, + 1 per 2 power, blows and shots, as Bless |
| Potion of the bear | fire + body | damage + 2, + 1 per 4 power, blows and shots |
| Potion of oak bark | earth + body | armour class + 5, + 1 per 2 power, as Stone Skin |
| Potion of steam | the fire and the water resistance potions | both resistances + 5, + 1 per 2 power |
| Tempering oil | fire + water | hardens an item for good |

* The same effect from a spell and a potion: the stronger counts, as with the resistances.
* **Hardening**: the Tempering oil dropped on a weapon, a piece of armour, a ring or an amulet, worn or in the grid, is used
  up; the info box says "Hardened". When a hit would break it (Broken items, [Items](items.md)) it stays whole 80 % of
  the time. A broken or already hardened item, or an unconscious hand, refuses; nothing is lost. Drunk it does nothing.
* Skaistė, the charm seller in Kernavė, has two Potions of the falcon and two of oak bark (power 20), for a party with no
  master yet. Milda in Medvėgalis trains the master's rank; a Herbalist's class allows it once promoted.

## Grey potions

**Grey potions** (the user, 2026-12-20; plan [alchemy-grey](../plan/solved/alchemy-grey.feature.md); the names and numbers the
agent's, open to change). White + dark = the Grey potion, at master; alone it only tastes of ash. Its mixes, at master too:

| Potion | Mix | Does |
|---|---|---|
| Potion of slow healing | grey + rose | health back over time |
| Potion of the deep well | grey + sky-blue | mana back over time |

* 1 health or mana, + 1 per 10 power, every 10 game minutes, for 10 game minutes a power (not a timed potion's 30): 3 a time and
  60 in all at power 20. Also over a rest and on the road; it can wake an unconscious one; nothing past the maximum.
* Slow Mending and the slow healing do not add up: at every tick the stronger counts, and the one that lasts longer goes on
  alone. The same potion again replaces the first.
* Grey + yellow and grey + an element explode until the user wants them (open question 4).
* The Grey potion is never found or sold (only a master can use it, and it must not pass for a master's potion in Milda's
  quest); the two others are found as the other master potions are, no shop has them.

The bottles' necks tell the kinds apart beside the liquid's colour (plan alchemy-grey): milky glass on the resistances, black
on the oils, ash grey on the grey three, indigo on the falcon, leaf green on the oak bark, plain green glass on the others.

## Weapon oils

**Weapon oils** (the user, 2026-12-20; plan [weapon-oils](../plan/solved/weapon-oils.feature.md); the numbers the agent's,
open to change). An essence mixed with the dark potion arms: yellow + dark = Poison oil, Alchemy at normal. Held and
dropped on a weapon, in the grid or worn, it coats it and is used up; every hit with it, a bow's or a crossbow's shot
too, does extra damage of the oil's type, a part of its own beside the physical and an enchantment's, cut by the
monster's resistance ("Darius hits Giant rat for 9: 5 physical, 4 poison"). Poison oil: 2, + 1 per 5 power
(`potions.tsv`'s `coat` columns). It lasts 60 game minutes, + 10 a power (a game minute is a real second: 1 to 9 real
minutes); a new coat replaces the old one. The weapon shows a drop of the oil's colour in its corner, its info box
the damage and the time left; a message says when it wears off. A broken weapon is not oiled, a worn-off or a broken
one adds nothing. An oil dropped on the doll beside the weapon is drunk: the Poison oil poisons, the others only burn the throat. Saved with the weapon.

## Foraging

**Foraging** (plan foraging, 2026-12-15; the agent's choices, open to change). A region's `forage ITEM X Z [count N]
[radius METRES]` lines put reagents where they grow, spread round the point as a monster group; each spot is drawn
as its reagent's plant (reagents.tsv's `plant`, a decor row `plant_<id>`, walked through). Within 2.5 m and 60
degrees of the look (or 1 m, any way) the message line says "Chanterelles: Space to pick"; Space, F or a click on it
picks it: the item goes to the selected character's grid, else the next one's with room ("Darius picks
Chanterelle"; "No room for the Chanterelle", the plant stays). Picked, it is gone, remembered per
map and saved, until the region's [reset](time.md#reset). Pagirys: chanterelles and fly agaric in the forest, bilberries and lingonberries at the bog's edge,
St John's wort and wormwood by the fields, linden blossom under the village's lindens.

## Foraging is a knowledge

**Foraging is a knowledge**, not a skill (the user, 2026-12-15; plan
[foraging-knowledge](../plan/solved/foraging-knowledge.feature.md)): no levels, no ranks. The party picks while a
conscious member knows it; without, the hint says "Chanterelle: nobody in the party knows how to pick it" and Space
says "Nobody in the party knows how to forage the Chanterelle", the plant stays. Every herbalist knows it from birth
(knowledge.tsv's `start` names a tier 1 class too); a party without one learns it from Žieda the herb woman (120 gold,
[Lesson prices](skills.md#lesson-prices); the selected one). Why: in MM6-8 alchemy is strong until about level 20 and then fades; two levelled skills for the
same reagents (foraging and alchemy) are too much, one purchase that pays off early fits that arc. Rarer reagents in
later regions need nothing more: a harder one is placed harder to reach, not gated by a level.
