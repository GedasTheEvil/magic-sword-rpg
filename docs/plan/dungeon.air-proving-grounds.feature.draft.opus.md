# The air proving grounds: the storm tower by Ritterburg, the Proof of air

Status: draft 2026-12-28, size L, needs [proofs-giver](solved/proofs-giver.feature.md) first.

## Idea

The user, 2026-12-28: like the fire proving grounds: monsters very vulnerable to air, and puzzles that need a spell with air damage,
which the party can buy. In Ritterburg's region. Pattern: plan
[fire-proving-grounds](solved/fire-proving-grounds.feature.md); the quest: plan [sorcerer-proofs](quests.sorcerer-proofs.feature.draft.opus.md).

The place and the monsters are the agent's proposal, shown to the user the same day, no objection: a storm tower, its dead garrison
in plate. **Lightning loves iron** is the one idea behind the puzzles and the fights.

## The place

* A holy hill of Perkūnas, where the old sorcerers proved their young in storms. The Order built a watchtower on it, crowned
  it with iron, and lost the garrison in one night. The commander does not speak of it.
* Region `ritterburg`, the woods in the south-west, about 56, 376 (the ground is 14 to 15 m there, no road, no field): raise the
  hill by some 10 m with `tools/map/terrain.py`, bare rock on top, one side walkable (under 40 degrees), a faint track from the mill's lane.
* On top a broken brick tower (a new decor from `order_castle.py`'s tower: half its height, split, scorched), burnt
  trees, a bent iron rod. The door at its foot leads to the dungeon.

## The dungeon

* `content/maps/dungeons/air-proving-grounds/`, first draft by `tools/map/dungeon_gen.py`. Brick above, the older fieldstone halls with
  Perkūnas' signs below. Tall rooms, wind in the shafts (a sound of its own).
* **Marks for Sparks** (`mark ... spell sparks`, design.md, Spell marks: no new code): an iron rod on a stone foot, dull; struck, it
  glows blue and hums. New decors `storm_rod`, `storm_rod_lit`.
* Rooms: the guardroom (one rod, the door beside it: teaches the rule); the shaft; the armoury hall (most of the fight); the hall of
  three rods, which open the stone door together; the sanctum, the Proof of air on a `proof_stone`; a side room behind one more rod with
  a chest.
* About four casts to the Proof, a fifth for the side room, as at the fire grounds.
* The shaft: a drop of over 6 m into the lower halls (fall damage; Feather Fall makes it harmless), and stairs round it guarded by two
  of the dead. Both ways lead down, the stairs lead back up: Feather Fall is a help, never needed.
* Sparks bounce and spread: try every rod from several places in the running game. The middle ball must strike a rod aimed at from 5 m.
* Two chests (plan dungeon-chests), one with a potion of air resistance.

## The dead garrison

One family of three in `monsters.tsv`, one skinned `.glb`, clips `rising` (they lie as heaps of armour until the party is near), built on
the man-at-arms' parts (`order_parts`, `kettle_hat`, `order_shield`):

| Id | Name | Health | Notes |
|---|---|---|---|
| `storm_dead` | Dead man-at-arms | 36 | mail, a spear |
| `storm_dead_brother` | Dead brother | 60 | plate, sword and shield, high armour class |
| `storm_dead_captain` | Dead captain | 130 | one, in the hall before the sanctum; flings lightning (`shot_type` air) |

* `undead`. Resistances: air -50, physical 40, fire, water and earth 75. Starting numbers: tune by simulation as the fire
  grounds were: a level-10 party through with one or two rests, with and without a Sorcerer; about 2000 experience for each
  member in all.
* Scorched steel, torn white surcoats, no Order cross but the game's own mark. Killing them costs no reputation with the Order.

## The proof and the spell

* `proof_of_air` in `items/quest.tsv` and `decor.tsv`, like `proof_of_fire`: a glass-clear stone from struck sand, a small lightning
  standing still in it, lighter than it looks.
* `quests.tsv`, `four_proofs`: `air later` becomes `air proof_of_air 1`.
* Sparks: Skaistė's magic shop in Kernavė sells its scrolls (40 gold) and rune sticks (35), three of each. No new seller in
  Ritterburg, as decided for water (the user, 2026-12-28).
* Hints: Girstautas in Kernavė's temple (his air topic); one of Ritterburg's townsfolk on the tower nobody relieves.

## Checks

* `bin/mapcheck` clean on `ritterburg` and the dungeon; `-v` names Sparks as the spell needed.
* Unit tests: a rod by Sparks only, the three rods open the door, the quest takes the Proof. A scenario: no Sorcerer, rune
  sticks alone reach the Proof.
* Docs: design.md (dungeon, monsters, Ritterburg), glossary, where-is-x.

## Play-test

* `tests/play/air-proving-grounds.txt`: before the tower, level 10, a Sorcerer with Sparks. The first rod opens the first door.
* Down the shaft with Feather Fall, or by the stairs through the dead.
* Sparks hurt the dead garrison most, swords far less.
* The three rods open the sanctum; Girstautas takes the Proof of air and pays a quarter.
* `tests/play/air-proving-grounds.scrolls.txt`: the same without a Sorcerer.
