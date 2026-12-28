# The master and grandmaster teachers of magic, one on each path

Status: solved 2026-12-28 (play-tested by the user). Was: implemented 2026-12-27, waiting for the user's play-test. Was: draft 2026-12-24, size S, needs [path-choice](path-choice.feature.md), [magic-master](magic-master.feature.md), [magic-master-self](magic-master-self.feature.md) first. The teachers below are decided (the user, 2026-12-27).

## Idea

Decided by the user (2026-12-15, design.md The path): master of every school of the elements and the self has two teachers,
one on each path, each teaching only a party of their path; grandmaster of an elemental school only on the Pagan path, of a
self school only on the Christian. The gate is built (plan path-choice): a talk line `trains fire master pagan` teaches a party
on that path alone; `trains fire grandmaster` names no path, the school decides. This plan adds the people.

## Plan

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

## Decided

With the user, 2026-12-27: the table as it is; Slavic priests count for the Christian path; master spells from books only, no
master stones. The grandmasters of the weapon, armour and other skills are not part of this plan.

## Decided by the agent

* The master books did not exist: the 18 spells could only be cast from scrolls and sticks. Now a book each (`books.tsv`),
  40 gold a mana as the expert ones (400 to 1000), in Latin letters, with a look of its own a school (gilt bands over the cover).
* Who sells them, one of each a week: Ambrosius (R), who has every other book, and the merchant Wendel (K), who asks no oath
  and is in the duke's city: a pagan party reaches him even once the Order's guards turn on it (plan path-hostility). Neither
  asks for a path. Not the pagan teachers: they write nothing down. Not Skaistė: hers are spells for one use.
* Soften Stone's and Clear Mind's books exist and are sold nowhere, as their scrolls: nothing causes stone or insanity yet.
* The Guild of Earth in Medvėgalis has the rank grandmaster (`shops.tsv`), or its keeper could not teach it. Its wares are the
  same; Visvaldas teaches members only, as before.
* A refusal by the path names its lesson: "Master Fire magic: only on the Pagan path". Before, Tarvydas' five tiles would have
  said the same words. Each teacher also has a topic that says whom they teach, and why.
* Grandmaster needs a third tier class, which no quest gives yet (plan third-promotions): in play its tile says "No
  Elementalist is a grandmaster in Fire magic".

## Play-test

* `bin/game --play tests/play/magic-master-teachers.txt`: a pagan party before Tarvydas' house. F, 4 for Eglė: "Master Fire
  magic for 2000", air and water too; a click takes 2000 gold. Then I: drop the gilt book on her, C shows Sea of Flames.
* `bin/game --play tests/play/magic-master-teachers.christian.txt`: a Christian party before Father Gerold's church. F, 3 for
  Bruno, More: spirit and mind for 2000 each; his gilt book teaches Shared Bread.
* The same Christian party at Ambrosius', the house north of the square: earth for Eglė, and the gilt books on his second shelf.
* Read what the teachers say ("A master's hand", "A master's blessing"): does each sound like themselves?
