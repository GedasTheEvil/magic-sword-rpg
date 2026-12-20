# The path choice: the party's Christian or Pagan path and what it gates

Status: draft 2026-12-20, size M, needs [promotion-quests](promotion-quests.feature.draft.opus.md) first.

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
  [rank-trainers](rank-trainers.feature.draft.opus.md) reads it); grandmaster of elemental schools Pagan only, self
  schools Christian only; Light or Dark after the third promotion by the path.
* Third promotion: a quest reward `promote` reads the path for the tier-3 row (Paladin or Leitis, ...). Its givers
  come with the story (the Missionary's: plan [fort-temple](fort-temple.feature.draft.opus.md)); the mechanism here (plan [promotion-quests](promotion-quests.feature.draft.opus.md) builds the
  `promote` reward).
* The Awards page shows the path.
* Unit tests: set once, refused twice; each gate; the tier-3 row by path.

## Open questions

* The choice event (who, where, when): the main quest's, the user's.

## Play-test

* A play script with the path set to Pagan: a Christian master teacher refuses, the Awards page shows the path.
