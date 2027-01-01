# The earth proving grounds: the halls under Medvėgalis' fort, the Proof of earth

Status: draft 2026-12-28, size L, needs [proofs-giver](solved/proofs-giver.feature.md) first.

## Idea

The user, 2026-12-28: something like the water proving grounds: earth magic is needed to get in or to open the puzzles, not
to defeat the monsters. In Medvėgalis' region (confirmed the same day; the giver sits in Kernavė). The quest: plan
[sorcerer-proofs](quests.sorcerer-proofs.feature.draft.opus.md).

The rest is the agent's proposal, shown to the user the same day, no objection. The spell is **Tremor**: it opens the way and wins no
fight. The monsters are immune to earth or fly, which Tremor does not reach.

## The place

* The old halls under Medvėgalis' great fort, older than the fort, caved in long ago. The people above know the hill is hollow: on some
  nights the hounds in the bajoras' hall growl at the floor.
* The door: the fort hill's north foot, in the forest about 200, 112 (the ground 17 m, the slope begins at z 120), away from the
  village; a stone frame half sunk in the turf, two posts with earth signs. Keep to the foot: the sides are 49 degrees.
* The door opens for anyone. Behind it lies one hall, and rubble shuts the way on.

## Tremor strikes marks (new code)

Only a missile strikes a mark today. Tremor has none: it shakes all round the party (4 m at normal rank), through walls.

* `checkMark` (`world/indoor.cpp`): Tremor allowed.
* `castTremor` (`rules/fight_spells.cpp`): strikes every unstruck Tremor mark within its radius, measured to the mark's box, on the
  party's level, **walls or not**. With a mark struck it does not say "no monster on the ground".
* The checker (`CheckedMarks::strike`, `world/map_check.cpp`): a Tremor mark counts as struck from any place reached within 4 m, the
  normal rank's radius, without a line to it; `MARK_REACH` and the line stay for missiles. Its error text says so.
* The hint of a Tremor mark shows within 4 m without a line to it, or the puzzle behind the wall could give none.
* A missile that hits a Tremor mark changes nothing, as now. Saved as the other marks.
* Unit tests: struck by Tremor in reach, through a wall, not beyond the radius, not by Flying Stone.

## The dungeon

* `content/maps/dungeons/earth-proving-grounds/`, first draft by `tools/map/dungeon_gen.py`. Big rough blocks, packed clay, roots,
  low ceilings, sand trickling.
* The puzzles, each a step on from the last:
  1. **The rubble** in the first hall: a Tremor beside it and it sinks away. Teaches the rule.
  2. **The cracked standing stone** in a round hall: it falls, and the stone door it held rises.
  3. **The stone behind the wall**: a shut door, nothing to strike in sight. A crack in a side passage's wall with sand trickling
     from it marks the place: a Tremor there brings down the wedge behind the wall. Only earth can do this.
  4. A side room behind rubble with a chest, not needed.
* Three Tremors to the Proof, a fourth for the side room.
* Then the sanctum, the Proof of earth on a `proof_stone`. No way shuts behind the party.
* Two chests (plan dungeon-chests), one with a potion of earth resistance.

## Monsters

* **Clay men**, a new family of three in `monsters.tsv`, one skinned `.glb`: made by the old keepers to stand watch, heavy, faceless,
  hand prints in the clay. They rise out of the floor (`rise`, clips `rising`).

| Id | Name | Health | Notes |
|---|---|---|---|
| `clay_man` | Clay man | 40 | slow, hits hard |
| `clay_man_fired` | Fired clay man | 65 | baked red and hard: more armour, faster |
| `clay_man_keeper` | Clay keeper | 150 | one, before the sanctum, stones set in its chest |

* Resistances: earth 100, poison, mind and body 100, fire 75 (it bakes them), air 50, physical 0, water -25 (they soften). So weapons
  win here, a relief after the fire and air grounds. Not `undead`. Tune for a level-10 party with one or two rests, about 2000
  experience for each member in all.
* **Bats** (`bat_giant`, `bat_vampire`, shipped) in the round hall: Tremor does not touch them.
* Our own clay men: no golem's name, no word on the brow.

## The proof and the spell

* `proof_of_earth` in `items/quest.tsv` and `decor.tsv`, like `proof_of_fire`: a round field stone, a green shoot growing out of
  it that never withers, much too heavy for its size.
* `quests.tsv`, `four_proofs`: `earth later` becomes `earth proof_of_earth 1`.
* Tremor: Visvaldas' Guild of Earth in Medvėgalis sells six rune sticks (members, 50 gold); Skaistė in Kernavė sells three scrolls and
  three sticks to anyone. No new seller.
* Hints: Girstautas in Kernavė's temple (his earth topic); Visvaldas, whose guild's school it is; one of the bajoras' warriors on the
  growling hounds.

## Checks

* `bin/mapcheck` clean on `medvegalis` and the dungeon; `-v` names Tremor.
* A scenario: no Sorcerer, four rune sticks, in, through all three puzzles, the Proof.
* Docs: design.md (Spell marks, dungeon, monsters, Medvėgalis), glossary, where-is-x.

## Play-test

* `tests/play/earth-proving-grounds.txt`: at the door in the fort hill's north foot, level 10, a Sorcerer with Tremor.
* A Tremor clears the rubble; another fells the standing stone and its door rises.
* The third door: find the crack with the trickling sand, a Tremor there opens it.
* Clay men come out of the floor: Tremor does nothing to them, swords do.
* Take the Proof of earth; Girstautas in Kernavė takes it and pays a quarter.
