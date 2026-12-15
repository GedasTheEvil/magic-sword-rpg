# Foraging becomes a knowledge

Status: draft 2026-12-15, size M, needs nothing first.

## Idea

The user, 2026-12-15: Foraging is a knowledge (design.md Party, Knowledge), not a skill. No levels, no ranks:
a party that knows it can pick every reagent that grows ([foraging](solved/foraging.feature.md)); one that does not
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
* Who knows it at the start (the user, 2026-12-15): a herbalist brings it. A new party with at least one herbalist
  knows Foraging (its award on every page) from the creation screen's Accept and the default party (Ruta); change
  that class before Accept and, with no herbalist left, the party does not know it. Hunters do not bring it. Checked
  once, at the party's making: once known it stays (a knowledge is the party's), even if the herbalist dies. A rule
  in the start knowledge (giveStartKnowledge: a knowledge row's `start` by class, e.g. `start herbalist`, or a
  class column), unit-tested: with a herbalist, without, the class changed before Accept. A party without one
  learns it from Žieda, the herb woman (`teaches foraging` in zieda.txt).
* Her quest (plan village-quests, bring 5 chanterelles and 5 bilberries) stays doable either way: she teaches what
  she asks for. Her offer text may point to it ("If you do not know a chanterelle from a toadstool, I can teach
  you").
* design.md: Party's knowledge list and Misc skills, Alchemy's Foraging paragraph (the knowledge gates picking; the
  reason above).
* Later, not here: rarer reagents in later regions need nothing more than this knowledge (no rank gates); if a
  late-game reagent should be harder to get, it is placed harder to reach (deep forest, a quest), not gated by a
  level.

## Play-test

* `bin/game --play tests/play/foraging-knowledge.txt` (a party without a herbalist, in the forest): a
  plant in reach says nobody knows how to forage it; Space does nothing.
* Žieda teaches Foraging for gold; back in the forest the plants pick; the Awards page lists Foraging under
  Knowledge for every character.
* The Skills page of Ruta (the default party) no longer lists Foraging; the default party picks at once.
* The creation screen: a party with a herbalist starts knowing Foraging; the herbalist's class changed before Accept,
  it does not.
