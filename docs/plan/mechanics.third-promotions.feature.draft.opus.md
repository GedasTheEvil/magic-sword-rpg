# The third promotions: who gives them on each path, and their quests

Status: draft 2026-12-27, size L, needs [path-choice](solved/path-choice.feature.md), [path-envoys](events.path-envoys.feature.draft.opus.md) first.

## Idea

Split off plan path-choice, which builds the mechanism only: a quest's reward `promote CLASS path` moves a tier 2 class on
to the tier 3 row of the party's path. No quest uses it yet, so nobody reaches the third tier.

## Decided

* Who gives it (the user, 2026-12-23): someone on the side of the chosen path, in the Order's town (Ritterburg) or in the
  Baltic town (Medvėgalis), not the main quest's giver. Where the second tier's giver is on that side, the same person
  can give it. The Slavic lands give the second tier only: the Hunter's giver there is neutral, so the Hunter's third is
  the Order's or the Balts' too. So each class has a giver on each side (the agent's reading). The second tier comes first.
* The Missionary's (the user, 2026-12-23): on the Pagan path the krivis in Medvėgalis (Almantas, plan
  [pagan-chief](solved/pagan-chief.feature.md)), to Vaidila / Vaidilutė; on the Christian path the archbishop of
  Ritterburg (a new person, in its stone church), to Inquisitor. The quest completes the church at the party's fort, as a
  church or a temple: plan [fort-temple](looks.fort-temple.feature.draft.opus.md) builds it, not this plan.
* The Hunter's on the Christian path: plan [sacred-forest-hunt](quests.sacred-forest-hunt.feature.draft.opus.md) builds it.
* The Hunter's on the Pagan path, to Girinis (the user, 2026-12-28), in two stages. This plan builds it; the giver and the texts are open.
  1. **Guard the forest**: the same sacred forest, near Medvėgalis, against the Order's hunters, the "poachers".
  2. **Those who sent them**: go to Ritterburg, find the group of hunters outside the city that sent the poachers, and destroy them.

  Each stage pays its share of the experience, the promotion comes with the second ([design/quests.md](../design/quests.md), Stages). The agent's: a
  thing on the poachers (a letter, a badge) points to Ritterburg; the hunters have a camp in the region's own map, away from the gate and its
  guards, so the fight does not turn the city on the party; they are enemies from the start, not villagers, so no reputation is lost for an attack.

## Plan

* The rest: Fighter, Sorcerer, Herbalist on both paths, the Hunter on the Pagan one. Each a giver, a task, texts (the Hunter's task: above).
* A quest row per side needs a gate plan path-choice does not have: offered only on a given path. `promote CLASS path`
  alone opens on either path, so without the gate both sides' givers would offer it.
* Each needs the second tier's quest (`needs`): a member still in the first tier is not promoted.
* `awards.tsv`: `promotion_<row>` and `honorary_<row>` for both tier 3 rows of the class (the table check asks for them).

## Open questions (the user's)

* The people and the tasks (the Hunter's and the Missionary's tasks are decided, above).

## Play-test

* To write with the quests.
