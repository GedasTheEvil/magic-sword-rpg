# The workers' cave: what the lost people hid under Vilkakalnis

Status: draft 2026-12-30, size L, needs [path-envoys](events.path-envoys.feature.draft.opus.md) first. On hold: the late game; open questions to refine with the user once the raid and the oath are built.

## Idea

The user, 2026-12-30; lore: [game-lore.md](../game-lore.md#the-magic-sword), [the lost people](../game-lore.md#the-lost-people). The fort's workers look for worms and find a cave.
In it the party reads of the lost people and wins the broken sword. This plan ends with the broken sword in the packs; what is made of it is plan
[magic-sword](items.magic-sword.feature.draft.opus.md).

## Decided (the user)

* Only **after the oath** and with the fort **100 % complete**: every plot built, none burnt. Finishing the game requires it.
* The start is small: the workers are done, look for worms in their free time and find something. They ask **500 gold** to dig; a day or two frees the entrance.
* A **swampy cave**, a secret room with texts of the lost people. To everyone's surprise the party can read them.
* The sword is not in the room: the texts tell of a treasure and the area where it lies. Once the caves are cleared to the end, workers dig there for 2 to 3 days (500 gold
  again) and show what they found: the sword, broken in the last battle 300 years ago and rusted by the dirt.
* The lost people hid it here because no one would look in such a place; there was no fort then. The devils and their worshippers know nothing of it.

## Plan (the agent's, open to change)

* **100 %** is a new quest goal: the seven free plots, `dwelling` and `church` of `vilkakalnis` all `built` (`src/world/map_stages.h`). Masters are not asked for. A plot pulled
  down before the quest is taken closes the offer again; once taken, nothing takes it back.
* **The stages** (rows tied by `needs`, [design/quests.md](../design/quests.md), Stages), the giver the engineers' Burkhard:
  1. "Worms": 500 gold; the entrance stands open 2 days later, when the party arrives or lets time pass (as a plot's building).
  2. "What the workers found": the secret room found, its texts read.
  3. "Clear to the end": every enemy of the cave dead; then 500 gold for the second dig.
  4. "The treasure": 3 days later Burkhard hands over the broken sword, a quest item.
* **The place**: wet ground by the Vilkupis below the hill. The region has a stream and no swamp: a small one is made with `tools/map/terrain.py` and decor, off every plot. A
  spoil heap and planks before the dig, a cave mouth after it (`from QUEST`).
* **The dungeon** `content/maps/dungeons/sword-cave/`: peat and roots first, then dressed stone of a people nobody knows. Flooded passages, a secret door to the room of texts (found
  by Perception, or by a plain sign for a party without it: never shut).
* **Its dwellers**: the bog's dead of a stronger tier, vermin. No devils, no worshippers. For a party of about level 35 to 40.
* **The texts** (`content/texts/quest/`), 4 or 5 short ones, readable by every member without letters or rune lore: the enemy from the ringed star, each time in another part of the
  world; three hundred years between; the key that was made a blade; few children in the good years; where the thing lies.
* The members say their surprise once. Nobody explains it.
* Tests: not offered before the oath, nor with one plot empty or burnt; each stage; the days; an old save. Docs: design.md (Places, Quests), game-lore.md, glossary.md.

## Open questions (to refine with the user)

* Why they can read it. The agent's: it is the Olden tongue in its own old signs, never seen written before.
* Why the lost people left texts beside a hidden thing. The agent's: hidden from the devils, not from their own.

## Play-test

* Two scripts: the finished fort after the oath, Burkhard waiting; and the cave's mouth with the stage before done. Does it begin like nothing important? Is it plain
  where to dig?
