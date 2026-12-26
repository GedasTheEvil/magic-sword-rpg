# The errand's gifts: the chief's favour, amber, the sable fur

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs [dukes-errand](dukes-errand.feature.md), [kernave-districts](kernave-districts.feature.md) first.

## Idea

Split from [dukes-errand](dukes-errand.feature.md) (2026-12-20). The user, 2026-12-19: some letters need a gift fetched first, to go
with the letter.

## Plan

* Medvėgalis: no gift; the chief asks a favour back before he answers (bring fire from Laumkiemis' oak altar in a
  clay pot? a small fetch quest: the pot, the fire, the way back).
* Ritterburg: a gift of amber from the coast (bought or found: where, the implementer's choice).
* Belozersk: a good hunting falcon or a sable fur from a Kernavė trader (bought; the fur trader of plan
  kernave-districts).
* Each lord's answer waits for his gift or favour (a second `deliver` or a `needs`, plan quest-deliver).

## As built (2026-12-23; the agent's choices)

* The gift is part of the letter's goal in quests.tsv: `bring duke_letter_ritterburg 1 amber_gift 1`. Without it the lord says what is
  missing and takes nothing. The log line, its right-click text and the duke, asked again, name the gift and its seller.
* Amber: 60 gold, four pieces at Rimtautas' in Medvėgalis, who trades with the coast. The sable: Radko in Kernavė has it
  already (plan kernave-districts); the market of plan slavic-shops sells it too. No falcon.
* The chief's favour is a quest of its own, offered only while the party has his letter (new column `during`): he gives a clay pot,
  the elder Vaidotas (he keeps the village's hearth) fills it with embers. 500 experience and +1 with the Balts; the letters' and
  the deed's rewards stay. The embers never go out: no clock on the way back.
* A save from the middle of the errand: a letter not handed over yet now needs its gift too; an answer already given stands,
  and no favour is asked for it.
* The three letters have a band and a sign each: a green oak leaf, a black cross, a blue boat.
* The Awards page wraps every quest and award line that is too long, the rest of it further in.

## Play-test

* `bin/game --play tests/play/errand-gifts.txt`: before Skirmantas' hall with the letter: he asks for the favour, the tile "A favour"
  gives his pot. The Awards page (I, then Awards): the long lines go on in the next one. Then Vaidotas in Laumkiemis.
* `bin/game --play tests/play/errand-gifts.elder.txt`: before Vaidotas' house with the pot: he fills it.
* `bin/game --play tests/play/errand-gifts.commander.txt`, `.prince.txt`: no gift, no answer. With it:
  `bin/game --play tests/play/errand-gifts.commander-gift.txt`, `.prince-gift.txt`, `.chief-gift.txt`.
