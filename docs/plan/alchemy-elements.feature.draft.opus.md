# Alchemy: the element essences, their white and dark mixes, timed resistances

Status: draft 2026-12-20, size M, prio high, needs [alchemy-base](solved/alchemy-base.feature.md) and [weapon-oils](weapon-oils.feature.draft.opus.md) first.

## Idea

The user, 2026-12-20: on top of plan alchemy-base. Its five basic colours (sky-blue the Essence of magic, rose the
Essence of health, yellow the Essence of poison, white, dark; a raw essence drunk restores only 3) come from a
reagent in a bottle, no skill; an essence mixed with **white** protects or cures, with **dark** harms or arms
(yellow + white: Antidote; yellow + dark: Poison oil, plan weapon-oils). The table `alchemy.tsv` (input1, input2,
result, rank) says every mix; a failed one explodes by the higher input's tier. This plan: more essences, the
expert and master rows. Split from the former alchemy-mixes, with [alchemy-grey](alchemy-grey.feature.draft.opus.md)
and [alchemy-grandmaster](alchemy-grandmaster.feature.draft.opus.md).

## Plan

* **More essences**, one per element the game has (fire, air, water, earth, body; the six resistances and
  `DamageType`), each from a reagent of a later region: with white its resistance (a timed effect), with dark its
  weapon oil (plan weapon-oils' rule, a row each). Their colours: the three inks, the element in the name, or new
  colours (the user's choice).
* **Dark with the essences of health and magic** (their white mixes, the Healing and Mana potions, are plan
  alchemy-base's): rose + dark, sky-blue + dark: stronger or stranger potions (candidates: cure disease, a drain,
  the Potion of might), the rank each needs.
* **Master rows**: two essences, or a mix with a third input: longer, stronger, two effects.
* **The path** (candidate): white mixes at master and up only for the Light path, dark ones for the Dark path
  (as the teachers: the path decides only the top).
* **Timed effects**: a resistance or buff potion gives a timed effect (Potion of might today drinks without one:
  `character.cpp`, "a later alchemy plan"), on plan weapon-oils' timer (or a spell plan's, Bless, if one made it
  first); its icon on the portrait, its save tag.
* Strength: every effect from the potion's power (plan alchemy-base's).
* design.md Alchemy: the rows and the tiers; unit tests per row.

## Open questions (to refine with the user)

* The elements' reagents, colours and regions; rose + dark and sky-blue + dark; the master rows; the path gate;
  the timed effects' lengths.

## Play-test

* `bin/game --play tests/play/alchemy-elements.txt` (an expert alchemist with essences, white and dark): mix an
  essence with white: its resistance shows on the Stats page with a timer, and runs out; with dark: its oil; a
  master's mix at expert explodes.
