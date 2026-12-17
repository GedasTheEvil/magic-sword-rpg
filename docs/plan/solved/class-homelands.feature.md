# Classes: homelands and new names

Status: solved 2026-12-17 (play-tested by the user). Was: implemented 2026-12-17, waiting for the user's play-test. Was: draft 2026-12-17, size M, needs nothing first.

## Idea

The user, 2026-12-17 (refined with the user): each class comes from a homeland, and its names follow it. The pagan
Seer is gone: the priest class is a Germanic missionary. Christian tier-3 names are the Order's words, pagan tier-3
names Baltic words. Lore: [game-lore.md](../../game-lore.md#classes-and-homelands).

| Class (homeland) | Tier 2 | Tier 3 Christian | Tier 3 Pagan | Was |
|---|---|---|---|---|
| Fighter (any: the player picks) | Champion | Paladin | Leitis | Warrior, Veteran, Knight of the Order, Velnias's Reaver |
| Hunter (Slavic) | Tracker | Warden of the Order | Girinis | Hunter, Tracker, Warden, Nightstalker |
| Missionary (Germanic) | Cleric | Inquisitor | Vaidila / Vaidilutė (f) | Seer, Oracle, Lightbearer, Shadow Seer |
| Sorcerer (Baltic) | Elementalist | Magus | Raganius / Ragana (f) | Sorcerer / Witch, Storm ..., White ..., Black ... |
| Herbalist (Baltic) | Alchemist | Master Alchemist | Žiniuonis / Žiniuonė (f) | Herbalist, Wise Man / Woman, Rootkeeper, Mandrake Keeper |

The Hunter's tier 2 and 3 names (Tracker, Warden of the Order, Girinis: the Baltic forest guardian): the agent's
proposal, confirmed by the user 2026-12-17.
The Sorcerer is one name for both sexes at tier 1 and 2 (no more Witch / Sorcerer by sex).

## Plan

* `classes.tsv`: the new names and female names; a `homeland` column (baltic, germanic, slavic, `any`). Ids renamed
  while no save format exists (the user's call for the agent; cheap now): `fighter`, `hunter`, `missionary`,
  `sorcerer`, `herbalist` and their tier rows (`fighter_champion`, `fighter_light`, `fighter_dark`, ...; the
  `_light` / `_dark` suffix stays the path's code name). Follow the ids through `skills.tsv`'s columns,
  `party_default.tsv`, code, tests, scenarios, play scripts, docs (glossary rows class, promotion tier, default party).
* A character gets a homeland: the class's, or for the Fighter one the player picks on the creation screen (a tile
  cycling Baltic, Germanic, Slavic; the default party's Fighter: Baltic). Shown on the character screen (Stats or
  Awards). The homeland feeds [knowledge-per-person](../knowledge-per-person.feature.md) (starting knowledge).
* Names: `names.tsv` gets a homeland column, with Germanic and Slavic names added (both sexes, real given names of the
  time). The portrait step draws a name of the character's sex and homeland. Lithuanian rules (UTF-8, the length,
  typable letters) apply to all; the Germanic and Slavic names use only letters `typeName` accepts.
* Drop the last Velnias wording: `classes.tsv`'s and `skills.tsv`'s comments and the dark skill's description
  ("the old gods' dark elemental school", placeholder), `src/rules/party_tables.h`'s comment.
* Default party: Fighter, Herbalist, Missionary, Sorcerer (as today's four, renamed).
* Unit tests: a homeland per class, the Fighter's choice, the name draw by homeland, the female names.

## Done

* `classes.tsv`: the new ids and names, a `homeland` column (tier 1: baltic, germanic, slavic, any), checked
  (`ClassRow::homeland`, `Homeland`, `homelandOf`). Ids followed through `skills.tsv`, `awards.tsv` (the promotion
  rows; the Missionary's "for a soul won for the faith"), `party_default.tsv`, tests, docs.
* `Character::homeland`, `CreationChoice::homeland` (party_default.tsv's optional `homeland`: Darius Baltic). The
  creation screen's homeland tile beside the sex (`CreationPart::Homeland`, `stepHomeland`): a Fighter's cycles, any
  other class's is refused ("The Missionary is Germanic"). The Stats page's Homeland row, under the quick spell.
* `names.tsv`: a `homeland` column, 12 Germanic and 10 Slavic men, 10 of each women; at least 5 per sex and homeland
  (checked). `stepPortrait` draws by sex and homeland.
* The default Missionary is Bruno (agent's choice: a Germanic name, after Bruno of Querfurt, missionary to the
  Balts), no longer Gintaras.
* Velnias gone from `classes.tsv`, `skills.tsv` (the dark skill: "The old gods' dark elemental school, for those who
  took the Pagan path at their last promotion.") and `party_tables.h`.
* Unit tests: party_test (homeland per class, the names, the homeland column's errors), party_create_test (the
  Fighter's tile, the refusal, names by homeland, names.tsv's homeland errors), awards_test (Vaidila / Vaidilutė).

## Play-test

`bin/game --play tests/play/class-homelands.txt` (the creation screen):

* The class arrows read Fighter, Hunter, Missionary, Sorcerer, Herbalist; the Missionary's homeland tile says
  Germanic (dim; a click is refused), the Hunter's Slavic, the Sorcerer's and Herbalist's Baltic.
* On Darius (Fighter) the homeland tile cycles Baltic, Germanic, Slavic; a portrait arrow then draws a name of that
  homeland (Slavic: Bogdan, Olga, ...).
* A portrait arrow on Bruno (Missionary) draws a Germanic name. Accept: the Stats page (I, then Stats) shows each
  character's homeland.
