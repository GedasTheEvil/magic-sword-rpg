# An Orthodox priest walks Kernavė's Slavic district

Status: draft 2026-12-22, size M, needs nothing first.

## Idea

The user, 2026-12-22: a walker for the Slavs, an Orthodox priest. No reference picture; the look below is the agent's
proposal, open to change. If the user adds one to `docs/plan/references/`, it wins over the text.

## Look

* A man of about 55, a Slavic face, long dark brown hair going grey, parted and down to the shoulders, a long full
  beard. A low, soft, dark cloth cap.
* A long dark robe to the ankles, narrow at the waist, wide sleeves, over a linen shirt whose red embroidered collar
  shows at the throat (the district's look, [design.md](../design.md#looks-of-the-peoples)). A plain woven belt.
* A wooden cross on a cord on the chest: a plain upright one, never the Order's ringed mark.
* Street clothes, not the church vestments. No staff in this plan.

## Plan

* A `villagers.py` ROSTER entry and its walker model by `villager.py` (skinned `.glb`, the clips every walker has):
  `slav_priest_1`, group `slavic`, named for the look so others can share it. The long robe is the `habit` option
  without the cowl and the mark. New: the cap, the wide sleeves, the cross on its cord (the portrait too).
* Check the walk clip under the long robe, and the long hair and beard against the shoulders and chest.
* An `npcs.tsv` row: a Slavic name of our own, role "the Orthodox priest", speaks Slavic and the Olden tongue;
  portrait; a talk file with a few topics (his flock, Belozersk, having no church of his own in the city: Kernavė's
  one church is Father Dietmar's). No services and no teaching: walkers can be killed.
* A `walker` line in Kernavė's Slavic district: the lane to the post mill, clear of Zhdan's and Zlata's.
* Later, not here: the same model in Belozersk; the keeper of its church is plan
  [slavic-shops](slavic-shops.feature.draft.sonet.md)'s, another person who may share the look.
* design.md: the walker, his look.

## Play-test

* A play script on the Slavic lane in Kernavė: the priest walks; robe, cap, cross, hair and beard hold together from
  all sides.
* Talk to him: the portrait matches, his topics.
