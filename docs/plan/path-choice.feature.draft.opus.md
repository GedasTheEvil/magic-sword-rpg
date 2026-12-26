# The path choice: the party's Christian or Pagan path and what it gates

Status: draft 2026-12-20, size M, needs [promotion-quests](solved/promotion-quests.feature.md) first.

## Idea

Found 2026-12-20: the path (Christian or Pagan, [design.md](../design.md#party), The path) gates the master teachers,
the third promotion, Light and Dark, and the other side's guards (plan path-hostility), but the game has no path. This
plan builds the path's state and what it gates; the story event that makes the choice comes with the main quest,
which the user drafts over time.

## Plan

* Party state: the path, none until chosen, then `christian` or `pagan`, never changed; saved (a new tag, default
  none for old saves).
* A quest reward `path christian|pagan` sets it (the event itself: a later story plan); a play-script command too.
* What it gates, as design.md says: master of a magic school only from a teacher of the party's path (plan
  [rank-trainers](solved/rank-trainers.feature.md) reads it); grandmaster of elemental schools Pagan only, self
  schools Christian only; Light or Dark after the third promotion by the path.
* Third promotion: a quest reward `promote` reads the path for the tier-3 row (Paladin or Leitis, ...). Its givers:
  below; the mechanism here (plan [promotion-quests](solved/promotion-quests.feature.md) builds the
  `promote` reward).
* Who gives the third promotion (the user, 2026-12-23): someone on the side of the chosen path, in the Order's town
  (Ritterburg) or in the Baltic town (Medvėgalis), not the main quest's giver. Where the second tier's giver is on that
  side, the same person can give it. The Slavic lands give the second tier only: the Hunter's giver there is neutral, so
  the Hunter's third is the Order's or the Balts' too. So each class has a giver on each side (the agent's reading).
  Not now: the second tier first.
* The Missionary's third (the user, 2026-12-23): on the Pagan path the krivis in Medvėgalis (Almantas, plan
  [pagan-chief](solved/pagan-chief.feature.md)), to Vaidila / Vaidilutė; on the Christian path the archbishop of
  Ritterburg (a new person, in its stone church), to Inquisitor. The quest completes the church
  at the party's fort, as a church or a temple: plan [fort-temple](fort-temple.feature.draft.opus.md).
* The Awards page shows the path.
* Unit tests: set once, refused twice; each gate; the tier-3 row by path.

* The teachers of magic from master on: plan [magic-master-teachers](magic-master-teachers.feature.draft.opus.md).

## The event

Decided by the user, 2026-12-26: after the raid on the party's fort, two envoys, two lords, an oath: plan
[path-envoys](path-envoys.feature.draft.opus.md). This plan can be built before it, with the play-script command.

## Play-test

* A play script with the path set to Pagan: a Christian master teacher refuses, the Awards page shows the path.
