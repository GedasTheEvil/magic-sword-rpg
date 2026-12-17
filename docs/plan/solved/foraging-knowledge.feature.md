# Foraging becomes a knowledge

Status: solved 2026-12-17 (play-tested by the user). Was: implemented 2026-12-17, waiting for the user's play-test. Was: draft 2026-12-15, size M, needs nothing first.

## Idea

The user, 2026-12-15: Foraging is a knowledge (design.md Party, Knowledge), not a skill. No levels, no ranks:
a party that knows it can pick every reagent that grows ([foraging](foraging.feature.md)); one that does not
cannot. Alchemy stays the skill that is levelled: in MM6-8 alchemy is strong until the party is around level 20 and
then fades, so two levelled skills for the same reagents (foraging and alchemy) are too much. One purchase that pays
off early and costs nothing later fits that arc.

## Plan

* The skill goes: the `foraging` row of skills.tsv, `Skill::Foraging` and its name (src/world/tables.h), the class
  lists (hunter, herbalist in classes.tsv), Ruta's starting skill (party_default.tsv), the Misc skills list in
  design.md (Party). No save format yet: nothing to keep loading.
* The knowledge comes: a `foraging` row in knowledge.tsv (a price, say 150: cheap, the first map's), its award row
  in awards.tsv ("Foraging": "Knows which mushrooms, berries and herbs are good, and how to pick them.").
* Picking needs it (src/rules/forage.h): without it the use key or a click on a plant says "Nobody in the party
  knows how to forage this" and the plant stays; the hint in reach says so too, not "Space to pick". With it,
  everything picks as now. Unit tests: picking refused without, allowed with.
* Who knows it at the start (the user, 2026-12-15): a herbalist brings it. Since plan
  [knowledge-per-person](knowledge-per-person.feature.md) a knowledge is the character's own: every
  herbalist knows Foraging from birth (its award on its own page), the party forages while a conscious member knows
  it (`knows(party, id)`). Hunters do not bring it. A rule in the start knowledge (createCharacter reads
  knowledge.tsv's `start`, today homelands or `all`: add a class there, e.g. `start herbalist`, or a class column),
  unit-tested: with a herbalist, without, the class changed before Accept. A party without one
  learns it from Žieda, the herb woman (`teaches foraging` in zieda.txt).
* Her quest (plan village-quests, bring 5 chanterelles and 5 bilberries) stays doable either way: she teaches what
  she asks for. Her offer text may point to it ("If you do not know a chanterelle from a toadstool, I can teach
  you").
* design.md: Party's knowledge list and Misc skills, Alchemy's Foraging paragraph (the knowledge gates picking; the
  reason above).
* Later, not here: rarer reagents in later regions need nothing more than this knowledge (no rank gates); if a
  late-game reagent should be harder to get, it is placed harder to reach (deep forest, a quest), not gated by a
  level.

## Done (2026-12-17)

As planned. Rūta's second skill pick is now Identify item (body, identify item). knowledge.tsv's `start` takes tier 1
class ids beside the homelands (checked against classes.tsv on load; a promoted herbalist reads its tier 1 class).
Learning stays per person (plan knowledge-per-person): Žieda teaches the selected one, whose Awards page lists it.
A new scenario setup line `forget ID` (no member knows ID) makes a party without the herbalist's knowledge.

## Play-test

`bin/game --play tests/play/foraging-knowledge.txt` (the default party with Foraging taken away, 300 gold, a
chanterelle 2 m ahead in the forest).

* The chanterelle's hint says nobody in the party knows how to pick it; Space says "Nobody in the party knows how to
  forage the Chanterelle", the plant stays.
* Walk to Žieda (the herb woman's house, west of the village street): Learn Foraging for 150 gold; the selected one's
  Awards page lists Foraging under Knowledge; back in the forest the plants pick.
* `bin/game` (the default party): Rūta's Skills page has no Foraging (body, identify item); her Awards page lists
  Foraging; the party picks at once.
* The creation screen: Rūta changed to a Hunter before Accept: the party cannot pick; a herbalist kept: it can.
