# The lords' words: Skirmantas is the duke's vassal, Mstislav is offered to be

Status: draft 2027-01-02, size S, needs nothing first.

## Idea

The user, 2027-01-02: the bajoras of Medvėgalis is a **direct vassal** of the duke of Kernavė. The boyar of Belozersk is **offered** to come under the duke's wing. The game's texts say otherwise.

## Plan

* `content/talk/medvegalis/skirmantas.txt`: the header, "The duke" ("Here he is a neighbour", "neither of them knelt"). Still proud, but a vassal: he holds the hill from the duke.
* `npcs.tsv`, `skirmantas`: "He calls the duke of Kernavė his equal".
* `quests.tsv`, `dukes_errand`: "three lords, my neighbours and not my men"; `letter_medvegalis`: why a vassal gets a sealed letter and may ask for a favour first.
* `content/talk/kernave/vytenis.txt`, "The answers": "three such neighbours".
* `content/talk/belozersk/mstislav.txt`, "Duke Vytenis": "He is no lord of mine and I am none of his". The duke's letter carried the offer, and his answer, friendship and prices, steps
  round it (the agent's). He has not said no.
* Look for more: `grep -rlE 'duke|Vytenis' content/talk content/texts`. Konrad stays the duke's peer.
* No rule changes. Docs: game-lore.md and the glossary have it already.

## Play-test

* The errand's three lords: is it plain who is whose man?
