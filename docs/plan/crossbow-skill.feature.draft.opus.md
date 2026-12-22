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
* Ranks per class (proposal): the Hunter's line as its bow (expert, master, grandmaster, grandmaster), the Fighter's
  as its bow (normal, expert, expert, expert), nobody else. At creation the Hunter keeps bow as a fixed skill, crossbow
  joins its pick list and the Fighter's.
* Items: `crossbow` and a better one in ranged.tsv, with a Blender model, a grid picture and the doll layer
  (`tools/paper_doll.py`). Against a bow: a harder hit, a longer recovery, so the skills play differently (the numbers
  balanced in the table). `crossbow` is the skill's `start_item`.
* Sold: the smith in Laumkiemis none or one (a rare thing there); the Order's armourer (plan
  [order-shops](order-shops.feature.draft.sonet.md)) the good ones. A shop that sells it teaches it (plan
  [skill-teachers](skill-teachers.feature.draft.opus.md)).
* Slings go: the skill (enum, `SKILL_NAMES`, `src/world/tables.cpp`, skills.tsv), the item (ranged.tsv), the smith's
  stock (shops.tsv), the "bow or sling" texts (`src/rules/character_stats.cpp`: "bow or crossbow"), the tests, and the
  media nothing else uses (`sling*` models, pictures, sounds; the sling stone if no missile draws it), with their
  builders in `tools/blender/models/items.py` and `paper_doll.py`. grep `sling` at the end.
* Saves name skills and items, and old saves must keep loading: a `sling` skill line and a sling item (in the grid or
  worn) are dropped, never a failure; the skill points spent on sling are given back (default). Crossbow is unknown in
  an old save. Unit tests: a save with both, and the old fixtures.
* design.md: Weapons and the Hunter's bonus are in (2026-12-22); numbers and ranks once built. Glossary: crossbow.
* Unit tests: a crossbow reads the crossbow skill and not bow, and the other way round; each path's bonus.

Open (the user's; else the default):
* The Missionary and the Herbalist could use only slings: without them they have no ranged weapon at all. Default: so
  be it (they have spells).
* Is the bonus enough, or does the other weapon's top rank drop too (Warden: bow to master, Girinis: crossbow to
  master)? Default: the bonus only, grandmaster in both.

## Play-test

* A play script with a Hunter who knows both skills: shoot the bow, then the crossbow (slower, harder); the Skills page
  lists both. Promoted to Warden: crossbow +5; to Girinis: bow +5.
