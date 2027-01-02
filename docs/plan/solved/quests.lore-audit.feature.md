# Lore audit: the duke's peace, his vassals, Ancient magic

Status: solved 2027-01-02 (play-tested by the user). Was: implemented 2027-01-02, waiting for the user's play-test. Was: draft 2027-01-02, size M, prio high, needs nothing first.

## Idea

The user, 2027-01-02: the lore has changed in several places, and the game's texts, the docs and the drafts must tell the same story again. What changed:

* **The duke's peace** (the user, 2027-01-02; [game-lore.md](../../game-lore.md#the-dukes-peace)): the duke is the glue that holds three peoples together, Balts, Order and Slavs. With him gone
  nobody mediates, the tensions go up and each side grows suspicious of the others. That is also why the path choice comes. The Slavs are the least important, so they are no choice.
* **The lords** (the user, 2027-01-02): Skirmantas is the duke's direct vassal, Mstislav is offered to come under his wing. The texts to fix: plan
  [lords-vassals-text](quests.lords-vassals-text.feature.md), done together with this one.
* **Ancient magic** (the user, 2026-12-29): MM's Dark is the old gods' "ancient elemental magic", against the devils and their worshippers; no undead, a price in blood. The ids stay `dark`.

## Goal (the user, 2027-01-02)

**No open draft may destroy the lore established now.** Every draft that diverges from it is updated, so whoever implements it later builds the right story. The game's own texts come second.

* [game-lore.md](../../game-lore.md) wins over a draft. Where a draft has a decision of the user's that is newer than the lore, or the two cannot be told apart by date: ask.
* The draft itself is changed (its idea, rule, texts, play-test), not only given a note that it is out of date. Its size, needs and model tag are checked after it.
* A draft the lore makes pointless is not dropped by the agent: ask.

## Plan

1. **Read all of it**: [game-lore.md](../../game-lore.md), `docs/design/`, the glossary, `content/talk/`, `content/texts/`, the texts in `content/tables/` (npcs, quests, skills, spells, awards, items), and **every open draft**
   (`docs/plan/*.draft.*.md`), those on hold too.
   Solved plans are history and stay.
2. **List every contradiction** in this plan: the place, what it says, what it should say. The drafts first. Clear: fix it, in the draft or the text. Not clear: ask the user.
3. **Fix the clear ones.** In the game words only, no rule and no id. Each person keeps their voice; a line that is wrong only after the duke left gets a `needs`, and belongs to plan
   [duke-leaves](../events.duke-leaves.feature.draft.opus.md).
4. **Seed it early**: before he leaves, a few people on each side show that the peace is the duke's own. Gedgaudas says it already: "the duke's peace holds them back. I am not sure it will
   hold for ever."

Found so far:

* game-lore.md, The raids: the choice of ally comes from the raid alone. Now the raid is the push, and the distrust is why it must be one side and not both.
* Plan [path-envoys](../events.path-envoys.feature.draft.opus.md): the envoys speak of an ally against the raiders; they should speak of each other too.
* Plan [duke-leaves](../events.duke-leaves.feature.draft.opus.md): everyone guesses where he is; nobody yet blames another side.
* `skills.tsv`: Ancient magic is named right, Light is "the orders' Light", its real name still open.

## Decided (the user, 2027-01-02)

