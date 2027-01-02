# Lore audit: the duke's peace, his vassals, Ancient magic

Status: draft 2027-01-02, size M, prio high, needs nothing first.

## Idea

The user, 2027-01-02: the lore has changed in several places, and the game's texts, the docs and the drafts must tell the same story again. What changed:

* **The duke's peace** (the user, 2027-01-02; [game-lore.md](../game-lore.md#the-dukes-peace)): the duke is the glue that holds three peoples together, Balts, Order and Slavs. With him gone
  nobody mediates, the tensions go up and each side grows suspicious of the others. That is also why the path choice comes. The Slavs are the least important, so they are no choice.
* **The lords** (the user, 2027-01-02): Skirmantas is the duke's direct vassal, Mstislav is offered to come under his wing. The texts to fix: plan
  [lords-vassals-text](quests.lords-vassals-text.feature.draft.opus.md), done together with this one.
* **Ancient magic** (the user, 2026-12-29): MM's Dark is the old gods' "ancient elemental magic", against the devils and their worshippers; no undead, a price in blood. The ids stay `dark`.

## Goal (the user, 2027-01-02)

**No open draft may destroy the lore established now.** Every draft that diverges from it is updated, so whoever implements it later builds the right story. The game's own texts come second.

* [game-lore.md](../game-lore.md) wins over a draft. Where a draft has a decision of the user's that is newer than the lore, or the two cannot be told apart by date: ask.
* The draft itself is changed (its idea, rule, texts, play-test), not only given a note that it is out of date. Its size, needs and model tag are checked after it.
* A draft the lore makes pointless is not dropped by the agent: ask.

## Plan

1. **Read all of it**: [game-lore.md](../game-lore.md), `docs/design/`, the glossary, `content/talk/`, `content/texts/`, the texts in `content/tables/` (npcs, quests, skills, spells, awards, items), and **every open draft**
   (`docs/plan/*.draft.*.md`), those on hold too.
   Solved plans are history and stay.
2. **List every contradiction** in this plan: the place, what it says, what it should say. The drafts first. Clear: fix it, in the draft or the text. Not clear: ask the user.
3. **Fix the clear ones.** In the game words only, no rule and no id. Each person keeps their voice; a line that is wrong only after the duke left gets a `needs`, and belongs to plan
   [duke-leaves](events.duke-leaves.feature.draft.opus.md).
4. **Seed it early**: before he leaves, a few people on each side show that the peace is the duke's own. Gedgaudas says it already: "the duke's peace holds them back. I am not sure it will
   hold for ever."

Found so far:

* game-lore.md, The raids: the choice of ally comes from the raid alone. Now the raid is the push, and the distrust is why it must be one side and not both.
* Plan [path-envoys](events.path-envoys.feature.draft.opus.md): the envoys speak of an ally against the raiders; they should speak of each other too.
* Plan [duke-leaves](events.duke-leaves.feature.draft.opus.md): everyone guesses where he is; nobody yet blames another side.
* `skills.tsv`: Ancient magic is named right, Light is "the orders' Light", its real name still open.

## Decided (the user, 2027-01-02)

The four questions this lore raised are answered in [game-lore.md](../game-lore.md#the-dukes-peace): Skirmantas claims the duke's name, Kernavė is neutral and weak, Konrad's treaties were with the
duke in person, Mstislav's offer lapses. And the suspicion goes both ways: the Order thinks the Balts killed the duke for his power, the Balts suspect the Order; neither has proof, the Slavs keep out.

For the texts (the agent's):

* **Before he leaves**, Konrad shows that he likes the duke, in his cold way: today he is only polite about him. The letter that pleases him (plan
  [lords-vassals-text](quests.lords-vassals-text.feature.draft.opus.md)) is the best place for it. Else his suspicion comes from nowhere.
* **The suspicion itself** is said only after the duke left: plan [duke-leaves](events.duke-leaves.feature.draft.opus.md).
* The rebels who want Skirmantas as duke (plan [promotion-leitis](quests.promotion-leitis.feature.draft.opus.md)) look to the Order like the motive it was missing.

## Order

This plan and [lords-vassals-text](quests.lords-vassals-text.feature.draft.opus.md) first, in one go; then the main line: duke-leaves, fort-raid, path-envoys. The three lords' replies in
lords-vassals-text are proposals: show them to the user with the play-test.

## Checks

* A table in this plan with every open draft: read, and in line, changed or asked. None left out.
* Nothing of the devil worshippers in the first region, and no word before he leaves that the duke will.
* `grep -rlE 'duke|Vytenis' content/talk content/texts`, each file read. `make check` (the talk files and tables parse, the plans' links).

## Play-test

* `tests/play/lore-audit.txt`: in Kernavė after the errand, the duke still there. Ask the three lords and a few people of each side about him: is it plain that he holds them together?
