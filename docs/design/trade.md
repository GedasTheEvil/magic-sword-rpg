# Trade

Part of the [design](../design.md): shops, prices, haggling.

Plan [village-shops](../plan/solved/village-shops.feature.md) (2026-12-17; the agent's choices, open to change).
`content/tables/shops.tsv`: a row per shop, its keeper (an npcs.tsv person, one shop each), its stock (`ITEM N...`, whole
again each First Day: Restocking, below), the item kinds it buys and identifies (the files of items/), its identify fee and
its fill price. On the building screen the keeper has a **Trade** button; it opens the shop's page (plan building-screen):
the action bar shows Buy, Sell, Identify (with a fee), Repair, those the shop has, Back and Leave; a field over the picture
holds a grid in the inventory's cells. Buy: the wares on the shelf (16 x 9 cells; more than fit lie on a next shelf: Buy again or the wheel, the heading says so), one picture per item with its
count, the pointed one's price and stock in the heading; a click buys one into the selected character's grid
(identified: the keeper says what it is), refused without the gold, the room or the stock. Sell and Identify: the
selected character's pack (14 x 9, the doll's items stay on); what the shop does not buy (or cannot identify) is dim; a
click sells it for its price, or identifies it for the fee. 1 to 4 or a click on a party bar portrait picks who trades.
Escape goes back to the talk. A keeper with a fill price sells food (below). The message line says each trade or why not ("Not enough gold: the Bronze sword costs 100", "No room in Egle's pack
for the Bronze sword", "Tautvydas does not buy the Healing potion").

Prices: a shop asks the item's value and pays 30 % of it (`itemValue`; an unidentified one its base row's value alone,
halved: [Items](items.md)), at least 1 gold. The trader's Merchant skill haggles: its power (the level times the rank's
factor, normal 1, expert 2, master 3, as Identify item's) up to 30 takes that many percent off the price and adds as
many to the share; grandmaster the full 30 (buys at 70 %, sells at 60 %: never a profit). The first map's: the smith
Tautvydas (weapons and armour; buys and identifies melee, ranged and armour for 20 gold), the herb woman Žieda (healing
potions, antidotes and three herbs; buys and identifies potions and reagents for 10), the tavern keeper Rimgailė (food,
5 gold for 7 days). Without a shared tongue with the keeper the prices are 30 % worse ([Party](party.md), Knowledge; plan
[languages](../plan/solved/languages.feature.md)); the party's [reputation](quests.md#reputation) moves them up to 25 % either way. Kernavė's (plan kernave-districts; the agent's choice): the Germanic
merchant Wendel (swords, maces, helmets, shields, plate, jewellery, prayer books, the master's spell books; buys and identifies those kinds for 25 gold)
and the Slavic fur trader Radko (sable furs at 80 gold, a gift for plan
[errand-gifts](../plan/solved/errand-gifts.feature.md); leather and wool, a composite bow; buys and identifies armour,
ranged and misc for 20). The smith and the herb woman mend broken items for 20 % of their value (a
Repair tile; plan [repair-skill](../plan/solved/repair-skill.feature.md)): the smith weapons and armour, the herb
woman rings and amulets. Kernavė's Baltic trades (plan
[kernave-shops](../plan/solved/kernave-shops.feature.md); the agent's choice): the innkeeper Aldona (food, 10 gold for 10 days), the trader Saulius (healing and mana potions, antidotes, bottles, cloaks, boots, belts, rings, an amulet,
knives; buys and identifies all but books, runes and scrolls for 20) and the smith Kęstas (more of the
village smith's arms and armour, a composite bow and plate; buys and identifies melee, ranged and armour, repairs at
20 %). Medvėgalis' (plan [pagan-shops](../plan/solved/pagan-shops.feature.md); the agent's choice),
a village's: the tavern keeper Ringailė (food, 7 gold for 10 days; a bed, 5), the trader Rimtautas, who speaks the Olden tongue too
(healing potions, antidotes, bottles, herbs, cloaks, boots, belts, knives, a ring; buys and identifies all but
books, runes and scrolls for 20), the smith Gailius (the village smith's kind of arms and leather, no plate; repairs at
20 %) and Visvaldas of the Guild of Earth (below). Belozersk's (plan
[slavic-shops](../plan/solved/slavic-shops.feature.md); the agent's choice): the trader Zavid (sable furs 80 gold, fox furs 30,
beeswax 12, honey 8, potions, antidotes, bottles, cloaks, boots, belts, knives; buys and identifies all but books,
runes and scrolls for 20), the smith Kuzma (Kernavė's kind of arms, a composite bow, leather and fur armour, a mail
hauberk, no plate or crossbow; repairs at 20 %) and the tavern keeper Lyubava (food, 10 gold for 10 days; a bed, 8).

Restocking (plan [quest-goods-sold-out](../plan/solved/quest-goods-sold-out.bug.md), 2026-12-24; after MM's, confirmed by the user, 2026-12-26): on each First Day every shop has
its whole stock again, and other enchanted pieces. The shelf changes when Trade is taken; what the party sold is not put
on it. So nothing a quest needs from a shop runs out for longer than a week.

Food (the user, 2026-12-26 and 2026-12-28; plans tavern-food-days, food-as-days): a tavern has a number of `days`
and a `fill_price`, the gold for filling the party's food from 0 up to them. Buy food fills it **up to** that many days
and never stacks: "Buy 4 days of food for 3 coins" is the days missing and their price, their share of the fill price
rounded up (at least 1 coin). A party with as much or more sees the tile greyed, "You have food enough", and keeps what
it has. Too little gold for the whole fill: refused, no part is sold. The price is fixed: no haggling, tongue or
reputation moves it. Laumkiemis' tavern fills 7 days for 5 coins (the user: food is cheap). The others are the agent's
choice, open to change: Kernavė, Ritterburg and Belozersk 10 days for 10, Medvėgalis 10 days for 7. The tile and its
messages say coins; the rest of the game says gold. No tavern has fewer days than the longest road on foot out of its
region takes (a unit test).

A keeper with a `bed` price has a **Rent a room for N** tile after Buy food (plan
[tavern-bed](../plan/solved/tavern-bed.feature.md); the agent's choices): the gold, then a night as a rest gives it
(health, mana, the conditions a rest cures) with no food eaten and no look for enemies. It takes 8 hours, or on until dawn
when that is 8 to 12 hours off: gone to bed in the evening, the party wakes at dawn. Rimgailė asks 5 gold for the
whole party; Aldona in Kernavė 8.

## The fishermen's prices

The user, 2026-12-28 (plan [map-items](../plan/solved/items.map-items.feature.md)): a fish is worth 3 gold in the pack, but the fishermen have debts to pay (their talk
says so). They ask 25, a grandmaster of Merchant pays 15, the hated 30: the formula of the lessons ([skills.md](skills.md)), shops.tsv `asks`
(`ITEM LOWEST BASE HIGHEST`). Without a shared tongue 30 % more, never above the highest. They buy nothing; a purchase is one fish.
