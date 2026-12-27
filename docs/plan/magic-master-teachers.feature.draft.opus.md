# The master and grandmaster teachers of magic, one on each path

Status: draft 2026-12-24, size S, needs [path-choice](path-choice.feature.md), [magic-master](solved/magic-master.feature.md), [magic-master-self](solved/magic-master-self.feature.md) first. On hold: the path choice is the user's story event; the teachers below are a proposal.

## Idea

Decided by the user (2026-12-15, design.md The path): master of every school of the elements and the self has two teachers,
one on each path, each teaching only a party of their path; grandmaster of an elemental school only on the Pagan path, of a
self school only on the Christian. The gate is built (plan path-choice): a talk line `trains fire master pagan` teaches a party
on that path alone; `trains fire grandmaster` names no path, the school decides. This plan adds the people.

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

* The `trains` lines of the table above. A person with a master of each side is not possible: one line a skill and rank.
* `rank_trainers_test.cpp` ("no school above expert") lists who teaches the schools: update it.
* The master books at Ambrosius, the master stones at Visvaldas' guild; whether stones may teach master at all is open
  (the user limited them to normal and expert).
* The same for the grandmaster of the weapon, armour and other skills, on either path (a third tier class only).

## Open questions (the user's)

* The people; whether Slavic priests count for the Christian path; stones or only books at master for a pagan party.

## Play-test

* To write with the path.
