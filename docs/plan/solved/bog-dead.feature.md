# The bog's dead: the first undead, in Raganu raistas

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs nothing first.

## Idea

Found 2026-12-20: the lore's dead and ghosts "from the graves and the bogs" ([game-lore.md](../../game-lore.md#creatures))
have no monster, and Turn Undead has no target. The bog Raganų raistas in Pagirys is scenery only. The first undead:
the bog's drowned dead.

## Plan

* A model (Blender 5, skinned `.glb`): a drowned body, bog-dark skin, rags and weed; clips walk (slow), idle, `att`,
  die. A family of three (`monsters.tsv`): the drowned, the bog walker, and a ghost (a pale see-through tint, it
  floats) as the third. `undead yes` (the column Turn Undead reads), resistant to poison and mind; weak to fire.
* Raganų raistas: always there, in its deepest part, day and night (the user, 2026-12-20: no monster is hidden
  unless a special event makes it appear; [design.md](../../design.md#monsters)). They may lie under the water, seen or
  not, and rise to attack once the party comes in range, whatever the time of day. `bin/mapcheck` clean.
* Lore line: the herb woman or the elder warns of the bog (a topic).

## Quest

In the bog itself the dead are plain monsters, no quest (the user, 2026-12-20). Their lair, a cave under the bog,
is plan [bog-cave](../bog-cave.feature.draft.opus.md): the Fighter's promotion quest.

## Play-test

* `bin/game --play tests/play/bog-dead.txt` (day), `tests/play/bog-dead.night.txt` (night): at the north edge of the
  deepest pool. The ghost floats see-through over it, a pale light at night; nothing else to see yet.
* Wade in: about 9 m from them the drowned and the bog walkers get up out of the water (an arm, sitting up, standing)
  and come, slowly.
* Key 3, then Z (Turn Undead): those standing flee. Key 4, then Z (Fire Bolt): "weak to fire".
* Run off: they go back and lie down. In the elder's house the topic Raganų raistas warns of them.
