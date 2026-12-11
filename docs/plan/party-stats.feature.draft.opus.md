# Party stats: characters, classes, attributes, skills

Status: draft 2026-12-11, size L, needs nothing first.

## Idea

From the data-tables grill (2026-12-11): the party's data is its own plan. Four characters, each with a class,
attributes, skills, health and mana, the equipment slots of the paper doll (data-tables), as data the party UI shows.
To refine with the user first: design.md's open questions 1 (fixed four or hire, classes and promotions or races and
classes), 2 (skill ranks), 6 (attributes).

## Plan

* Grill the open questions, write the answers into design.md.
* The class and skill tables in the data-tables format (`content/tables/`, TSV).
* The party's state in a GL-free library: characters, attributes, skills, health and mana, the equipped items by
  slot; unit tests.

## Play-test

* `bin/game`: the party of four is there with its stats (shown by plan party-ui).
