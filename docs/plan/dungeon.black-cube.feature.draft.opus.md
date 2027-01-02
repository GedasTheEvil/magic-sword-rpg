# The giant black cube: the great one, the final quest

Status: draft 2026-12-30, size L, needs [saturn-gate](dungeon.saturn-gate.feature.draft.opus.md), [magic-sword](items.magic-sword.feature.draft.opus.md) first. On hold: the late game; open questions to refine with the user once the raid and the oath are built.

## Idea

The user, 2026-12-30; lore: [game-lore.md](../game-lore.md#the-devil-worshippers). The worshippers build a giant black cube for the devils, a palace and seat of power. In it stands the final quest: the great one.

## Decided (the user)

* Only devils can unlock it. The magic sword can too, for the lost people made it of a **devil's key**: with 2 elements or more on it
  (plan [magic-sword](items.magic-sword.feature.draft.opus.md)). Nothing else opens it for the party. As a weapon the sword is optional.
* The old base and the gate are destroyed first (plan [saturn-gate](dungeon.saturn-gate.feature.draft.opus.md)).
* The great one is super powerful, though still recovering. He is of no high rank on Saturn; his worshippers think he is a god and do not know it.
* The devils do not expect the sword.
* The great one speaks **once**, in the Olden tongue, words bent out of the hum (2026-12-30).
* The great one's fall does not break the cycle: they come again in 300 years.

## Plan (the agent's, open to change)

* **Outside**: the cube on the plain of the region (plan [south-east-land](map.south-east-land.feature.draft.opus.md)), 60 m a side, one corner unfinished, scaffolds and dead cranes at it. The door has no
  handle and no keyhole, only a slot as wide as a blade. Without the sword, or with 0 or 1 element on it, a line says what is missing.
* **Inside** `content/maps/dungeons/black-cube/`: square halls, every line straight, black stone and sky-iron, little light. Three storeys: worshippers, then devils, then the great one alone. A
  few movers and doors that shut behind, never a dead end: the way out stays open.
* **The black cubes** small ones on stands, as those of Vilkakalnis: they show the places of their other mines. The world is larger than what the party saw.
* **The great one**: two stages. First on his seat, still recovering, he draws on his last worshippers, who give themselves gladly; stopped or not, then he stands up. When the sword is
  drawn he knows it: the only time a devil is afraid.
* His mouth is not made for human speech (plan [saturnians](enemies.saturnians.feature.draft.opus.md)): what he says is a hum bent into words, and sounds terribly wrong.
* He has the Olden tongue from the lost people's side of the war (the agent's). What he says shows his rank: he fears those at home more than the party.
* **Balance** by `tools/fight_sim.py`: level 60 to 70, won with other weapons than the sword too; the sword with 0, 2 and 5 elements in mind. A lost fight: the usual, back to the last rest.
* The end: plan [endings](events.endings.feature.draft.opus.md).
* Tests: the door with 0, 1, 2 elements and without the sword; the stages; the save inside. Docs: design.md (Places, Monsters, Quests), game-lore.md, glossary.md.

## Open questions (to refine with the user)

* What becomes of the cube after him: it stays, empty and shut, or falls?

## Play-test

* Two scripts: before the door with the sword of two elements, and before the great one. Is he won at the second or third try, once with the sword in hand and once with axes and magic?