The four questions this lore raised are answered in [game-lore.md](../../game-lore.md#the-dukes-peace): Skirmantas claims the duke's name, Kernavė is neutral and weak, Konrad's treaties were with the
duke in person, Mstislav's offer lapses. And the suspicion goes both ways: the Order thinks the Balts killed the duke for his power, the Balts suspect the Order; neither has proof, the Slavs keep out.

For the texts (the agent's):

* **Before he leaves**, Konrad shows that he likes the duke, in his cold way: today he is only polite about him. The letter that pleases him (plan
  [lords-vassals-text](quests.lords-vassals-text.feature.md)) is the best place for it. Else his suspicion comes from nowhere.
* **The suspicion itself** is said only after the duke left: plan [duke-leaves](../events.duke-leaves.feature.draft.opus.md).
* The rebels who want Skirmantas as duke (plan [promotion-leitis](../quests.promotion-leitis.feature.draft.opus.md)) look to the Order like the motive it was missing.

## Order

This plan and [lords-vassals-text](quests.lords-vassals-text.feature.md) first, in one go; then the main line: duke-leaves, fort-raid, path-envoys. The three lords' replies in
lords-vassals-text are proposals: show them to the user with the play-test.

## Checks

* A table in this plan with every open draft: read, and in line, changed or asked. None left out.
* Nothing of the devil worshippers in the first region, and no word before he leaves that the duke will.
* `grep -rlE 'duke|Vytenis' content/talk content/texts`, each file read. `make check` (the talk files and tables parse, the plans' links).

## Done: every open draft (2027-01-02, 61 drafts)

None was pointless, none needed the user's answer before the change. Sizes, needs and model tags stay.

| Draft | Result |
|---|---|
| enchantment-prices | in line: nothing of the lore in it |
| level-curve | in line: nothing of the lore in it |
| air-proving-grounds | in line: Perkūnas' hill, the Order's lost garrison |
| black-cube | in line: the great one, the cube, the key |
| den-of-thieves | in line: the ledger's name too many is an open thread of the lore |
| earth-proving-grounds | in line: Medvėgalis, the old keepers |
| fern-cave | in line: worshippers only after the raid, none in Pagirys, they talk to nobody |
| robber-knight | in line: Konrad's shame |
| saturn-gate | in line: the quest from the lord sworn to |
| saturn-mine | in line: no trace of the duke |
| sword-cave | in line: its open points are the lore's own |
| water-proving-grounds | in line |
| river-pirates | in line |
| saturnians | changed: no resistance to dark, Ancient magic is their bane |
| duke-leaves | changed: who suspects whom and in which words, the lines that turn wrong, Daugirdas no longer signs with the duke's name, play-test |
| endings | in line: Daugirdas "until the duke returns" |
| fort-raid | changed: nobody comes to help, and why the ally is one side |
| path-envoys | changed: the envoys and lords speak of each other; Skirmantas in the duke's name, Konrad's treaties ended; the deed; play-test |
| alchemy-bottle-looks | in line: nothing of the lore in it |
| alchemy-dilution | in line: nothing of the lore in it |
| alchemy-grandmaster | in line: nothing of the lore in it |
| amulet-types | in line: the silver moon is the ordinary one |
| bow-types | in line: "Foreign" is no clue, as decided |
| crossbow-types | in line: nothing of the lore in it |
| magic-sword | in line: both sides help once, without uniting |
| map-items | in line: nothing of the lore in it |
| relic-christian | in line |
| relic-weapons | in line: Kalvelis is new, the draft adds him to the lore |
| ring-types | in line: nothing of the lore in it |
| shield-types | in line: nothing of the lore in it |
| duke-stone-castle | changed: two talk lines that would mock a brick castle; the empty seat if he has left |
| fort-temple | in line: Almantas, the archbishop |
| far-sight-dot-colours | in line: nothing of the lore in it |
| magic-grandmaster | in line: the path's schools |
| magic-light-dark | changed: Ancient magic is the decided name; one column `kind`; the worshippers' priest resists dark today |
| rune-stones-master | in line: nothing of the lore in it |
| rune-stones-self-expert | in line: nothing of the lore in it |
| nykstukai-city | in line: Skirmantas' peace, the Order's extermination |
| south-east-land | in line: the Slavs neutral between the faiths, not against the worshippers |
| third-promotions | in line: the givers' sides |
| travel-training-heal | in line: nothing of the lore in it |
| armor-hides-left-hand | in line: nothing of the lore in it |
| draw-distance | in line: nothing of the lore in it |
| far-lod | in line: nothing of the lore in it |
| shadow-distance | in line: nothing of the lore in it |
| lords-vassals-text | done together with this one |
| lore-audit | this plan |
| promotion-girinis | in line |
| promotion-leitis | changed: the seal is no trace of the duke (stolen from the castle), Skirmantas' claim, the Order's motive |
| promotion-master-alchemist | changed: why the Balts are blamed; the wine fits Kunigunde's talk (the mules were found loaded) |
| promotion-paladin | in line: not Konrad; the merchant from the south |
| promotion-sorcerer | in line: the pagans pay with their own blood, willingly |
| promotion-ziniuonis | in line: the fern flower |
| quest-old-text | changed: four texts that the sealed letters, the duke's absence or the temple would make wrong |
| sacred-forest-hunt | in line: the ban and its price |
| sorcerer-proofs | in line |
| fort-masters-path | in line: the Leitis who left Kernavė |
| fort-masters | in line |
| rank-teachers-at-home | changed: the teaching Leitis is one who stays |
| minimap-zoom | in line: nothing of the lore in it |
| party-notes | in line: nothing of the lore in it |

## Done: the texts

Read: every talk file and quest text, `quests.tsv`, `npcs.tsv`, `awards.tsv`, `turns.tsv`, `factions.tsv`, game-lore.md. Searched by word, not read whole: `docs/design/`, the glossary, `skills.tsv`, `spells.tsv`, the items.

| Place | Said | Says now |
|---|---|---|
| Skirmantas: "The duke", his greeting, `npcs.tsv` | the duke's equal and neighbour | his vassal, proud; the Order keeps off because of the duke |
| Konrad: "The duke", his greeting | polite only | he takes his word without a seal; the settlement is between the two of them |
| Mstislav: "Duke Vytenis", his greeting | a neighbour who buys wax | and the one who sits down between Latins and Balts |
| Vytenis: "The answers", `dukes_errand` | what each answered; three neighbours | nobody tells; one vassal, one of the Order, one his own lord |
| `letter_*`, done | what the letters say, coolly | pleased, sealed |
| Milena, Ludger, Rimtautas, Zavid (the early seed) | nothing of the peace | it is the duke's own work, each from their side |
| The Leitis' line | four peoples, four tongues | three |
| game-lore.md (The raids, Vilkakalnis 6, The main story), design/party.md, design/quests.md | the ally because of the raid alone | the raid is the push, the distrust is why one side |

Left as it is: "the orders' Light" in `skills.tsv` (Light's real name is open).

## Play-test

* `tests/play/lore-audit.txt`: Kernavė after the errand, the duke still there: him ("The answers", "The peoples"), then Milena in the Slavic lane ("The districts").
* `.medvegalis`: Skirmantas ("The duke"), Rimtautas ("Kernavė"). `.ritterburg`: Konrad ("The duke"), Ludger ("Letters"). `.belozersk`: Mstislav ("Duke Vytenis"), Zavid ("The road west").
* Is it plain that he holds them together, and that nobody thinks he could go?
