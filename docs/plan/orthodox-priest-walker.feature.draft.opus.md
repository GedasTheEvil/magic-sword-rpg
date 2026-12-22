# An Orthodox priest walks Belozersk, by the cerkvė

Status: draft 2026-12-22, size M, needs [slavic-town](slavic-town.feature.draft.opus.md) first.

## Idea

The user, 2026-12-22: a walker for the Slavs, an Orthodox priest. No reference picture; the look below is the agent's
proposal, open to change. If the user adds one to `docs/plan/references/`, it wins over the text.

The place (the user, 2026-12-22): Belozersk, near its church (the cerkvė); not Kernavė.

## Look

* A man of about 55, a Slavic face, long dark brown hair going grey, parted and down to the shoulders, a long full
  beard. A low, soft, dark cloth cap.
* A long dark robe to the ankles, narrow at the waist, wide sleeves, over a linen shirt whose red embroidered collar
  shows at the throat (the Slavic look, [design.md](../design.md#looks-of-the-peoples)). A plain woven belt.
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
* The priest inside the church, with its services, is plan [slavic-shops](slavic-shops.feature.draft.sonet.md)'s:
  another person, who may share the look.
* design.md: the walker, his look.

## Play-test

* A play script by Belozersk's cerkvė: the priest walks; robe, cap, cross, hair and beard hold together from
  all sides.
* Talk to him: the portrait matches, his topics.
