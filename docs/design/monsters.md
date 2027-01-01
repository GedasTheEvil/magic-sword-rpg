# Monsters

Part of the [design](../design.md): the kinds, the time of day, animals, the wild, the dungeons' dwellers.

## No hidden monsters

**No hidden monsters** (the user, 2026-12-20): every monster of a map is there at any time of day; only a special
event makes one appear. A monster may look hidden (under water, in the grass, still as a stone) but attacks once the
party comes in range, day or night.

## By the time of day

**By the time of day** (plan [monster-time-of-day](../plan/solved/monster-time-of-day.feature.md); the user, 2026-12-27: wolves and
the dead stronger at night, bats weaker by day, the dead weaker in full daylight, mild numbers; the numbers and hours the
agent's, open to change). When: the columns `stronger` and `weaker` of monsters.tsv; how much:
[monster_hours.tsv](../../content/tables/monster_hours.tsv), the same steps for all.

| | Sight | Attack | Damage | Who |
|---|---|---|---|---|
| stronger | +30 % | +20 % | +15 % | wolves and the dead (the bog's, the withered) at night |
| weaker | -25 % | -20 % | -15 % | bats by day, the dead in daylight |

Night is the clock's (45 minutes after sunset to 45 before sunrise), day the sun fully up; at dawn and dusk everyone is as the
table's row says. Indoors night and day count by the clock too (a bat sleeps in its cave by day, the dead of the bog cave are stronger
at night), but there is no daylight: the dead are never weaker there. Sight also moves how near the party comes before
one that lies hidden stands up (`rise`). Damage: that share of the average, rounded, as a bonus on the dice (a wolf's 2d4 is 2d4+1 at
night), for shots and spells too. Speed, health, armour and resistances do not change. An empty column: the same at any hour. The
hour is read from the clock at each look and each blow, nothing is saved. The monster info box shows the hour's attack and
damage and, from expert Identify monster as they are, "Stronger: at night", "Weaker: in daylight".

## The table and the reused models

One row per tier (plan data-tables), MM's families of three (`rat`, `rat_giant`, `rat_plague`); ids stay
fixed, names may change; maps name monsters and decor by id. A row: model, texture, size (largest dimension, metres),
facing, clip list, and MM's combat numbers (hp, armour, attack, damage dice, speed, xp, a resistance in percent per
damage type, [Combat](combat.md)). Rat and bat have their three tiers (the plague rat's texture a tint of the giant rat's);
the desert animals below have theirs too.

Reused from dungeon-crawl (`media/models/monsters/`, textures and sounds alongside): rat, bat, the thorn bush (`plant`), the ooze
(the egg cluster's model), the chest mimics (mimic, cursed), and the desert animals: the wildlife of the devil
worshippers' south-east land ([game-lore.md](../game-lore.md#the-south-east-land)), on no map yet but the test region:
scorpion (giant, queen), camel spider (small, grown, mother) and its egg cluster, cobra (giant, red), sand worm (ringed),
baboon (its king), the water lily. A family's boss texture is its third tier. The rest of that game (its gods, tomb dead, tomb
furniture and expedition people) went (the user, 2026-12-20; plan
[dungeon-crawl-cleanup](../plan/solved/dungeon-crawl-cleanup.tooling.md)).

## Animals

