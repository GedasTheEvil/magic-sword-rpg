# Combat

Part of the [design](../design.md): hit and damage, recovery, attacking, monsters that shoot and cast, temper, death, turn mode.

Decided in a grill (the user, 2026-12-14; plans [monster-combat](../plan/solved/monster-combat.feature.md),
[turn-mode](../plan/solved/turn-mode.feature.md), [key-rebind](../plan/solved/key-rebind.feature.md)). Real time by
default, a turn mode on Enter. The numbers are table data.

## Hit and damage: MM7's formulas

**Hit and damage: MM7's formulas** (the Stats page's): attack = the weapon's bonus + the accuracy bonus + the skill
level; a hit lands with the chance (5 + 2 x attack) / (5 + 2 x attack + the target's armour class), clamped to about
5 to 95 %; damage = the weapon's dice + the weapon's bonus + the might bonus (melee). The one
attack bonus of a weapon counts on the hit and on the damage, a bow's and an off-hand weapon's too (the user, 2026-12-29; plan
sword-types). Monsters roll the same: their `attack` against a
character's armour class, their `damage` dice. No criticals (no luck: no hidden chance). **Monster resistances**
(plan [monster-resistances](../plan/solved/monster-resistances.feature.md)): a percentage per damage type (physical,
fire, air, water, earth, poison, body, mind, spirit, light, dark), the share of that damage it ignores, always (no
roll): damage x (100 - resistance) / 100, rounded down. 50 % halves, 100 % takes none (the ooze; the message line
says "Ooze is immune to physical damage"). Below 0 it is a weakness (plan bog-dead): -50 takes half more, the line says "(weak to fire)". The party's blows and shots are physical; spells bring the other types.

## Recovery

**Recovery** (MM's): after an action a character waits its weapon's `recovery` (a weapon column; unarmed a default)
less the speed bonus, at least 30 % of it; no armour penalty. Its portrait greys while it recovers. A monster's comes
from its `speed`. A spell is an action with its own recovery ([Magic](magic.md)).

## Attacking

Q attacks the closest monster in view; a click on a monster attacks that one (not an animal: [Animals](monsters.md#animals); in free look the one under
the crosshair). The selected character acts if it is ready and can make the blow, else the next one after it in party
order (wrapping round) that is ready and can (plan [q-skips-archers](../plan/solved/q-skips-archers.bug.md)); a click
on a portrait picks who acts next. In reach it melees; out of reach it shoots with its ranged slot (a visible missile
that can miss, about 30 m, no ammo, MM's); one without a ranged weapon is passed over and spends nothing. Nobody ready
can: nothing is spent, and the message line says the selected (else the first ready) one cannot reach it. Z casts the selected (or next ready) character's quick spell ([Magic](magic.md)).
Monsters' magic: [Monsters that cast](#monsters-that-cast).

## Monsters that shoot

**Monsters that shoot** (plan [village-guards](../plan/solved/village-guards.feature.md); monsters.tsv `shot`, its dice, and
`shot_range`, metres): an archer hostile to the party and with a clear view of it shoots an arrow at one character while
the party is within the range and out of its reach, on its own recovery. Between shots it comes nearer; in reach it strikes
with its `damage`. The arrow flies as the party's do and rolls to hit when it lands. In turn mode it shoots in its turn.
**One that keeps away** (plan [bandits-thieves](../plan/solved/bandits-thieves.feature.md); monsters.tsv `keep`, metres; so far the bandit archer, 9 m): with a clear shot
it comes no nearer but waits where it is, and backs off from a party nearer than that, stopping to shoot; so the party catches it, and
in reach it strikes. A shot may be another thing than an arrow (`missile`, a model of `media/models/items/`: the master thief's knives).

## Monsters that cast

**Monsters that cast** (plan [monster-spells](../plan/solved/monster-spells.feature.md); numbers the agent's, open to
change): a shot with a damage type (`shot_type`, `shot_name`) is a spell, by the archers' rules but for: it always lands,
armour class and a grandmaster's shield do not count, the resistance to its type does ("Bog ghost's Cold breath hits Eglė
for 7 (20 % resisted)"); it flies as a glowing ball of the type's colour (poison green), after the party when that walks on,
and a wall, a tree or a closed door stops it. Its condition and its chance to break gear are its own (`shot_inflicts`,
`shot_break`), not the bite's. A model without a ranged clip plays its bite's. Mind, spirit, light and dark come with the
devils.

| Monster | Spell | Type | Damage | Metres | Gives |
|---|---|---|---|---|---|
| bog walker | Lump of peat | earth | 2d4 | 9 | |
| bog ghost | Cold breath | water | 3d4 | 12 | paralysed 10 % |
| withered keeper | Handful of embers | fire | 3d4 | 12 | cursed 15 % |
| vampire bat | Shriek | air | 2d6 | 10 | |
| nykštukas wire-smith | Shower of sparks | fire | 4d4 | 13 | |
| ooze | Spittle | body | 1d8 | 6 | breaks gear 10 % |
| thorn bush | Volley of thorns | poison | 1d8 | 8 | poisoned 25 % |

The ooze and the thorn bush are hostile and see 9 m; the bush is rooted: from afar it only casts. They and a pair of
vampire bats live in Medvėgalis' bog, two thorn bushes in Pagirys' forest north of its bog, all well off the tracks.

## Free shot

**Free shot** (the user, 2026-12-18; plan [free-shot](../plan/solved/free-shot.feature.md)): with nothing to attack, a
character with a ranged weapon still shoots. Q with no monster and no villager in view shoots straight along the view,
its pitch too (free look: at the crosshair). A click on the view with nothing under it to attack, loot, talk to or pick, and
nothing in reach that Space would use, shoots along the click's ray (free look: the crosshair's); what is in reach comes first.
It costs the recovery of any shot (in turn mode the character's turn; a click then shoots only in the party's attack
phase and never ends the walk). The arrow flies straight for 30 m, then falls. The first monster on its path takes the
roll to hit: a hit does a shot's damage, a miss angers it as any miss does and the arrow flies on, harming nobody
more. In a wall, a tree or the ground it sticks for 5 seconds, then it is gone (no pickup: no ammo); in water it
sinks. **A stray arrow never harms a villager nor turns one hostile: it passes them by** (only Q at one does). An
animal that crosses its path can be hit. A character without a ranged weapon is passed over for the next one that has
one; with no ready archer nothing happens.

## Monsters' temper

**Monsters' temper** (`temper` column): `peaceful` never starts a fight; attacking one turns every monster of its kind
that sees it (within its sight) hostile (common rats). `territorial` attacks once the party comes within its reach (it
leaves a party that keeps away alone). `hostile` rushes the party once it notices it. **Nerve** (`nerve` column):
`reckless` fights to the death, `wary` flees below 25 % health, `coward` below 50 %; a fleeing monster runs until it
loses the party, then wanders. **Whatever walks outside can be killed, no exceptions** (user 2026-12-14): the
villagers too. `timid` (the animals) starts no fight, strikes back while at half its health or more, flees below, whatever its nerve
(Animals). Attacking one of the villagers (Q with a villager the nearest in view) turns all the region's walkers into monsters
(the monsters.tsv row their npcs.tsv `fights` names, default `villager`, with each one's name, model and size; a guard
is a `baltic_guard`, a Leitis at the duke's castle a `leitis_guard`, far above the first levels: plan
[leitis-guards](../plan/solved/leitis-guards.feature.md); a man-at-arms of the Order an `order_guard`, a little below a Leitis), all hostile; the map remembers it, saved
(they come back hostile), their corpses as any monster's. One who `fights` as an outlaw (`outlaw` in monsters.tsv: the go-between Kiaunė as a bandit, plans bandit-lair, guards-fight-alone) turns
alone, and it costs no reputation. Grown villagers draw the knife at their belt; children and clerics (monks, priest, vaidila, vaidilutė) only have their fists (plan villager-hands). A villager is a monster: its right-click shows
the monster info (plan monster-info), no tooltip of its own.

## Monsters against monsters

**Monsters against monsters** (plan monsters-fight-monsters; the user, 2026-12-26: different kinds can attack each other): a
monster has one target at a time, the party or another monster, and chases, bites, shoots and flees by the same rules. Whom it
goes for of itself: the families in its row's `enemies` (monsters.tsv; empty on every kind of the shipped maps so far, only the
test map test-foes has some; `hunts`, the prey a pack runs at only while the party looks on: Wolves), the nearest it sees; the party it noticed too goes first unless the enemy is 3 m nearer. It
keeps its target until that is dead or lost, or somebody else hits it: whoever does becomes the target. Its calm kin that see
the hit go for the attacker too (animals run). A blow rolls against the victim's `armour`, less its resistance. None of it turns
anybody on the party. **Experience: the last hit decides** (the user): the party's killing blow (a drain, a spark, an arrow too)
brings all of it, a monster's none, whoever hurt the victim before; the corpse and its loot are there either way, and only the
party's own kill costs it standing in a sacred forest. A fight within 40 m is heard, its deaths told when seen ("Wolf kills
Rat"); in turn mode those of them strike in the monsters' phase like the others, a fight farther off stands still. Monsters look for enemies
only within 80 m of the party. One can fight for the party for some seconds (`Monster::fightsFor`): it leaves the party alone and goes for
those that threaten it; no spell does it yet (Bound Will, plan [magic-grandmaster](../plan/magic.magic-grandmaster.feature.draft.opus.md)).

## Fences and walls

**Fences and walls** (plan creatures-fences): what stops the party stops every creature on foot: monster, animal, walker;
none is pushed through either. They go round by a gap (2 m is enough) or a gate; where there is none they come as near
as they can and stand: a hunter looks at the party and can be shot, an animal going home waits at the fence. One that
flees runs straight away while it can, else the way that gets it farthest; cornered it stands. Birds fly over.

## Monster behaviour

**Monster behaviour:** it wanders near its place (a radius, 0 stays), notices the party within its `sight` (metres, line
of sight) or when hit (monsters near it join), chases over the walkable grid (water and steep slopes block), attacks in
reach on its own recovery, goes home after losing the party for about 10 s. It hits a random conscious character (no
rows). Bats fly: swoop to bite, rise again. Indoors (plan bat-cave) the same over the sectors' floors: the rock between
rooms blocks sight, walls stop the flyers too (they find their way as walkers do), and a flyer keeps under the ceiling.

## Death

**Death:** a dead monster plays its death clip, lies as a corpse (blocking nothing) until it is
looted, MM6's way: it stays when the party leaves the map and comes back (the user, 2026-12-14); a click on it takes
its gold and removes it (a `gold` dice column). **Loot** (plan [monster-loot](../plan/solved/monster-loot.feature.md)): people and
the walking dead may carry an item too, MM's way: monsters.tsv `treasure` is a chance and a treasure level (1 to 6). It is
rolled at the kill and saved with the corpse: a weapon, an armour, a ring or amulet, a potion or a scroll of that level or
the one below (by its value, or its own `treasure`; 0 never: the duke's Leitis gear), often enchanted (10 % and 10 % more
a level; a ring or amulet always), then unidentified. Looting puts it into the selected member's pack, else the next with
room; no room: the gold is taken and the item stays on the corpse. Animals and vermin carry no item, but for a row's
`carries` (a fox its fur, plan forest-wildlife). **Experience**
(the user, 2026-12-26: "XP is NEVER divided"; plan kill-experience-minimum): each character able to act gets the monster's
whole `xp`, the Learning bonus on top; unconscious, dead, stoned or paralysed ones get none. Every living thing gives at
least 1. Killed monsters
stay dead (their map's state, saved) until their region's [reset](time.md#reset), two years after the first visit; in a dungeon for the game. A character at 0 health or below
is unconscious, at minus endurance or below dead; monsters still hit the unconscious, not the dead. The whole party
down: fade out, all wake at the first village with 1 health each (the dead too), half the gold lost; healing and
raising otherwise with their own plans.

## Feedback

**Feedback:** the message line tells hits, misses, damage, deaths and experience ("Egle hits Giant rat for 5"); no
floating numbers, no health bars over the monsters. **Monster info** (plan
[monster-info](../plan/solved/monster-info.feature.md), MM8's): the right button held on a monster, a corpse or a
villager shows its info box over the view until let go (the game runs on; elsewhere on the view a door, a plant or
a decor shows its name, plan [classic-mouse-mode](../plan/solved/classic-mouse-mode.feature.md)): its name, its health bar, its model live in a dark square turning slowly, its effects (Dead,
Afraid), its numbers (hit points now / max, armour class, attack, damage, spell) and its resistances. Health and states need See Life ([Magic](magic.md)); the rest
tells what the **active character's Identify monster rank** knows (plan
[identify-monster](../plan/solved/identify-monster.feature.md), MM's; the user, 2026-12-21: the selected one's rank,
not the party's best), the rest "?": none the name and the health bar only; normal the hit points and the armour
class; expert the attack, the damage and the spell (its name, dice and type); master the resistances; grandmaster the effects too (See Life from
expert shows them as well; Dead always shows). Ranks by class (tier 1 / tier 2 / Light / Dark): Hunter expert / master
/ grandmaster / grandmaster, Herbalist expert / master / master / grandmaster, Sorcerer expert / master / master /
master, Fighter and Missionary normal / expert / expert / expert; the Hunter and the Herbalist may pick it at creation. The hurt face on damage; monster sounds from
dungeon-crawl's.

## As built

**As built** (plan monster-combat, 2026-12-14): a speed bonus point takes 2 % off a recovery; Q's target is the closest
living monster within 35 degrees of the look and 30 m; a blow reaches 2 m from the party to the monster's edge, or as
far as the monster bites; a monster stops at 90 % of its `reach` (so it stays in front of the view) and bites only
characters able to fight: the unconscious are spared, and with none left the party is down (the open point between
"a random conscious character" and "still hit the unconscious"). A corpse is looted by a click or Space within 3 m.
A hit monster flashes red (no hurt clip yet). The party wakes at the start of the map its map's `wake` line names
(every region: Pagirys, so at Pagirys's `start`; plan map-common). Indoor maps place monsters too (the bat
cave). Debug keys: K kills the nearest monster, F6 brings the map's back, H hurts the party.

## Turn mode

**Turn mode** (Enter, anywhere: no limits; MM7's phases, the user 2026-12-16; plan
[turn-mode](../plan/solved/turn-mode.feature.md)): a round has four phases. The party's attack phase: each character able to act
acts once, in party order (an attack, a spell, or B to let its turn pass: MM6-8's key); no walking. An attack the one
whose turn it is cannot make goes to the next that has not acted and can; those passed over keep their turn. The party's walk
phase: up to 5 steps of 1 m (pips under the banner show the steps left); it ends when they are used, on B, or on an
attack or a spell (which is not made). The monsters' attack phase: each monster in reach strikes once, one after
another. The monsters' walk phase: every monster that can walk does, for 1.25 s, no blows. Then a new round. Between
the phases the world stops (monsters, clock, clips); missiles fly on. Turning and looking round are always free. A
banner over the view names the phase and who acts; the acting character's portrait has a gold frame. Only Enter ends
it.
