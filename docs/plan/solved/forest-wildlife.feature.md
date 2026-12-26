# Forest wildlife: deer, stags and foxes

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-26, size M, needs [animals-fight-back](animals-fight-back.feature.md) first.

## Idea

The user, 2026-12-26: the ready-made set (plan [animal-models](animal-models.feature.md)) also has a deer, a stag and
a fox, and the game uses none of them. The forests hold only wolves, crows and one bear: give them shy game to meet. The
user agreed to the draft; numbers, places and coats below are the agent's choices, open to change.

## Source

`docs/plan/references/animals/` `Deer.blend`, `Stag.blend`, `Fox.blend` (main folder, out of git, read only). Seen
2026-12-26:

* All three have Walk, Gallop, Idle, Idle_2, Eating, Death; deer and stag `Attack_Headbutt`, the fox `Attack`.
* The stag is two meshes, `Stag` and `Stag_Horns` (the antlers), and the antlers come first: `load_source` in
  `animal_set.py` takes the first mesh it finds, so it must join both. It has no ear bones.
* Withers in the file's units, by eye: deer 3.05, stag 3.3, fox 2.35. Materials: the stag's are `Material.001`... without
  telling names, look at each; the fox's `Main.001`, `Main_Light.001`, `Black`, `Grey`, `Eyes`.

## Plan

* Models ([modeling.md](../../modeling.md#animals-from-the-set)): `SPECS` rows and coats for `deer` (a red deer hind, about 1.1 m
  at the withers), `stag` (1.3 m, darker, a shaggy neck, antlers of natural size and colour) and `fox` (0.4 m, red,
  white throat and brush tip, dark legs; fur cards on the brush).
* `monsters.tsv`, temper `timid`, `animal` yes. Start numbers:

  | id | hp | xp | speed | shy | attack |
  |---|---|---|---|---|---|
  | `deer` | 25 | 5 | 6 | 14 | weak, 1d3 |
  | `stag` | 50 | 12 | 6 | 10 | antlers, 2d4 |
  | `fox` | 12 | 4 | 5 | 9 | a bite, 1d3 |

  They run from a party that comes near (`shy`), and hit they follow
  [animals-fight-back](animals-fight-back.feature.md). `sight` must be above `shy`; a shot from afar must be possible.
* A herd runs together: with `shy` each one decides alone. If they scatter oddly, let one that flees take its family
  within some metres along (`callPack` does it for wolves on the attack).
* Clear of trees: at full gallop they must not stick at trunks; check with a scenario in the thick of a forest.
* Places, by `monster` lines, away from roads, towns and wolves: in the forests of Pagirys, Kernavė, Belozersk, Medvėgalis
  and Ritterburg one or two herds each (a stag, two to four hinds) and one or two lone foxes. One herd in the
  sacred grove of Medvėgalis (`sacred 392 185 36`): the penalty for a kill there works by the `animal` column already.
* Loot: a fox carries a Fox fur (`fox_fur`, 30 gold) now and then. `treasure` only rolls a level, no fixed item: a small new
  column (`ITEM PERCENT%`) in monsters.tsv, rolled in `rollLoot`. Deer carry nothing: a hide or meat would be a new item.
* The test map `test-animals` gets the three beside a villager.
* Not here: sounds ([animal-sounds](animal-sounds.feature.md)), wolves hunting deer
  ([wolves-hunt-deer](../wolves-hunt-deer.feature.md)), the hunting quest
  ([sacred-forest-hunt](../sacred-forest-hunt.feature.draft.opus.md): a giant white stag, this stag with another coat).
* Tests: the fixed loot, the herd rule if made, the rows in `animal-click-no-attack`'s list; `bin/mapcheck` clean.
* Docs: design.md (Animals, the loot column), glossary.md, modeling.md, where-is-x.md, `content/credits.txt`.

## Play-test

* `bin/game --play tests/play/forest-wildlife.txt`: the edge of a Pagirys forest, a herd ahead. They graze; walk at them and
  they gallop off between the trees.
* Shoot the stag with a bow: above half health it comes at you with its antlers, below it flees.
* `bin/game --play tests/play/forest-wildlife.fox.txt`: a fox trots alone, runs from you. Killed, some carry a Fox fur.
* Do they look right beside the wolves and the people?
