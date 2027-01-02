# Items

Part of the [design](../design.md): the item tables, pictures and the paper doll, enchantments, broken and unidentified items.

Decided in a grill (2026-12-11; plan data-tables). Tables in `content/tables/` as TSV, opened in a spreadsheet for
balancing. Items a file per kind in `content/tables/items/` (melee, ranged, armour, jewellery, reagents, potions,
quest, books, runes, scrolls, misc), one id space. No weight: the inventory grid is the limit. Unidentified items show as "Unknown"
and their type ("Unknown sword"); their magic (bonuses, effects) does not work until identified (user, 2026-12-11; plan
unidentified-items). Combat numbers as MM's:
a weapon's skill, damage dice, attack bonus, two-handed; armour's skill (light_armour, medium_armour, heavy_armour,
shield; plan character-skills-page) and armour value; any rank of the skill uses an item, unless its table gives an
optional rank requirement (user, 2026-12-11; plan item-skill-ranks). Every weapon and armour skill has at least one item
of the normal rank (the user, 2026-12-13; plan [mail-armour-item](../plan/solved/mail-armour-item.feature.md)):
medium armour's is the mail hauberk (armour 10, 120 gold), its starting item too, sold by the smiths Reinhold and
Kuzma; Kuzma alone teaches the skill (with spear; Reinhold's three lessons fill his tiles).

## Items to use

Apples, fish and lucky horseshoes (the user, 2026-12-28; plan [map-items](../plan/solved/items.map-items.feature.md)): dropped on a member's figure, as a
potion is drunk, and used up; who may: as for a potion. `use` in misc.tsv: `food N`, `skill_points N`; the info box says it.

* **Apple, dried, smoked and salted fish**: +1 day of food each, into the party's store, with no upper limit (past a tavern's fill too).
* **Lucky horseshoe**: +2 skill points to the member who uses it. Four lie round each of the five stables, one of them by its coach (the user, 2027-01-02:
  3 to 4 a map), and come back with the region's [reset](time.md#reset), every two years. In no shop and no loot; value 25.
* **Apple trees**: 2 to 4 by the yards of each settled region, one wild at Vilkakalnis. From 15 August to 30 November an apple a day off each tree, six a
  calendar year, by anyone (no foraging knowledge). Out of the season there is no fruit and no hint.
* **The fish**: Gaudrimas in Laumkiemis and Nezhdana in Belozersk sell them, [dear](trade.md#the-fishermens-prices).

## Readable items

**Readable items** (plan [invitation-letter](../plan/solved/invitation-letter.feature.md)): a book or quest item names a
`text`, `content/texts/<group>/<id>.txt` (plain lines, a blank line between paragraphs, `#` comments); its right-click
info box shows the text after the description, a gap before each paragraph, the long lines wrapped. The duke's letter of
invitation (a quest item, 1 x 2 cells, `tools/textures/letters.py`) is in the first character's grid at every new game.

## The item info box

**The item info box** (the user, 2026-12-21; plan [item-info-box](../plan/solved/item-info-box.feature.md)), the classic MM
look ([ui.md](../ui.md)): the picture, the name in gold, `Type: Light armour`, a line a number (`Damage: 3d3`, `Armour: +6`,
`Special: Might +3`), a description, `Value: 40` (0 for a quest item) and a red state: "Broken", "Not identified". Every item row has a `description`,
one to three sentences in our own world's voice (dry, concrete, Baltic; nothing from MM's texts): a reagent's ends with how
to use it, a quest item's starts "Quest item:". The Type comes from the skill, the slot or the kind; a `type` column
overrides it (a key, a letter). An unidentified item shows no description and `Value: ?`: both would tell what it is.

## Pictures and the paper doll

**Pictures and the paper doll**, MM6-8's way: one flat picture per item, the same size in the inventory grid (its grid
cells from its pixel size) and on the paper doll. A worn item is modelled on the doll's one base body and rendered
there (`tools/paper_doll.py`): its picture is its doll layer cropped to whole cells, its row's `doll_offset` that
picture's top left on the doll's picture; an item without one is centred on its slot's place. Weapons stand upright
in the hand, blade up, their pictures tight in MM's cells (a dagger 1 x 2, a sword 1 x 4, a staff 1 x 8, a spear the
grid's 9 rows): long ones are shorter on the doll than in the world. A helm, boots, gloves, a belt and a cloak
need no skill (MM's way); body armour and shields do. Slots: main hand (a two-handed weapon
takes the off hand too), off hand, ranged (its own slot: everyone shoots and swings without a swap), head, body,
cloak, belt, hands, feet, neck, six rings. A piece may cover several slots (armour with boots: `covers body feet`).
**Folded items** (plan [foldable-items](../plan/solved/foldable-items.feature.md)), MM6-8's way: a foldable item lies
folded in a grid (a character's, a shop's) and while dragged, and shows whole on the doll and in its info box. It is
foldable when `<picture>_folded.png` lies beside its picture; its cells come from that one. The only one now: the cloak,
2 x 1.
The pictures are `media/textures/inventory/<id>.png`, 64 pixels a grid cell; the worn items' by `tools/paper_doll.py`,
the others rendered flat from the item's model by `tools/item_pictures.py` (a placeholder tile where no model exists
yet).

