# Crossbow: a skill of its own, crossbows, the Hunter's path bonus, no more slings

Status: draft 2026-12-22, size M, needs [tier3-perks](tier3-perks.feature.draft.opus.md) first.

## Idea

The user, 2026-12-22: two skills for ranged weapons, one for bows and one for crossbows, so a Hunter can specialize in
one or the other. The path strengthens one: siding with the Order gives a bonus to the crossbow, the Pagan path a bonus
to the bow. Each path has its strengths. Slings disappear from the game: bow and crossbow are the only ranged skills.

Today: `bow` covers "bows and crossbows" (ranged.tsv's head comment), and no crossbow item exists.

## Plan

* A new weapon skill `crossbow` (the `Skill` enum and `SKILL_NAMES`, the ranged skills in `src/world/tables.cpp`, a
  skills.tsv row); `bow` is bows only (ranged.tsv's comment). Every read of the bow skill checked: attack, Armsmaster,
  the starting item, the Skills page.
* The path bonus, by plan [tier3-perks](tier3-perks.feature.draft.opus.md)'s `skill_bonus` column: Warden of the Order
  (`hunter_light`) `crossbow+5`, Girinis (`hunter_dark`) `bow+5` (+5 is the Fighter's number; the user gave none).
* Ranks per class (the user, 2026-12-22): every class learns both skills, few get far.

  | Class | Skill | Tier 1 | Tier 2 | Tier 3 (both paths) |
  |---|---|---|---|---|
  | Hunter | bow, crossbow | expert | master | grandmaster |
  | Fighter | bow, crossbow | normal | expert | master |
  | Missionary | crossbow | normal | expert | expert |
  | Missionary | bow | normal | normal | normal |
  | Sorcerer, Herbalist | bow | normal | normal | expert |
  | Sorcerer, Herbalist | crossbow | normal | normal | normal |

  The path gives the bonus only: no rank depends on it (a Vaidila keeps crossbow expert).
* Creation (the user, 2026-12-22): the Hunter's bow stays fixed, crossbow joins its pick list; bow and crossbow join the
  Fighter's; the Missionary, Sorcerer and Herbalist pick neither, they learn it from a teacher.
* Items: `crossbow` and a better one in ranged.tsv, with a Blender model, a grid picture and the doll layer
  (`tools/paper_doll.py`). Against a bow: a harder hit, a longer recovery, so the skills play differently (the numbers
  balanced in the table). `crossbow` is the skill's `start_item`.
* Sold and taught (the user, 2026-12-22): crossbows only in the Order's town, by its armourer (plan
  [order-shops](order-shops.feature.draft.sonet.md)); the smith in Laumkiemis sells bows, no crossbow. A shop teaches
  what it sells (plan [skill-teachers](skill-teachers.feature.draft.opus.md)): bow in Laumkiemis, crossbow in the
  Order's town.
* Slings go: the skill (enum, `SKILL_NAMES`, `src/world/tables.cpp`, skills.tsv), the item (ranged.tsv), the smith's
  stock (shops.tsv), the "bow or sling" texts (`src/rules/character_stats.cpp`: "bow or crossbow"), the tests, and the
  media nothing else uses (`sling*` models, pictures, sounds; the sling stone if no missile draws it), with their
  builders in `tools/blender/models/items.py` and `paper_doll.py`. grep `sling` at the end.
* Saves name skills and items, and old saves must keep loading: a `sling` skill line and a sling item (in the grid or
  worn) are dropped, never a failure; the skill points spent on sling are given back (default). Crossbow is unknown in
  an old save. Unit tests: a save with both, and the old fixtures.
* design.md: Weapons and the Hunter's bonus are in (2026-12-22); the numbers once built. Glossary: crossbow.
* Unit tests: a crossbow reads the crossbow skill and not bow, and the other way round; each path's bonus; the ranks above.

## Play-test

* A play script with a Hunter who knows both skills: shoot the bow, then the crossbow (slower, harder); the Skills page
  lists both. Promoted to Warden: crossbow +5; to Girinis: bow +5.
