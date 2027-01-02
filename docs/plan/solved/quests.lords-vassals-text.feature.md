# The lords' words: the duke's letters please them, and nobody says what is in them

Status: solved 2027-01-02 (play-tested by the user). Was: implemented 2027-01-02, waiting for the user's play-test. Was: draft 2027-01-02, size S, needs nothing first.

## Idea

The user, 2027-01-02: the bajoras of Medvėgalis is a **direct vassal** of the duke of Kernavė. The boyar of Belozersk is **offered** to come under the duke's wing. The game's texts say otherwise.

The user, the same day, on the duke's errand: he has invited every people into Kernavė already, so the relations are lukewarm at least. His three letters promise each lord something and bring them
closer: the beginning of a warm relation. **That is lore; the party gets one glimpse of it.**

## Rule: the letters (the user, 2027-01-02)

* What each lord wants first stays as it is: the embers, the amber, the sable.
* Then he reads, and is **pleased**: he did not expect the duke to hold him so high. He **does not say what the letter says**. In short: "Very well. This is my reply. Keep it sealed."
* Nobody else tells it either: not the duke when he gets the answers, not the stewards and scribes.
* Each in his own voice; proposals (the agent's):
  * Skirmantas: "Hm. ... I did not think that he would write this. Not to me. Very well. Here is my reply. It is sealed, and it stays sealed."
  * Konrad: "I had expected courtesy. This is more than courtesy. Very well: my reply. You will keep it sealed, and I shall not ask twice."
  * Mstislav: "He writes this? To me? Tverdislav, close the door. No, no, friends, not for you! Very well, here is my reply. Keep it sealed, and then we eat."

## Plan

* `content/talk/medvegalis/skirmantas.txt`: the header, "The duke" ("Here he is a neighbour", "neither of them knelt"). Still proud, but a vassal: he holds the hill from the duke.
* `npcs.tsv`, `skirmantas`: "He calls the duke of Kernavė his equal".
* `quests.tsv`, `dukes_errand`: "three lords, my neighbours and not my men"; `letter_medvegalis`: why a vassal gets a sealed letter and may ask for a favour first.
* `content/talk/kernave/vytenis.txt`, "The answers": "three such neighbours".
* `content/talk/belozersk/mstislav.txt`, "Duke Vytenis": "He is no lord of mine and I am none of his". That may stay true as far as the party knows: the offer was in the
  letter, and nobody tells the party. He is pleased by it and has not said yes or no in their hearing.
* `quests.tsv`, the done texts of `letter_medvegalis` ("I count the crosses on his road"), `letter_ritterburg` ("it says about as much"), `letter_belozersk` ("friendship on the first page and
  prices on the other three") and `dukes_errand`: by the rule above.
* The texts after it that tell the answers or are too cool: `vytenis.txt`, "The answers" ("Nobody promised me anything"): the duke is content and says that the rest is between lords; the
  greetings of the three once the letter is done ("Did he like the prices?"): warmer than before.
* Look for more: `grep -rlE 'duke|Vytenis' content/talk content/texts`. Konrad stays the duke's peer.
* No rule changes. Docs: game-lore.md and the glossary have it already.

## Play-test

* `tests/play/lords-vassals-text.txt` (Skirmantas), `.commander` (Konrad), `.boyar` (Mstislav): letter and gift in the packs, hand them over: each is pleased, and you would like to know why. Nobody tells you.
* `.duke`: the three answers in the packs: he smiles and does not tell either. Then "The answers".
* Skirmantas' "The duke": a vassal, and still proud?
