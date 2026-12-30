# The south-east land: the road through Belozersk and the first desert region

Status: draft 2026-12-30, size L, needs [path-envoys](path-envoys.feature.draft.opus.md) first. On hold: the late game; open questions to refine with the user once the raid and the oath are built.

## Idea

The user, 2026-12-20 and 2026-12-30; lore: [game-lore.md](../game-lore.md#the-south-east-land). The devil worshippers' homeland, far beyond the Slavic lands: the late game's region, in which the
mine, the old base and the cube stand (plans [saturn-mine](saturn-mine.feature.draft.opus.md), [saturn-gate](saturn-gate.feature.draft.opus.md),
[black-cube](black-cube.feature.draft.opus.md)). This plan makes the way there and the land, not those places.

## Decided (the user)

* Like the Middle East of the real world: deserts and steppes, rivers and oases. Its people and culture our own: no pharaohs, pyramids, mummies or animal-headed gods.
* Its animals: cobras, scorpions, camel spiders, baboons, sand worms (the models are there, on no map but the test region).
* The way leads **through Belozersk**, whose people have gone missing the most. The Slavs are neutral between the faiths, not against the devil worshippers.
* Not reached at the beginning.

## Plan (the agent's, open to change)

* **The way**: a road east of Belozersk, shut until the oath is sworn and the sword is restored; Mstislav (his boyar for a party without Slavic) opens it and asks for the missing.
  About 12 days, by river boat for half of it. A quest "Those who did not come home", 5 names of Belozersk and other towns, met one by one in plan saturn-mine.
* **One region** `south_east`, a first draft by `tools/map/region_gen.py`: steppe in the north, a river with an oasis village, desert south of it. Marks for the three places: the mine in the
  hills, the base in a dry valley, the cube seen from far away as a black edge on the horizon.
* **The oasis village**: not all of this people serve Saturn. Herders and traders who fear the order, speak their own tongue and a little Olden; an inn, a trader, a healer's
  tent, a well. They tell what they see, never what the order thinks.
* `faction` none: no reputation there. The desert animals wander by day; the worshippers' bands (plan [saturn-signs](saturn-signs.feature.draft.opus.md)) on the roads.
* New: sand and dry grass surfaces, palms, mud-brick houses, tents, camels as decor or timid animals; a climate without snow or rain (weather by region).
* For a party of level 20 and above. The animals' rows are to be tuned for it.
* `bin/mapcheck` clean. Tests: the road shut and open, the region loads, the weather. Docs: design.md (Setting, Places, Monsters), game-lore.md, glossary.md.

## Open questions (to refine with the user)

* Does an ordinary people live there beside the worshippers, as the oasis village says? The lore calls the whole people foreign and foes of all.
* The names of the land, the river and the village.

## Play-test

* Two scripts: Mstislav's hall with the sword restored, and the region's start. Does it feel like another part of the world? Is the cube seen from afar?
