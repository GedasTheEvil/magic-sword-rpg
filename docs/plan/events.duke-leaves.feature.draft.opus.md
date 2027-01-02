# The duke leaves: Daugirdas rules until he returns

Status: draft 2026-12-30, size M, needs [fort-buildings](solved/fort-buildings.feature.md), [lore-audit](solved/quests.lore-audit.feature.md) first.

## Idea

The user, 2026-12-30; lore: [game-lore.md](../game-lore.md#the-invitation). Duke Vytenis goes abroad to investigate something in secret and never comes back. So he sends no help when the
raid comes (plan [fort-raid](events.fort-raid.feature.draft.opus.md)).

## Decided (the user)

* He leaves **between the basic fort and the raid**.
* His steward **Daugirdas** rules Kernavė "until the duke returns".
* **Nobody knows** what became of him, and the party **never** finds a trace: not in the south-east, not in the endings.
* **The tensions go up** (2027-01-02): he was the glue between Balts, Order and Slavs; nobody mediates now, each side suspects the others: Konrad, who liked him, that the Balts killed him for his power; the Balts
  that the Order had a hand in it; no proof on either side. The Slavs keep out of it ([game-lore.md](../game-lore.md#the-dukes-peace)).
* **The Leitis split**: some go with a Pagan party, some stay and guard the city.

## Plan (the agent's, open to change)

* **When**: the basic fort is done (`fort_dwelling` and `fort_tavern`); from the party's next arrival in Kernavė on he is gone. No scene, no message. None of his quests can be open by then: the
  deed, which the fort needs, is his last one.
* **A last talk before it**, a topic of his, shown when the party has the mine's clues: he turns the small black cube in his hand, asks where the cloth came from, and speaks of the weather. The only
  sign, plain only afterwards.
* **The hall**: his chair stands empty, Daugirdas receives alone (his `admit` lines too). An npcs.tsv way for a person to be gone from a quest on, beside `moves`. The hall's picture without him, if
  he is painted in it.
* **Daugirdas' new talk**: a greeting, "The duke" (he took two horses and one man, and did not say where; he always says where), "Until he returns" (he signs with his own
  name alone, and what needs the duke's has to wait: he may not decide in his name. The seal lies in the castle, and he does not use it).
  The bounties and the guild rolls stay his. After the raid: he has no men to send, for he may not send the duke's.
* **The others**: go through the talk files that name the duke (`grep -rlE 'duke|Vytenis' content/talk`), a line with `needs` only where the old one would be wrong: the gate guards, the Leitis,
  Mantrimas, Milena, Aldona, Skirmantas, Konrad, Mstislav. Each has a guess of their own, by their side's suspicion, none is right.
* **Who says what** ([game-lore.md](../game-lore.md#the-dukes-peace); the words the agent's):
  * **Konrad**: he liked the duke and says so now, more openly than he ever did while he was there. His treaties were with the man, not with the Balts; they end with him. He thinks that the Balts killed him
    for his power and hid it, and that he cannot prove it. Ludger and the men-at-arms say the same, each less carefully.
  * **Skirmantas**: he says that he acts in the duke's name; nobody can check it. He and his people think that the Order had a hand in it, and have no proof.
  * **Mstislav**: relieved and afraid at once. He says nothing of an offer, only that a letter of his will now get no answer. Nobody in Belozersk blames anyone aloud.
  * **Kernavė**: the districts still live side by side, but the quarrels that went up the hill to him stay down in the square. Milena has more work than she likes.
* **Lines that turn wrong the day he is gone** (found by plan [lore-audit](solved/quests.lore-audit.feature.md); each tells of his peace as a thing of today): Gedgaudas "The raiders", Milena "The districts",
  Ludger "Letters", Rimtautas "Kernavė", Zavid "The road west", Skirmantas "The duke", Konrad "The duke", Mstislav "Duke Vytenis", and the three lords' greetings after the letter; Daugirdas' greetings ("go in") and
  "The duke's letter", the Leitis' "where he puts me", the gate guards' "four gates, one duke", Saulius "The duke", Kęstas "The guard's order". A `needs` only adds: a greeting is replaced by the first that holds, a topic is not,
  so a topic (and a `line`) needs a way to fall away from a turn on.
* **Vilgaudas** stays, and moves into the hall: plan [promotion-leitis](quests.promotion-leitis.feature.draft.opus.md) needs him.
* **The Leitis after the oath**: on the Pagan path half of the castle's guards are gone (`until` on their walker lines) and serve at the fort's guardhouse (plan
  [fort-masters-path](skills.fort-masters-path.feature.draft.opus.md)); one of them says why: the oath was to the duke and to Perkūnas, and one of the two is still here. On the Christian path all stay.
  This part waits for the oath (plan [path-envoys](events.path-envoys.feature.draft.opus.md)); the rest can be built before.
* The duke's reputation stays a faction's of its own, Kernavė neutral on both paths.
* Tests: there before the basic fort, gone after it; every quest and `to` of his done by then; the guards by path; an old save past the point. Docs: design.md (People, Quests), game-lore.md.

## Play-test

* Two scripts: the basic fort done but not yet back in Kernavė, and the duke's hall afterwards. Do you miss him? Does nobody sound as if they knew?
* Then Konrad and Skirmantas: does each suspect the other's side, and is it plain that neither has proof?