## Weapon ranges

**Swords** (the user, 2026-12-29; plan sword-types): nine one-handed, +0 to +16 in steps of 2 (3d3, recovery 1.8), and eight
two-handed, +0 to +21 in steps of 3 (4d5, recovery 2.2; the Sword skill too, no shield and no second weapon beside them).
They differ in the attack bonus, which counts on the damage too, and in the picture. The Sword skill starts with the wooden one;
smiths sell up to the steel ones, Wendel the knight's and the Order's; the Curonian, damask and duke's swords and the
flame-bladed, headsman's and giant's ones are found only. No relics among them (plan relic-weapons).
**Maces** (the user, 2026-12-29; plan mace-types): nine, one-handed only, +0 to +16 in steps of 2 (1d6, recovery 1.6): the crude
mace (a stone on a stick, the Mace skill's start), club, iron mace, war hammer, flail, morning star, buzdygan, knight's mace and
hetman's bulava. Smiths sell up to the iron mace, Kęstas, Kuzma and Wendel the war hammer, Wendel the flail, Kęstas and Wendel
the morning star, Kuzma the buzdygan; the knight's mace and the bulava are found only. A flail or a hammer has no rule of its
own: the Mace skill brings the armour piercing and the stun. Their pictures are 1 x 3, the hammer and the flail 2 x 3.
**Daggers** (the user, 2026-12-29; plan dagger-types): seven, +0 to +12 in steps of 2 (1d4, recovery 1.2): the kitchen knife
(the Dagger skill's start), hunting knife, dagger, long knife, misericord, rondel dagger and damask dagger. The traders and smiths
sell the hunting knife and the dagger, Kęstas and Kuzma the long knife, Wendel the misericord and the rondel dagger; the damask
dagger is found only. Two in the hands of an expert do as much a second as two duke's swords of a master. Their pictures are
1 x 2, the long knife 1 x 3.
**Axes** (the user, 2026-12-29; plan axe-types): nine one-handed, +0 to +16 in steps of 2 (1d9, recovery 2): the rusty
wood axe (the Axe skill's start), carpenter's axe, bearded axe (`axe`), war axe, steel axe, Semigallian axe, rider's axe, boyar's
axe and voivode's axe; eight two-handed, +0 to +21 in steps of 3 (2d10, recovery 2.4): the felling axe, long axe, bardiche,
halberd, poleaxe, Order's halberd, prince's poleaxe and oak-feller. Halberds and poleaxes are axes: the Axe skill, its ranks and
teachers. The village smiths sell the carpenter's, bearded and felling axes, Kęstas and Kuzma the
bearded, war and steel axes and the long axe, Kęstas the halberd, Kuzma the rider's axe, the bardiche and the poleaxe; the
Semigallian, boyar's and voivode's axes, the Order's halberd, the prince's poleaxe and the oak-feller are found only, the rusty
and the felling axe never. Their pictures are 1 or 2 x 3, the two-handed 2 x 6 to 2 x 9.
**Staves** (the user, 2026-12-29; plan staff-types): six, all two-handed, +0, 3, 5, 8, 10 and 13 (2d4, recovery 2): the hazel
branch (the Staff skill's start), staff (iron-shod), pilgrim's staff, iron-bound staff, krivūlė and amber staff. A staff gives no
spell points nor power of its own (the enchantments do). The village smiths and Kęstas sell the staff, Kęstas and Wendel the
pilgrim's staff, Kęstas and Gailius the iron-bound staff, Gailius the krivūlė; the amber staff is found only, the branch never.
Their pictures are 1 x 8, the krivūlė 2 x 8.
**Spears** (the user, 2026-12-29; plan spear-types): ten, +0 to +18 in steps of 2 (1d10, recovery 2; the Leitis spear 2d10,
1.9): the flint spear (the Spear skill's start), pitchfork, spear, boar spear, fishing trident, steel spear, knight's lance,
war fork, winged spear and Leitis spear. Forks and tridents are spears: the Spear skill, its ranks and teachers; all are
two-handed until a master holds them in one hand, a shield in the other. Tautvydas sells the pitchfork, the smiths the spear,
Gailius and Kuzma the boar spear, Kuzma the fishing trident and the war fork, Kęstas the steel spear, Wendel the knight's
lance; the winged spear is found only, the flint and the Leitis spear never. Their pictures are 1 x 9, the pitchfork, the
trident and the war fork 2 x 9. A smith's long wares stand first on his shelf, so that it fills one page.
**Finds**: a treasure level is a band of values, the top one open: above 700 gold an item's chance falls as its value rises
(3500 gold: a fifth of a 700 gold one's), for every kind. The training weapons are never found.
A range's numbers side by side: `tools/weapon_range.py sword`.

## Leitis gear

**Leitis gear** (plan [leitis-gear](../plan/solved/leitis-gear.feature.md)): the duke's guards' mail coat with the red surcoat,
pavise, conical helm and long spear, the best of their kind short of relics, for anyone with the skill at master (the helm
needs none). The spear, the top of the spears (+18, plan spear-types), is held in one hand by a master, as every spear,
so that it goes with the shield. Nobody sells or drops them yet.

## Enchantments

**Enchantments**, MM's random bonuses on a base item ("Long sword of Fire"): one table (`enchantments.tsv`); each
applies to weapons, worn items (armour and jewellery: the protections) or any, and every effect has at least one row
(plan repair-identify-in-use, numbers open to change). The attributes, hit points, spell points and armour come small at
treasure levels 1 to 4 or 5 (1d5, ×1.5 price); Might, Intellect, Personality and Accuracy have a great form at levels 3 to
6 (2d5+5, ×3), armour at 4 to 6 ("of Stone Walls", 2d4+5, ×4); the six resistances and the four weapon damages (fire,
frost, air, earth) start at level 2. The lowest level is the Identify item power needed, so the great ones need more.

## Broken items

**Broken items** (plan [repair-skill](../plan/solved/repair-skill.feature.md), MM's). A monster's `break` column
(monsters.tsv, a percent: the ooze 10, the old bear 8, the withered keeper 6, the Order's
and the Leitis guards 5, the drowned walker 4; other beasts none) is the chance that a hit of it that lands breaks one of
the victim's worn items, picked at random among the unbroken ones (weapons, armour, rings, amulets): "Ooze bites
Darius for 4; Darius's Sword breaks!". A broken item (`Item::broken`, saved) stays worn but gives nothing: no armour,
no damage (a broken weapon fights as the fist), no enchantment; it is drawn red in the grid, on the doll and in a
shop, its info box says "Broken" and the Repair power it needs; it sells for a quarter. Mending: an item's
difficulty is its value over 30 gold, rounded up (a sword 4, plate armour 10, an enchanted ring by its enchanted
value); a character's Repair power is the skill's level times its rank's factor, as Identify item's (normal 1, expert
2, master 3), grandmaster mends anything. A right-click on a broken item on the character's screen: the party's
best conscious repairer tries; a refusal says what it needs ("The Plate armour needs Repair 10: best is Darius with
4"). Shops mend for a share of the value (shops.tsv `repair`, 20 % at the smith and the herb woman), haggled as
prices; the smith mends the kinds he buys (weapons, armour), the herb woman rings and amulets (`mends jewellery`).
Worn items are mended in a shop once taken off (the shop page shows the pack). A hardened item breaks at one of five such
hits only ([Alchemy](alchemy.md), The master potions).

## Unidentified items

**Unidentified items** (plan unidentified-items, 2026-12-11). An item the party has is its row, the enchantment on it
(with its rolled amount) and whether it is identified (`Item`, `src/rules/item.h`: plain values, saved as they are).
Found unidentified: every enchanted item, and a row whose `identify` column is above 0 (potions; plain gear is known).
Until identified it shows as "Unknown" and its type (a weapon's skill, armour's slot, ring, amulet, potion: "Unknown
ring") with a `?` mark on its picture; its plain numbers (damage, armour) work, its magic does not, and its value is
hidden. Identifying: the Identify item skill, MM's way. An item needs a power (its difficulty): the larger of its row's
`identify` and its enchantment's lowest treasure level (1 to 6); a character's power is the skill's level times its
rank's factor (normal 1, expert 2, master 3), grandmaster identifies anything. A right-click on an item on the
character's screen: that character tries; a refusal says only that it failed ("Eglė cannot identify the Unknown potion"),
neither it nor the info box what power it takes: the player finds out (the user, 2026-12-22: the game keeps small secrets, it
does not push them in the player's face; plan identify-no-hint). Once identified, it stays so. An unidentified potion can be drunk (MM's way): its effect applies,
the message names it "Unknown potion" (plan inventory-ux). Later (their plans): picking an item up in the world tries the best
identifier in the party; a scroll or spell may identify one. Shop price (the shops' plan,
MM's "sold cheap"): a shop buys an unidentified item for its base row's sale price alone, no enchantment factor, and
halved; an identified one at its value (`itemValue`: the row's value times the enchantment's price factor).
