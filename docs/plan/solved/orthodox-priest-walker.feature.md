# An Orthodox priest walks Belozersk, by the cerkvė

Status: solved 2026-12-24. Was: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-22, size M, needs [slavic-town](../slavic-town.feature.md) first.

## Idea

The user, 2026-12-22: a walker for the Slavs, an Orthodox priest. No reference picture; the look below is the agent's
proposal, open to change. If the user adds one to `docs/plan/references/`, it wins over the text.

The place (the user, 2026-12-22): Belozersk, near its church (the cerkvė); not Kernavė.

## Look

* A man of about 55, a Slavic face, long dark brown hair going grey, parted and down to the shoulders, a long full
  beard. A low, soft, dark cloth cap.
* A long dark robe to the ankles, narrow at the waist, wide sleeves, over a linen shirt whose red embroidered collar
  shows at the throat (the Slavic look, [design.md](../../design.md#looks-of-the-peoples)). A plain woven belt.
* A wooden cross on a cord on the chest: a plain upright one, never the Order's ringed mark.
* Street clothes, not the church vestments. No staff in this plan.

## Plan

* A `villagers.py` ROSTER entry and its walker model by `villager.py` (skinned `.glb`, the clips every walker has):
  `slav_priest_1`, group `slavic`, named for the look so others can share it. The long robe is the `habit` option
  without the cowl and the mark. New: the cap, the wide sleeves, the cross on its cord (the portrait too).
* Check the walk clip under the long robe, and the long hair and beard against the shoulders and chest.
* An `npcs.tsv` row: a Slavic name of our own, role "the Orthodox priest", speaks Slavic and the Olden tongue;
  portrait; a talk file with a few topics (his flock, the cerkvė, Belozersk). No services and no teaching: walkers can be killed.
* A `walker` line in Belozersk's `region.map`: a path or a small radius near the cerkvė, clear of its door.
* The priest inside the church, with its services, is plan [slavic-shops](../slavic-shops.feature.md)'s:
  another person, who may share the look.
* design.md: the walker, his look.

## Built (the agent's choices)

* Father Iona (`iona`, `slav_priest_1`), in the kremlin's yard before the church. Father Savva (plan slavic-shops) serves in it:
  about 65, grey, bareheaded, in black; Iona is about 55, dark-haired, in a cap and dark blue-grey, and goes to those who do
  not come to church. He speaks of Savva.
* New parts: `neck_band` (the shirt's standing collar), `undersleeve` (its sleeves inside the wide ones), `cross`, headgear
  `cap`. The robe, its sleeves and its walk are plan [monk-walker](../monk-walker.feature.md)'s.

## Play-test

* `bin/game --play tests/play/orthodox-priest-walker.txt`: in Belozersk's kremlin yard. The priest walks before the church:
  robe, cap, cross, hair and beard hold together from all sides.
* Talk to him: the portrait matches, four topics; he speaks of Father Savva, who is inside.
