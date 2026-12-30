# The Saturnians: the devils of the advance party

Status: draft 2026-12-30, size L, needs [saturn-signs](saturn-signs.feature.draft.opus.md) first. On hold: the late game; open questions to refine with the user once the raid and the oath are built.

## Idea

The late game's main foes; lore: [game-lore.md](../game-lore.md#the-devil-worshippers). The devils of Saturn, as monsters: none exists yet. Plan [saturn-signs](saturn-signs.feature.draft.opus.md) makes
their worshippers, who are people.

## Decided (the user)

* They are **few**: Saturn is short of resources and energy and cannot send legions.
* Sacrifices make those who are here **stronger**.
* Light magic is strong against them and the undead; Ancient magic does additional damage to them **and** to their worshippers; the magic sword is best against them.
* Their signs: the black cube, the dark crescent moon (dark red to black, never light), the shape of Saturn.
* **Looks** (2026-12-30): two hands on the right side, none on the left; horns like the crescent moon, turned so that it is symmetrical; one big foot and one small, both hooved;
  some have wings, not all, the great one for certain.
* **The face** (the user's own drawing over the agent's sketch, 2026-12-30: `docs/plan/references/saturn-devils.png`, local only, git-ignored): yellow eyes with an upright red
  slit, slanting black brows, a black moustache and a pointed black beard, the great one's fuller; ends of beard and moustache and some loose hair stand out at the sides (no ears). The mouth is five to seven
  upright dark red slits side by side, the longest in the middle, a diamond in all.
* The great one leads the advance party. He is recovering after the travel and still super powerful. He is plan [black-cube](black-cube.feature.draft.opus.md)'s.

## Plan (the agent's, open to change)

* **One family of three**, a skinned `.glb` with a texture a tier as the nykštukai's: a **watcher** (thin, tall, casts), a **warden** (heavy, guards doors), an **envoy** (the strongest,
  commands worshippers). Placeholder names.
* **Looks**, beyond what is decided: the two arms one above the other, the left shoulder smooth; the crescent's points up, dark red to black; dark skin; a limp from the uneven feet, so the
  walk needs clips and a skeleton of its own. The wings are a part of the model that a tier's texture leaves clear, as the nykštukai's gear.
* **The hum as a warning** (the agent's): heard through walls before the devil is seen, 25 m or more; the worshippers near them hum the same tones, badly.
* The worshippers' crescent is the shape of their gods' horns (the agent's reading): the horns and the sign have one drawing.
* The slits of the mouth open one after the other when it casts or strikes, a dull red light behind them; the beard is strands, not a shell, as all hair.
* Horns and hooves: the Church takes them for the devils of hell, which makes its mistake in the Christian ending easy to understand.
* **Few and hard**: never more than two in one fight before the cube, each a boss's fight for a party of level 20 and up. No packs.
* **Marks**: a column `kind` in monsters.tsv (`devil`, `worshipper`) in place of a `demon` column; Light, Ancient magic and the sword read it (plans
  [magic-light-dark](magic-light-dark.feature.draft.opus.md), [magic-sword](magic-sword.feature.draft.opus.md)). Whichever plan comes first builds it.
* **Fed by sacrifice**: a devil near an altar where captives still live has a bonus to health and damage; the captives freed or the altar broken, it is gone. The info box shows it.
* Resistances: poison, mind and dark cold high; fire and light low. Their voice (the user, 2026-12-30): a hum through the slits, several tones at once, no human speech; the
  worshippers take it for holy song. Calm, alarmed, striking and dying each a hum of its own.
* `tools/fight_sim.py` with parties of level 20 to 25, with the sword and without it as a weapon. Tests: `kind`, the bonus on and off. Docs: design.md (Monsters), glossary.md.

## Open questions (to refine with the user)

* Their looks in detail that the user has not spoken of: as in the picture (points of the crescent up, the big foot on the arms' side, bat wings, dark skin) unless they say otherwise; the heights,
  the agent's: 2.2 m, the great one 3.5 m. Show a first render before the model is finished.
* Do they talk to the party? The agent's: no, only the great one might, once.

## Play-test

* A test map with one of each and an altar. Are they frightening, and nothing you have seen in another game?