**Animals** (plan village-animals, 2026-12-17; the agent's choices, open to change): the village's cows, a bull, goats, dogs and
hens, hooded crows and sparrows are monsters of temper `timid` (monsters.tsv; models `farm_animals.py`, `birds.py`,
`animal_set.py` (the cow from the ready-made set since plan cows-from-set), clip set `animal`: walk, idle, die, a bird's fly, `run` when it flees, `att`). They never start a fight and never turn
hostile. **Struck, an animal fights back while it has half its health or more left** (the user, 2026-12-26, plan
animals-fight-back): it comes at the party and butts, bites or pecks, weakly (1 to 6 damage; the bull 2 to 8); below half it flees and does not turn
to fight again until it is calm at its place. Only the one struck fights: its kind that sees it flees. It gives up and goes home when it
loses the party. A crow or a sparrow fights on the wing. (A farm animal that fled goes home, its `monster` line's `wander R` its home area: a yard, a
meadow, a pen). A click on one (free look's crosshair too) does not attack it: the message line says "Cow can't talk"; Q
still attacks the closest monster, animals too, and an aimed spell still aims at one, and a free shot ([Combat](combat.md)) hits one on its path (the user, 2026-12-18, plan
[animal-click-no-attack](../plan/solved/animal-click-no-attack.feature.md)). Within a row's `shy` metres the hens scatter from the
party and the birds take wing, then land where they lost it, on open ground. Like all that walks outside they can be
killed: a little experience, no gold, no reaction of the villagers, but in a sacred
forest ([Reputation](quests.md#reputation)). Dogs neither bark at the party nor follow it.
**Voices** (plan animal-sounds): while calm each kind calls now and then, one of all of it on the map at a time: hens and
sparrows every few seconds, crows, goats and dogs a few times a minute, cows and horses (a snort, a whinny) less, a donkey
about once a minute; the birds by day only. Heard by distance and side (25 m a hen, 40 m a cow, 60 m a crow or a donkey);
in a house and in turn mode's pauses silent. One that takes to flight cries once (a squawk, a whimper, a neigh, the birds'
wings), of a flock only one. Wolves howl far off at night, minutes apart, heard for 400 m. Gaps, hours and distances: the
column `voice` of monsters.tsv. Cows and donkeys have no cry of flight.
Two kinds of dog (plan animal-models, the user 2026-12-23), alike but for looks: the red-brown **village spitz** (`dog`)
and the bigger wolf-grey **laika** (`dog_laika`), a northern hunting dog; mixed in every town, more laikas in the Slavic
north. No husky masks, no Shiba white: dogs of this land. A **bull** (`bull`, plan bull; the user, 2026-12-26: just a flavour)
grazes with one herd of each of the regions: dark chestnut, near black in front, a crest over the shoulders; the strongest of the
farm animals. **Donkeys** are rare here: one by a carter's cart in Kernavė,
one by the traders' carts in Belozersk.

## The forest's game

**The forest's game** (plan forest-wildlife, 2026-12-26; numbers, places and coats the agent's, open to change): in the
woods of the regions, away from roads, doors and wolves, one or two herds each, a **stag** (1.3 m at the withers, dark, a
shaggy neck, antlers) with two to four **deer** (hinds, 1.1 m), and lone **foxes** (0.4 m). One herd lives in the sacred grove of
Medvėgalis, where a kill costs the party its good name. Timid as the farm animals, with a wide `shy` (14, 10 and 9 m) and faster than
the party walks: they are game for a bow. A herd runs together: one that takes flight, or is struck, takes all of it within 20 m
along (`pack` on timid rows), but for the one struck, which fights as every animal does: a stag's antlers do 2 to 8. They wander at a
walk of their own (`walk` in monsters.tsv), then gallop. A fox carries its fur in 4 kills of 10 (`carries ITEM PERCENT%`, one fixed item
instead of a `treasure`); deer carry nothing. Silent so far.

## Horses and coaches

**Horses and coaches** (plan town-horses, the user 2026-12-23; the agent's choices, open to change): the forest horse of
these lands, small (1.35 m at the withers), sturdy, full of mane, a dun (`horse`) or a bay (`horse_bay`); the Order's is
dark and taller (`horse_dark`, 1.55 m). `horse_harnessed` (a bay; `_dun`, `_dark`) wears a collar, traces and a bridle and
stands before a covered wagon, decor `coach` or the Slavic `coach_bow` with its shaft bow and bells: 3.15 m out of the
wagon's front, its yaw the wagon's + 180. All are timid animals: nobody rides or buys one. A horse hurt below half its health bolts (above, it fights: Animals), the wagon
stays with its shafts on their props, and once the party is gone the horse walks back between them. A stable has one
coach ready and a horse or two at its rail, clear of its door and of the road. The coach does not drive on the roads.

## Wolves

**Wolves** (plan wolves, 2026-12-23; the agent's choices, open to change): the first wild monster of this world's forests, a
family of three on one model (`animal_set.py`; the coats `tools/textures/wolves.py`): the **wolf**, the bigger, darker
**grey wolf**, the frost-pale **pack leader**, who never flees. They hunt as a pack (`pack` in monsters.tsv): the first to
notice the party howls, once, and all its kin within 25 m come along. Faster than a walk, slower than a run. They carry
nothing (a pelt: later). In Pagirys deep in the forest only, out of sight of every road, door, forage spot and walker: a
pair in the east (a new party's match), three and a grey one north-east of the bog (level 6), three, a grey one and the
leader in the south-east corner (level 10). By Kernavė, three and a grey one in the forest east of the broken bell: the pack
that scattered the merchant's horses. Eitvilas in Laumkiemis' tavern tells of them.

## Wolves hunt deer

**Wolves hunt deer** (plan wolves-hunt-deer; the user, 2026-12-26: a small flavour, never outside the party's sight; the
numbers the agent's, open to change). A calm wolf that sees a deer (`hunts` in monsters.tsv: `deer` only, no stag, no farm
animal) runs at it with its calm kin within 25 m, if the party can see both: within 60 m, a clear line from its eye,
whichever way it looks. The herd flees when a wolf is 7 m off; in a quarter of the hunts it notices only the first bite. A bite
halves the deer's speed for 6 s, else it outruns the wolves: about one hunt in four kills. A hunt ends with the kill,
after 15 s (a bite adds up to 4), once the deer is out of sight for 1 s, or once the party has seen neither for 3 s: nothing dies
unseen. The pack goes home and rests 3 minutes. The party comes first: within 8 m, or when it hits one, the wolves turn on
it. A deer they kill brings no experience and costs no standing. A hunt is not saved. One herd stands near the north-eastern
pack in Pagirys, one near the pack by Kernavė; the other herds keep away from wolves.

## The bog cave

**The bog cave** (plan bog-cave, 2026-12-23; the agent's choices, open to change): the dead's lair,
`content/maps/dungeons/bog-cave/`, its plank door in a hummock at the south shore of Raganų raistas' deepest pool. A dry
mouth, a wet room, a nook, a flooded passage, the root chamber, a narrow way, the last chamber with two ghosts over a
peat bank: 9 drowned men, 4 bog walkers, 3 ghosts, about 2500 experience for each, what they carry and two chests the find.
For a party around level 10 that brings fire, healing and Turn Undead.

## The fire proving grounds

**The fire proving grounds** (plan fire-proving-grounds, 2026-12-23; the agent's choices, open to change): the old fire
keepers' halls, where they proved their young, `content/maps/dungeons/fire-proving-grounds/`, a plank door at the south foot
of Ąžuolkalnis between two keepers' posts. Fieldstone and red clay under smoked beams, sun signs, an eternal fire. The
hall of the first fire; its way north shut by dry roots; the root chamber; the hall of the three cold bowls, which open
the stone door; the sanctum, the Proof of fire on its stone. Four Fire Bolts, a fifth for a side nook; rune sticks or
scrolls do. In it the withered (the bog's dead's models dried out, `withered.py`), who lie as heaps until the party is near:
12 withered men, 4 withered keepers (their blow may weaken), about 2000 experience for each. Fire hurts them in full; weapons do two
thirds, air, water and earth a quarter. For a party around level 10: with a Sorcerer a rest or two; without one they have to
be shot while falling back (they are slow), for in the root chamber five come at once.

## The bog's dead

**The bog's dead** (plan [bog-dead](../plan/solved/bog-dead.feature.md), 2026-12-22; the numbers and looks the agent's, open to
change): the first undead, a family of three in Raganų raistas (models `bog_dead.py`): the drowned man (rust-red hair,
rags, a rope round his neck), the bog walker (big, overgrown with moss and roots), the bog ghost (a pale woman in a
torn shift, see-through, over the water). `undead` (Turn Undead), poison and mind resisted 75, 90, 100 %, the ghost half
of the physical too; **weak to fire**: a resistance below 0 is a weakness, -50 % takes half more. A row's `rise` metres (clip set
`rising`): it lies in the mud under the water, hidden from Q and Turn Undead (a click on one you see still aims at it),
blocking nothing, until the party is that near or hits it; it stands up in 2.4 seconds, then comes, slowly; it lies
down again where it lay once it lost the party. Killed in the water, its body floats up, to be searched. `hover`: a flyer that floats that high over ground and water, no swoop; `opacity`:
see-through, with a pale light (the "lights over the bog" at night) and no shadow.

## The nykštukai

**The nykštukai** (plan [nykstukai](../plan/solved/nykstukai.feature.md), 2026-12-27; the numbers and looks the agent's, open to change):
the little people who hold Vilkakalnis ([game-lore.md](../game-lore.md#vilkakalnis)), 1.1 m tall, broad, long-bearded, in felt and leather. A
family of three for a party of level 8 to 12, a digger between a drowned man and a bog walker, a fighter and a smith between a bog walker and a bog ghost. All
hostile; the wounded flee, the digger at half his health, the others at a quarter. Slower than the party walks.

| | Looks | Fights | Carries |
|---|---|---|---|
| digger | pointed felt cap, a sack, a pick | the weakest, comes near | rough garnet 25 % |
| fighter | iron cap, scales, a fur, a black and ochre round shield, an axe | hard to hit, hits hardest | foreign coins 40 % |
| wire-smith | bald, pale grey beard, leather apron, a coil of copper wire, a hammer, a pan of embers | flings a Shower of sparks from 13 m | polished garnet 40 % |

One model for all (`nykstukai.py`): it wears the gear of all three, and a tier's texture leaves the others' gear clear, so the alpha
test cuts it away. They hold Vilkakalnis (Maps, Vilkakalnis).

Their **headman** (plan vilkakalnis-region; `nykstukas_headman`, a family of his own) sits in the old hall of the fort: the fighter's model
with a face and colours of his own, 120 hit points, armour 18, never flees, a treasure of the third tier for certain.

## The old mine

**The old mine** (plan [vilkakalnis-mine](../plan/solved/vilkakalnis-mine.feature.md); the user, 2026-12-26: hard for level 10 to 12, about 5000 gold, traps, a
secret door, the shut gate; the layout, the mix, the names and the numbers the agent's, open to change): `content/maps/dungeons/vilkakalnis-mine/`, behind the plank
door in the hill's north foot. The villagers' galleries under oak logs (the watch, an old face full of vermin, the stores, a landing with a hollow wall: what
the villagers hid), the nykštukai's workshop with its draw-benches and their quarters in dressed stone, the crater of the black stone, the granite hall before the
**gate of their city: shut, no key, no way in** (plan [nykstukai-city](../plan/map.nykstukai-city.feature.draft.opus.md)). Two ways lead down, by the crater and by the workshop.
* 9 diggers, 10 fighters, 7 smiths, 3 plague rats, 2 vampire bats and the **mine-master** (`nykstukas_headman_mine`, the headman's looks, 160 hit points, never flees) at the
  gate: about 7400 experience each, three to four times the wear of the bog cave: a rest or two on the way, or the steward's tent. As every dungeon it never resets.
* Gold: about 3200 in five chests (four trapped), 1000 in purses, 800 of coins, garnets, amber and lumps of black iron to sell; what the chests roll comes on top.
* **The clues are things** and none lies behind the secret door: a notched stick (fourteen loads, all paid, the account closed), black wire half drawn, foreign cloth in the
  hoard, foreign coins, a small black cube on the stone's husk. It is plain that somebody bought here and has all of it; no text says who.

## Bandits and thieves

**Bandits and thieves** (plan [bandits-thieves](../plan/solved/bandits-thieves.feature.md), 2026-12-28; the numbers and looks the agent's, open to change): the first
human enemies, two families of three for a party of level 4 to 9. People of no land and no faction: killing them moves no
reputation, no guard minds. **Thieves do not take gold away from the party** (the user, 2026-12-28); what they carry is ordinary loot.

| | Level | Looks | Fights | Gold, item |
|---|---|---|---|---|
| bandit | 4 | red beard, pale sheepskin, a spiked club | comes near | 4d10, 15 % of level 1 |
| bandit archer | 6 | moss-green hood, bow, quiver | shoots from 22 m, keeps away, an axe when caught | 8d10, 25 % of level 2 |
| bandit captain | 9 | rusty kettle hat, scales, torn red cloak, sword, shield; the tallest | never flees; one a lair | 15d10, 60 % of level 3 |
| thief | 5 | dun hood, grey tunic, a knife | quick; flees at half his health | 3d10, 15 % of level 1 |
| cutthroat | 7 | black, his face covered, green vials, a long knife | quick; 25 % poisoned | 7d10, 25 % of level 2 |
| master thief | 9 | wide hat, long blue cloak, a strap of knives | throws knives from 14 m, comes nearer; one a lair | 12d10, 60 % of level 3 |

Bandits stand upright and broad and are slower than the party walks; thieves go bent, about as fast as it walks, and strike more often.
But for the captain the wounded flee. The first of a family to see the party shouts (`shout` in monsters.tsv, one of its lines, in the
message line), a bandit with a "hey", a thief with a whistle; they have no talk screen. One model for each family (`outlaws.py`), the gear picked by the texture as the nykštukai's. On the
test map test-outlaws; their lairs are plans of their own, the first [the bandit camp](places.md#the-bandit-camp), then [the bandit lair](places.md#the-bandit-lair).
Its **leader** (`bandit_leader`, plan [bandit-camp](../plan/solved/bandit-camp.feature.md)) is no captain, a family of his own: the bandit's model and club, a black fur and beard, 75 hit points, never
flees, 12d10 gold, 40 % of level 2.

## The devil worshippers

**The devil worshippers** (plan [saturn-signs](../plan/solved/saturn-signs.feature.md), 2026-12-30; the numbers and looks the agent's, open to change; who they
are: [game-lore.md](../game-lore.md#the-devil-worshippers)): people, not monsters, for a party of level 9 to 12. Fanatics: none of them flees, their
minds are hard to move (mind 50 %), they are at their best at night. Of no land and no faction: killing them moves no reputation. No words, no talk
screen, no shout: the first to see the party hums, many tones at once and none in tune, their copy of their gods' voice.

| | Level | Looks | Fights | Gold, item |
|---|---|---|---|---|
| devil worshipper | 9 | black hood close round the face, charcoal coat, dark red sash and crescent on the breast, a blade bent as the moon | comes near | 8d10, 30 % of level 3 |
| worshipper archer | 10 | ash-grey hood and cowl, black jerkin with the red crescent, bow, black quiver | shoots from 24 m, keeps away, an axe when caught | 8d10, 35 % of level 3 |
| worshipper priest | 11 | tall peaked hood, long black cloak over a blood-red coat, Saturn on the breast, a rod with a black cube in iron claws | casts Dark moon (dark, 3d6+2) from 16 m; dark 50 % | 12d10, 60 % of level 3 |

One model (`outlaws.py`, family `worshipper`), the gear picked by the texture; the priest's spell plays the archer's clip. Their bands stand in the
five regions from the basic fort on ([quests.md](quests.md#story-turns)), on the test map test-outlaws too. The old gods' school's extra damage to
them (game-lore.md) is not built yet.

## People and items

NPCs and villagers are MPFB humans like the party's (`doll_body.py` presets).
Items (`media/models/items/`): weapons, missiles, potions, chests, rings, amulets.
