# The path choice: the party's Christian or Pagan path and what it gates

Status: solved 2026-12-28 (play-tested by the user). Was: implemented 2026-12-27, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs [promotion-quests](promotion-quests.feature.md) first.

## Idea

Found 2026-12-20: the path (Christian or Pagan, [design.md](../../design.md#party), The path) gates the master teachers,
the third promotion, Light and Dark, and the other side's guards (plan path-hostility), but the game has no path. This
plan builds the path's state and what it gates; the story event that makes the choice comes with the main quest,
which the user drafts over time.

## Plan

* Party state: the path, none until chosen, then `christian` or `pagan`, never changed; saved (a new tag, default
  none for old saves).
* A quest reward `path christian|pagan` sets it (the event itself: a later story plan); a play-script command too.
* What it gates, as design.md says: master of a magic school only from a teacher of the party's path (plan
  [rank-trainers](rank-trainers.feature.md) reads it); grandmaster of elemental schools Pagan only, self
  schools Christian only; Light or Dark after the third promotion by the path.
* Third promotion: a quest reward `promote` reads the path for the tier-3 row (Paladin or Leitis, ...). Its givers:
  below; the mechanism here (plan [promotion-quests](promotion-quests.feature.md) builds the
  `promote` reward).
* Who gives the third promotion, and its quests: moved to plan
  [third-promotions](../third-promotions.feature.draft.opus.md) (2026-12-27), with the user's decisions.
* The Awards page shows the path.
* Unit tests: set once, refused twice; each gate; the tier-3 row by path.

* The teachers of magic from master on: plan [magic-master-teachers](../magic-master-teachers.feature.md).

## The event

Decided by the user, 2026-12-26: after the raid on the party's fort, two envoys, two lords, an oath: plan
[path-envoys](../path-envoys.feature.draft.opus.md). This plan can be built before it, with the play-script command.

## Built

* `Party::path`; `choosePath` (`src/rules/party_path.h`) sets it once and moves the reputations (`pathChosen`, +20 and -20).
  Saved as `path christian|pagan`; a save without it has none.
* `quests.tsv`: a column `path` (the reward), and `promote CLASS path` for the tier 3 row by the party's path.
* A talk file's master of an elemental or a self school names its teacher's side: `trains fire master pagan`. Grandmaster
  names none, the school decides.
* The Awards page: "The Christian path" or "The Pagan path", first under Promotions, on every member's page.
* The scenario command `path christian|pagan`, as the oath: the reputations move too.

Decided by the agent:

* Before the choice nothing is lost: normal and expert magic, and every rank of the weapon, armour and misc skills, are
  taught as before. Master of a magic school was refused to everyone, and has no teacher in the game; still so.
* A quest that sets the path is not offered once there is one, and one already taken is not rewarded: "The party has chosen
  the Pagan path already". A quest that promotes by the path is not offered before it.
* Light and Dark need no check of their own: skills.tsv gives them to the tier 3 rows of their path alone (a test holds it).
* No master of magic teaches yet (plan magic-master-teachers), so a refusal by the path is in the unit tests, not in play. Since
  then that plan has added them.

## Play-test

* `bin/game --play tests/play/path-choice.txt`: the party has chosen the Pagan path, in Laumkiemis.
* I, then A: "The Pagan path" first under Promotions; the same for 1 to 4. A right-click says what it means.
* The Stats button: Friendly with the Balts (+20 from the choice).
* F5, F9: the Awards page still shows it. A game saved before this plan loads and shows no path.
