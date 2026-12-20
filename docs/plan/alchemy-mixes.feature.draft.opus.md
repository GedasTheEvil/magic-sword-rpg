# Alchemy: more essences and the higher-rank mixes

Status: draft 2026-12-20, size M, needs [alchemy-base](alchemy-base.feature.draft.opus.md) first.

## Idea

The user, 2026-12-20: on top of plan alchemy-base. Its five basic colours (sky-blue the Essence of magic, rose the
Essence of health, yellow the Essence of poison, white, dark; a raw essence drunk restores only 3) come from a reagent in a bottle, no skill; an essence mixed with **white** protects or cures, with **dark**
harms or arms (yellow + white: Antidote; yellow + dark: Poison oil, plan
[weapon-oils](weapon-oils.feature.draft.opus.md)). The table `alchemy.tsv` (input1, input2, result, rank) says
every mix; a failed one explodes by the higher input's tier.

## Plan

* **More essences**, one per element the game has (fire, air, water, earth, body; the six resistances and
  `DamageType`), each from a reagent of a later region: with white its resistance (a timed effect), with dark its
  weapon oil (plan weapon-oils). Their colours: the three inks, the element in the name, or new colours (the user's
  choice).
* **Dark with the essences of health and magic** (their white mixes, the Healing and Mana potions, are plan
  alchemy-base's): rose + dark, sky-blue + dark: stronger or stranger potions (candidates: cure disease, a drain, the Potion of might), the rank each needs.
* **Grey** (the user, 2026-12-20): white + dark makes a grey potion, rank master (below: the explosion, plan
  alchemy-base). Grey is neither side: its mixes give effects other than white's or dark's, over time:
  * grey + sky-blue: a mana regeneration potion, mana back over time for a while;
  * grey + rose: a potion of regeneration, health back over time for a while;
  * grey + yellow and the later essences: to refine. The grey mixes' rank: master (the default; the user may
    change it). The amount per tick and the length from the potion's power; the timer of the timed effects below.
* **Master and grandmaster rows**: two essences, or a mix with a third input: longer, stronger, two effects; the
  rare ones at grandmaster (MM's permanent +1 to an attribute: yes or no).
* **A grandmaster remembers failures** (the user, 2026-12-20): a character with Alchemy at grandmaster keeps a
  list of the pairs that exploded in their hands since they reached grandmaster (failures before do not count).
  A pair on the list is refused, nothing lost: the message line says why ("Darius remembers: these two explode").
  An unknown pair still explodes the first time: found by trial and error. Per character, the brewer's own list
  (another character, or the same before grandmaster, explodes as before). Saved: a new tag, an empty list for old
  saves; unit tests: the first try explodes, the second is refused, a failure before grandmaster is not listed.
* **The path** (candidate): white mixes at master and up only for the Light path, dark ones for the Dark path
  (as the teachers: the path decides only the top).
* **Timed effects**: a resistance or buff potion gives a timed effect (Potion of might today drinks without one:
  `character.cpp`, "a later alchemy plan"). The timer, its icon on the portrait and its save tag come here, unless
  plan weapon-oils or a spell plan (Bless) made them first: reuse theirs.
* Strength: every effect from the potion's power (plan alchemy-base's).
* design.md Alchemy: the rows and the tiers; unit tests per row.

## Open questions (to refine with the user)

* The elements' reagents, colours and regions; the drinkable colours' white and dark results.
* Grey + yellow and grey + the later essences; the regeneration numbers; the master and grandmaster rows; permanent attribute potions; the path gate; the timed effects' lengths.

## Play-test

* `bin/game --play tests/play/alchemy-mixes.txt` (an expert alchemist with essences, white and dark): mix an
  essence with white: its resistance shows on the Stats page with a timer, and runs out; a master's mix at expert
  explodes; a grandmaster mixes an unknown pair: it explodes, the same pair again: refused, nothing lost.
