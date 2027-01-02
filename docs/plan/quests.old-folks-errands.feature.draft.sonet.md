# Two small errands: fish for the widow, linden tea for the old man

Status: draft 2027-01-02, size S, needs nothing first.

## Idea

The user, 2027-01-02, picked these two from the agent's ideas: small, optional quests that change nothing of the story. Ritterburg and Belozersk have almost none of that kind.
Both are quests.tsv rows on people who walk there already. The numbers and texts are the agent's, open to change.

## Fish for the widow

* **Who**: Walburga (`walburga`), the old widow in Ritterburg's street, who speaks only Germanic. Her husband lies under the third linden (her topic `husband`).
* **The quest** `widow_fish`: `bring dried_fish 3`. Her husband dried fish by the stove every autumn, and nobody in this town sells any. Gaudrimas in Laumkiemis and Nezhdana in Belozersk do,
  25 gold each at the base price (the idea said smoked fish, but Laumkiemis alone sells that).
* **The reward**: 500 experience each and her husband's ring, `ring_band+of_oak=3` (a copper ring, Endurance +3); no gold, she has none. `germanic:+1`.
* **Code**: the `item` cell of quests.tsv takes an items row's id alone; let it read what `parseItem` reads (`src/rules/item.h`), known (identified) as handed over. The checker, the tile's
  reward text and the handing over use it. Plan [foot-hamlets](map.foot-hamlets.feature.draft.opus.md) adds `random ...` to the same cell: whichever comes second keeps the first.
* **After it**: a topic `ring` (`needs quest:widow_fish:done`), two lines on him: he would have wanted it on a hand that does something.

## Linden tea

* **Who**: Nekras (`nekras`), the old man on Belozersk's south street, who speaks only Slavic.
* **The quest** `linden_tea`: `bring linden_blossom 5`, for a cough that keeps him, and so the whole street, awake. In Laumkiemis under the village's lindens and at Žieda's; also at
  Rimtautas' in Medvėgalis. His text says that the Balts' villages have lindens, no name of a shop.
* **The reward**: 40 gold, 300 experience each. `slavic:+1`. The blossoms cost about 15 gold, or the walk under the trees.
* **After it**: a topic `tea`: he sleeps now, and the neighbours miss his stories. Or say they do.

## Both

* An awards.tsv row each (`quest_widow_fish`, `quest_linden_tea`), offer, waiting, done and log texts, in the two people's own voice (`content/talk/ritterburg/walburga.txt`,
  `content/talk/belozersk/nekras.txt`). Open from the first day; the log names the town.
* Unit tests: the two rows load, the ring comes with its enchantment and is known, a cell with an unknown enchantment is an error; rows with a plain id work as before.
* Docs: design/quests.md, glossary.md if a term is new.

## Play-test

* `tests/play/old-folks-errands.txt`, before Walburga, the party speaks Germanic and has 3 dried fish: give them. The ring in the pack has Endurance +3. Is she worth the fish?
* `tests/play/old-folks-errands.tea.txt`, before Nekras, the party speaks Slavic and has 5 linden blossoms: 40 gold, and his new topic.
