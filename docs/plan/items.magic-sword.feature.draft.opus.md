# The magic sword against the Saturnians

Status: draft 2026-12-28, size L, needs [sword-cave](dungeon.sword-cave.feature.draft.opus.md) first. On hold: the late game; open questions to refine with the user once the raid and the oath are built.

## Idea

The user, 2026-12-28; lore: [game-lore.md](../game-lore.md#the-magic-sword). Towards the end of the game the party finds a broken magical sword, has
it restored in stages, and wields it against the Saturnians (the devils of Saturn). It is the most powerful sword in the game, made for their
main bosses. As a **weapon** it is optional: they can be defeated with others. As the **key** it is required: nothing else opens the cube for the party (the user,
2026-12-30), so its quest up to 2 elements is part of the main story.

## Decided (the user, 2026-12-28)

* The metal is **sky-iron**, forged by the lost people more than 600 years ago, for the same enemy (the user, 2026-12-29).
  They made it of a **devil's key**, with enchantments added (the user, 2026-12-30): that is why it opens what only devils can unlock.
* Found (the user, 2026-12-30; details to refine): only after the oath and with the fort 100 % complete (every plot built, none burnt; finishing the game requires it). The workers are done and look for worms in
  their free time; they find something and ask 500 gold to dig (and again for the second dig): a day or two frees the entrance of a swampy cave; a secret room of the lost people with texts
  the party can read, to everyone's surprise; the caves cleared, hired workers dig 2 or 3 days and bring up the sword, broken and rusted.
  The lost people hid it there because no one would look in such a place; there was no fort yet.
* The finding is a plan of its own: [sword-cave](dungeon.sword-cave.feature.draft.opus.md); this one begins with the broken sword in the packs.
* The stages: find the sword; bring it back; the master smith restores its metal: from then on it is a sword that
  can be wielded; enchanters of the elements add to its power, one by one (2026-12-29: it is upgraded in stages).
* It is a **key first**: it opens the **giant black cube** in the south-east land, the devils' palace and the place of the final quest (the user,
  2026-12-30; [game-lore.md](../game-lore.md#the-devil-worshippers)): it works as the key with 2 elements or more on it.
* Sword only, no choice of another weapon.
* Once it is reforged, every party member without the Sword skill learns it at level 1, normal rank, **even if their class does not allow it**.
  The master smith teaches them, taking his time, for the sword matters that much: "Even a kid can wield a sword when I'm done." (the user, 2026-12-30)

Its rank and power (the user, 2026-12-29; more lore than a worked-out plan yet):

* It is of a **special rank of its own**, not a relic (plan [relic-weapons](items.relic-weapons.feature.draft.opus.md)): none of the relics' rules, chances or prices
  hold for it.
* Once restored: **+50 attack bonus** (to the damage too, as every weapon's), against +20 to +30 of the relics.
* **+20 of each element** that an enchanter puts on it: fire, air, water, earth, and poison as the fifth. Each is a quest of its own
  enchanter, any 2 of them needed, the rest optional. **At least 2 for the key, at most 5.** Each is 20 flat damage of its type on every hit.

## Plan

* A quest row per stage, tied by `needs` ([design/quests.md](../design/quests.md), Stages): each pays its share of the experience, the smith's gives the sword, each enchanter's an element.
  Until the smith has restored it, it is a quest item that cannot be equipped, sold or thrown away.
* The skill: a new quest reward. A class with no Sword rank in `skills.tsv` holds it at normal and can raise its level, not its rank (the agent's).
  Someone who has the skill keeps level and rank. Dead members learn it too. Old saves load; the skill page shows it for every class.
* The weapon: an `items/melee.tsv` row, attack +50, and bonus damage against Saturnians only (the bosses included). Not an instant kill.
* The elements: 20 flat damage of the type on every hit, each cut by the monster's resistance to that type alone. The ones done are saved with
  the game, and the info box lists them. The restored sword is wielded without any (+50 alone); each can be added at any time after. With all five that is +50 and 100 a hit: the last bosses' health is set with 0, 2 and 5 in mind.
* The locked way: a door that asks for the sword with 2 elements or more in the party's packs or hands; else a line says what is missing.
* Balance the bosses for a party that carries the sword as the key but fights with other weapons.
* Tests: each stage; the skill for a class without it, and unchanged for one with it; the door without the sword, with 0, 1 and 2 elements; each element's damage and resistance; the bonus against a
  Saturnian and not against others; an old save. Docs: design.md (Quests, Items, Party), game-lore.md, glossary.md.

## Proposals (the agent's, not confirmed)

* The smith by path: Pagan, the nykštukai's sky-iron smith (plan [nykstukai-city](map.nykstukai-city.feature.draft.opus.md)); Christian, the Order's
  armourer with what was taken from the nykštukai, who are exterminated there.
* The magicians are the master teachers the party knows (Tarvydas, Visvaldas; Ludger, Ambrosius, Savva), one for each element, and a herb woman or an alchemist for the poison. Their stage is about
  people, to persuade or to pay, not four dungeons: "The four proofs" is that already.
* The refused side's magicians help too, at a price: both sides against Saturn once, without uniting.
* Early hints: the broken blade on a rune stone or in an old song, in the first regions.
* Nobody hunts for it: the worshippers never knew of it and the devils do not expect it (the user, 2026-12-30). The bosses in the cube could show their surprise.
* It is whole before the last stretch, with 2 or 3 of the main bosses still to come.

## Open questions (to refine with the user)

* The proposals above, the sword's name, its dice, whether it is one-handed or two-handed.
* The south-east land, the Saturnians and the cube: plans [south-east-land](map.south-east-land.feature.draft.opus.md), [saturnians](enemies.saturnians.feature.draft.opus.md),
  [black-cube](dungeon.black-cube.feature.draft.opus.md).

## Play-test

* Two scripts: a party with the broken sword before the smith (reforge it: a Sorcerer has Sword 1), and one at the cube's door with a sword of one element and an enchanter's quest about to end.
