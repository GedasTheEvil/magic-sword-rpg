# The magic sword against the Saturnians

Status: draft 2026-12-28, size L, needs nothing first. On hold: the late game (the south-east land, the Saturnians) is not drafted yet; open questions to refine with the user.

## Idea

The user, 2026-12-28; lore: [game-lore.md](../game-lore.md#the-magic-sword). Towards the end of the game the party finds a broken magical sword, has
it restored in stages, and wields it against the Saturnians (the devils of Saturn). It is the most powerful sword in the game, made for their
main bosses. They can be defeated without it: the sword makes it better, it is never required for them.

## Decided (the user, 2026-12-28)

* The metal is **sky-iron**, forged by the lost people.
* The stages: find the sword; bring it back; the master smith restores its metal; magicians of the elements restore its power; only then is it an
  item that can be used.
* It is a **key first**: a dungeon in the south-east land opens only to the power of the sword.
* Sword only, no choice of another weapon.
* Once it is reforged, every party member without the Sword skill learns it at level 1, normal rank, **even if their class does not allow it**.

Its rank and power (the user, 2026-12-29; more lore than a worked-out plan yet):

* It is of a **special rank of its own**, not a relic (plan [relic-weapons](relic-weapons.feature.draft.opus.md)): none of the relics' rules, chances or prices
  hold for it.
* Once restored: **+50 attack bonus** (to the damage too, as every weapon's), against +20 to +30 of the relics.
* **+20 of each element** that an enchanter puts on it: fire, air, water, earth, and poison as the fifth. Each is an optional quest of its own
  enchanter. **At least 2, at most 5.**

## Plan

* A quest row per stage, tied by `needs` ([design/quests.md](../design/quests.md), Stages): each pays its share of the experience, the last gives the sword.
  Until then it is a quest item that cannot be equipped, sold or thrown away.
* The skill: a new quest reward. A class with no Sword rank in `skills.tsv` holds it at normal and can raise its level, not its rank (the agent's).
  Someone who has the skill keeps level and rank. Dead members learn it too. Old saves load; the skill page shows it for every class.
* The weapon: an `items/melee.tsv` row, attack +50, and bonus damage against Saturnians only (the bosses included). Not an instant kill.
* The elements (the agent's reading: 20 flat damage of the type on every hit, each cut by the monster's resistance to that type alone): the ones
  done are saved with the game, and the info box lists them. The sword cannot be wielded before two are on it; the other three can be added
  later, also after it is in use. With all five that is +50 and 100 a hit: the last bosses' health is set with 2 and with 5 in mind.
* The locked way: a door that asks for the finished sword in the party's packs or hands; without it a line says what is missing.
* Balance the bosses for a party without the sword.
* Tests: each stage; the skill for a class without it, and unchanged for one with it; the door with and without the sword; the bonus against a
  Saturnian and not against others; an old save. Docs: design.md (Quests, Items, Party), game-lore.md, glossary.md.

## Proposals (the agent's, not confirmed)

* The smith by path: Pagan, the nykštukai's sky-iron smith (plan [nykstukai-city](nykstukai-city.feature.draft.opus.md)); Christian, the Order's
  armourer with what was taken from the nykštukai, who are exterminated there.
* The magicians are the master teachers the party knows (Tarvydas, Visvaldas; Ludger, Ambrosius, Savva), one for each element, and a herb woman or an alchemist for the poison. Their stage is about
  people, to persuade or to pay, not four dungeons: "The four proofs" is that already.
* The refused side's magicians help too, at a price: both sides against Saturn once, without uniting.
* Early hints: the broken blade on a rune stone or in an old song, in the first regions.
* The great one's servants hunt for it: the way back is a fight.
* It is whole before the last stretch, with 2 or 3 of the main bosses still to come.

## Open questions (to refine with the user)

* Where the broken sword is found. The dungeon above needs the finished sword, so (the agent's reading) the sword is not in it.
* What lies in that dungeon. If the main story goes through it, the sword is no longer optional; the agent's proposal: a side dungeon.
* The proposals above, the sword's name, its dice, whether it is one-handed or two-handed.
* Not built or drafted yet: the south-east land, the Saturnians and their bosses.

## Play-test

* Two scripts: a party with the broken sword before the smith (reforge it: a Sorcerer has Sword 1), and one with the finished sword at the dungeon's door.
