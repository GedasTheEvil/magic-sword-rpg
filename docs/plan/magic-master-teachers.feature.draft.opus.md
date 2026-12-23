# The master and grandmaster teachers of magic, one on each path

Status: draft 2026-12-24, size S, needs [path-choice](path-choice.feature.draft.opus.md), [magic-master](magic-master.feature.draft.opus.md), [magic-master-self](magic-master-self.feature.draft.opus.md) first. On hold: the path choice is the user's story event; the teachers below are a proposal.

## Idea

Decided by the user (2026-12-15, design.md The path): master of every school of the elements and the self has two teachers,
one on each path, each teaching only a party of their path; grandmaster of an elemental school only on the Pagan path, of a
self school only on the Christian. Today `canLearnRank` (`src/rules/rank_trainers.cpp`) refuses master and above always.

## Plan (a proposal)

| School | Pagan master | Christian master | Grandmaster |
|---|---|---|---|
| fire | Tarvydas M | Brother Ludger R | Tarvydas |
| air | Tarvydas M | Brother Ludger R | Tarvydas |
| water | Tarvydas M | Father Savva B | Almantas M |
| earth | Visvaldas M | Ambrosius R | Visvaldas |
| spirit | Almantas M | Father Gerold R | Father Gerold |
| mind | Austėja M | Father Gerold R | Brother Ludger |
| body | Milda M | Father Dietmar K | Father Dietmar |

* `rank_trainers`: a `trains` line may end in `path christian|pagan`; `RankLearnCheck::Path` reads the party's path.
* The master books at Ambrosius, the master stones at Visvaldas' guild; whether stones may teach master at all is open
  (the user limited them to normal and expert).
* The same for the grandmaster of the weapon, armour and other skills, on either path (a third tier class only).

## Open questions (the user's)

* The people; whether Slavic priests count for the Christian path; stones or only books at master for a pagan party.

## Play-test

* To write with the path.
