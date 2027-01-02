# Lore audit: the duke's peace, his vassals, Ancient magic

Status: draft 2027-01-02, size M, prio high, needs nothing first.

## Idea

The user, 2027-01-02: the lore has changed in several places, and the game's texts, the docs and the drafts must tell the same story again. What changed:

* **The duke's peace** (the user, 2027-01-02; [game-lore.md](../game-lore.md#the-dukes-peace)): the duke is the glue that holds three peoples together, Balts, Order and Slavs. With him gone
  nobody mediates, the tensions go up and each side grows suspicious of the others. That is also why the path choice comes. The Slavs are the least important, so they are no choice.
* **The lords** (the user, 2027-01-02): Skirmantas is the duke's direct vassal, Mstislav is offered to come under his wing. The texts to fix: plan
  [lords-vassals-text](quests.lords-vassals-text.feature.draft.opus.md), done together with this one.
* **Ancient magic** (the user, 2026-12-29): MM's Dark is the old gods' "ancient elemental magic", against the devils and their worshippers; no undead, a price in blood. The ids stay `dark`.

## Plan

1. **Read all of it**: [game-lore.md](../game-lore.md), `docs/design/`, the glossary, `content/talk/`, `content/texts/`, the texts in `content/tables/` (npcs, quests, skills, spells, awards, items), the open drafts.
   Solved plans are history and stay.
2. **List every contradiction** in this plan: the place, what it says, what it should say. Three kinds: clear (fix it), a question (ask the user), a draft to change.
3. **Fix the clear ones.** Words only, no rule and no id. Each person keeps their voice; a line that is wrong only after the duke left gets a `needs`, and belongs to plan
   [duke-leaves](events.duke-leaves.feature.draft.opus.md).
4. **Seed it early**: before he leaves, a few people on each side show that the peace is the duke's own. Gedgaudas says it already: "the duke's peace holds them back. I am not sure it will
   hold for ever."

Found so far:

* game-lore.md, The raids: the choice of ally comes from the raid alone. Now the raid is the push, and the distrust is why it must be one side and not both.
* game-lore.md: "the city stays neutral ground on both paths", a proposal. Does it hold with the bajoras as the duke's vassal?
* Plan [path-envoys](events.path-envoys.feature.draft.opus.md): the envoys speak of an ally against the raiders; they should speak of each other too.
* Plan [duke-leaves](events.duke-leaves.feature.draft.opus.md): everyone guesses where he is; nobody yet blames another side.
* `skills.tsv`: Ancient magic is named right, Light is "the orders' Light", its real name still open.

## Open questions (to refine with the user)

* **The Pagan oath is sworn to the duke's own vassal.** Is a Pagan party then the duke's side, and the Christian one against it? Or does Skirmantas, with the duke gone, act for himself? The
  agent's pick: he says he acts in the duke's name, and nobody can check it. It fits the rebels of plan [promotion-leitis](quests.promotion-leitis.feature.draft.opus.md).
* **Kernavė** under Daugirdas: still neutral? The agent's pick: yes, and it grows weaker for it, for he may not decide in the duke's name.
* **The Order's commander** is the duke's peer, no vassal: what bound him to the peace? The agent's pick: a treaty with Vytenis in person, which ends with him.
* **Mstislav** and the offer: with the duke gone, does it lapse? The agent's pick: yes, and he is relieved and afraid at once.

## Checks

* Nothing of the devil worshippers in the first region, and no word before he leaves that the duke will.
* `grep -rlE 'duke|Vytenis' content/talk content/texts`, each file read. `make check` (the talk files and tables parse, the plans' links).

## Play-test

* `tests/play/lore-audit.txt`: in Kernavė after the errand, the duke still there. Ask the three lords and a few people of each side about him: is it plain that he holds them together?
