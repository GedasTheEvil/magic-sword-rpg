# A vaidila, the Baltic priest, walks the sacred grove

Status: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-22, size M, needs nothing first.

## Idea

The user, 2026-12-22: a new walker, a Baltic priest, by a visual reference: `docs/plan/references/baltic-priest.png`
(an old drawing of a priest hallowing a goat; the folder is not in git, only in the main folder: the look is written
out below).

Name: the user asked "Vaidila or Krivis?". Vaidila (the agent's pick, open to change): the ordinary priest, so there
can be several. The krivis is the high priest, kept for plans [pagan-chief](solved/pagan-chief.feature.md) and
[fort-temple](fort-temple.feature.draft.opus.md).

## Look (the reference)

* A man of about 40, brown hair to the ears, a short full brown beard; a wreath of straw or grain ears on the head.
* An off-white linen tunic to the knees, full sleeves, a narrow dark belt. Blue woven bands: a standing collar, one
  wide band down the front from collar to hem, the cuffs, the hem; under the hem a row of blue and white tassels.
* Bare lower legs, dark ankle wraps, bare toes.
* A shallow wooden bowl in the left hand, held before the chest. A dark, shaggy, horned goat at his right side.

## Plan

* A `villagers.py` ROSTER entry and its walker model by `villager.py` (skinned `.glb`, the clips every walker has).
  The model is named for the look, not the person (`vaidila_1`, group `baltic`), so later vaidilos can share it.
* New parts, as options other villagers can use: headgear `wreath` (the portrait too), the front, cuff and hem bands,
  the tassels, bare legs with ankle wraps, a bowl in the held left hand (as `basket` holds the forearm still).
* An `npcs.tsv` row: a Lithuanian name of our own, role "the vaidila", speaks Baltic and the Olden tongue; portrait;
  a talk file with a few topics (the grove, the fire, the goat). No services and no teaching: walkers can be killed.
* A `walker` line in Pagirys: the sacred grove, about the altar (295 303), a small radius, clear of altar and oak.
* The goat: the `goat` monster that exists, one placed near him (`monster goat`, a small wander). It does not follow
  him; no new model.
* Plan [grove-temple](grove-temple.feature.md) puts a keeper inside a temple there (Girdvainis,
  about 50, an oak wreath; `content/talk/laumkiemis/girdvainis.txt`): another person, who may share this look. Whichever comes second makes the two talks agree.
* Glossary: vaidila (a priest of the old gods; also the Missionary's dark third-tier class) against krivis (the high
  priest). design.md: the walker, his look.

## Built (the agent's choices)

* The place: Medvėgalis' sacred grove, not Pagirys (the coordinator, 2026-12-24): there Girdvainis keeps the temple (plan
  [grove-temple](grove-temple.feature.md)). Mintautas (`mintautas`, `vaidila_1`) walks round the ring of stones; he names
  Girdvainis as his friend. Another look: a straw wreath and blue bands against Girdvainis' oak leaves and plain linen.
* The goat is the shipped `goat`, near him with a small wander; the reference's shaggy dark one would be a new texture.
* New parts: headgear `straw_wreath`, `front_band`, `hem_band`, `tassels`, `barefoot` (ankle wraps), sleeves `full`, the bowl
  on a bone of its own (`bowl`), kept level in every clip and let go when he dies.

## Play-test

* `bin/game --play tests/play/vaidila-walker.txt`: Medvėgalis' grove. The vaidila walks round the stones, a goat near him.
  Against the reference: straw wreath, white tunic with blue bands and tassels, bare legs, the bowl level while he walks and
  stands.
* Talk to him: portrait with the wreath, four topics.
