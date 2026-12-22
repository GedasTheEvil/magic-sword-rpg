# Church and temple: healing and donations

Status: draft 2026-12-20, size M, prio medium, needs [kernave-districts](kernave-districts.feature.draft.opus.md) first.

## Idea

Split from [kernave-city](solved/kernave-city.feature.md) (2026-12-20). The user, 2026-12-20: the church offers
healing and donations; it will also teach some skills, later, once the skills are refined. The temple of the old
gods by Kernavė's oak gets the same (both faiths alike).

## Plan

* A building screen with two services, the church's and the temple's alike:
  * Heal: the whole party's health and conditions back for gold (MM's temple; the price by building, a new
    `buildings.tsv` column; the first paid healing in the game).
  * Donate: one donation at the building's fixed price (20 to 100 gold, plan reputation; a `buildings.tsv` column),
    gold from the purse and a thanks on the message line. It does nothing yet: plan reputation gives it its effect.
* Kernavė's church (the Germanic district, plan kernave-districts) with a priest, and a temple of the old gods by the
  oak (the Baltic district; a model of the implementer's choice) with a žynys (who will teach rune lore: plan
  letters-runes). Both `npcs.tsv` rows, talk files.
* Pagirys's temple (plan [grove-temple](grove-temple.feature.draft.opus.md)) has the same services: one shared code,
  built by whichever of the two plans comes first.
* Skills taught at the church and the temple: merchant (the user, 2026-12-22), the rest by the table of plan
  [skill-teachers](skill-teachers.feature.draft.opus.md); no membership.
* Unit tests: healing (price, too little gold, conditions cleared), a donation (gold taken, too little gold).

## Play-test

* Hurt and with a condition, heal at the church: health full, the condition gone, the gold taken. Donate: the gold
  taken, a thanks. The same at the temple.
