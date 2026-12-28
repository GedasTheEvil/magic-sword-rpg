# The four proofs' giver moves to the temple in Kernavė

Status: draft 2026-12-28, size S, needs nothing first.

## Idea

The user, 2026-12-28: the giver of the four proofs sits in Kernavė, in the temple of the old gods, as a second person
beside the žynys Skirgaudas: no healing, no donations, only the quest, and hints about every proof. So all five regions have a part:
Pagirys fire, Belozersk water, Ritterburg air, Medvėgalis earth, Kernavė the giver.

Tarvydas had the quest so far. He stays in his house by Medvėgalis with all he teaches (staff, the master's and
grandmaster's ranks); only the quest leaves him.

## Plan

* `npcs.tsv`: Girstautas, an old sorcerer who came through all four proving grounds when young and lives at the temple now
  (name and story the agent's choice), `building` `town_temple`, speaks Baltic and Olden, a portrait
  (`tools/blender/models/villagers.py`, `tools/portraits.py --npcs`).
* The temple's screen with two people, as the duke's hall has. Check that Heal and Donate still show as the building's
  tiles, and that Girstautas' own page does not offer them; if it does, that is to be fixed here (the user: he does neither).
* `quests.tsv`, `four_proofs`: `giver` girstautas; new `offer`, `waiting`, `done`, `log` and `part` words in his voice, no "Bring Tarvydas
  of Medvėgalis". The id, the goal and the rewards stay. `awards.tsv` `quest_four_proofs`: "to Medvėgalis" becomes "to Kernavė".
* `content/talk/kernave/girstautas.txt`: a greeting, a topic on the proofs, and one hint topic per proof: where the place is, what
  its element does there, which spell to bring and that Skaistė's charm house sells it. Fire now; water, air and
  earth each come with their own plan, never before (design.md, Quests: no promise of what the game cannot give yet).
* Tarvydas: his topic on the proofs now sends the party to the temple in Kernavė; the fire keepers' topic may stay.
* Old saves: quest state is kept by the quest's id, so a quest already taken, and a piece already paid, go on with Girstautas. A
  unit test with the fire piece paid.
* Move the uses of the old giver: `tests/scenarios/solved/promotion-quests-sorcerer.txt`, `promotion_quests_test.cpp`,
  docs/testing.md, design.md (Promotions; Kernavė's people), glossary, where-is-x.

## Play-test

* In Kernavė's temple by the oak: Skirgaudas and Girstautas, healing and donations not on Girstautas' page.
* Girstautas gives "The four proofs", tells of the fire keepers' halls, takes the Proof of fire and pays a quarter.
* Tarvydas by Medvėgalis has no quest any more and names the temple; he still teaches.
