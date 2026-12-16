# Party creation: the portrait sets the sex (read-only) and draws a name

Status: solved 2026-12-16 (play-tested by the user). Was: implemented 2026-12-16, waiting for the user's play-test. Was: draft 2026-12-15, size M, needs nothing first.

From the user (2026-12-15): on the party creation screen the sex is a free toggle, so a woman's face can be a "Male"
character. The sex is tied to the portrait and read-only. Changing the portrait also changes the name: a random one
from a list of men's or women's names, by the portrait's sex. This overturns design.md's "portraits tied to no class
or sex" (Party; plan portraits): update the doc with the fix.

## Repro

1. `bin/game --create`.
2. On Ruta's card (portrait 1, a woman), click the sex tile: it turns to Male; the face stays a woman's.
3. Step a portrait arrow: the face changes, the name and the sex stay.

## Expected

* The sex is the portrait's: shown on the tile, not clickable (no hover/click change, no `CreationPart::Sex` action).
  The class name follows it as today (witch / sorcerer, `className`).
* A portrait step sets the sex from the new portrait and draws a random name of that sex, not used by another member
  of the party.

## Actual

The sex toggles freely; a portrait step changes only the face.

## What to build

* **The portraits' sex as data.** A new table `content/tables/portraits.tsv`: `portrait` (0 to 7), `sex`. Today the
  only record is `female=` in `tools/portraits.py`'s `LOOKS` (1, 3, 5, 7 women; 0, 2, 4, 6 men). One source:
  `tools/portraits.py` reads its `female` from the table (or a check in its test / `make check` fails on a mismatch).
  Loaded with the party tables (`PartyTables`, `world/tables.*` pattern: typed rows, line-numbered errors).
* **Names as data.** `content/tables/names.tsv`: `name`, `sex`; Lithuanian / Baltic names of our own choosing
  (design.md Setting), at least ~20 per sex, UTF-8 with the Lithuanian letters (Eglė, Rūta, Vytautas; the text
  draws them since plan lithuanian-letters), each within `NAME_LETTERS` (14) letters. The loader refuses a too long
  name or invalid UTF-8.
  The user's names (2026-12-15), leaning to nature: men Ąžuolas, Giedrius, Saulius, Žilvinas, Vytautas, Gediminas,
  Skirgaila, Jogaila, Aivaras; women Rasa, Rūta, Eglė, Saulė, Snieguolė. Fill each sex to ~20 in the same spirit
  (nature words first), and historical names too, the dukes' and their families' (the user): men e.g. Audrius,
  Vėjūnas, Šarūnas, Gintaras, Darius, Girėnas, Linas, Rimvydas, Kęstutis, Algirdas, Mindaugas, Vytenis; women e.g.
  Gintarė, Austėja, Ramunė, Liepa, Vaiva, Žibutė, Aušra, Neringa, Daina, Lina, Miglė, Smiltė, Gabija, Jūratė, Dalia,
  and the historical Birutė, Aldona, Danutė, Morta, Ona, Julijona, Sofija.
  Names are not unique (the user, 2026-12-15): a party member may share a name with a villager (`npcs.tsv`) or anyone
  else; a Vaiva or a Linas can live in every village. No clash check. Only the gods' and patrons' names the story uses
  stay out (Laima, Velnias: design.md). Within the party a draw still skips the other members' current names, so the
  four differ unless the player types a twin.
* **The name field in UTF-8.** Today `typeName` takes printable ASCII only and `NAME_LETTERS` counts bytes
  (plan lithuanian-letters left typing ASCII). With drawn UTF-8 names that breaks: Backspace (`eraseName`'s
  `pop_back`) cuts half a letter. Fix: `typeName` takes the SDL text event's UTF-8 (the letters the fonts have:
  ASCII and ą č ę ė į š ų ū ž, upper and lower case; others dropped), the limit counts code points
  (`glyphs.h`'s UTF-8 reader), `eraseName` takes off a whole code point. The party bar's info box and the card
  still fit 14 letters.
* **The default party's names** in their own spelling: Rūta, Eglė (`party_default.tsv`; the tests and scenarios
  that name them follow).
* **Rules** (`rules/party_create.*`):
  * `stepPortrait`: the sex from the table, then a random name of that sex, not one another member has. The draw
    takes an RNG from the caller (seeded), so unit tests are deterministic.
  * `toggleSex` goes; the sex tile shows the sex only.
  * Reset brings the preset back (name, portrait, sex) as now.
* **The default party.** `party_default.tsv`'s `sex` column becomes redundant: drop it and derive the sex from the
  portrait, or keep it and refuse a row whose sex is not its portrait's. Implementer's choice; dropping is simpler.
  The play flags' parties (`--party`, scenario `party`, `character`) follow the same rule.
* **design.md** (Party; the Portraits paragraph): 8 faces, 4 men and 4 women; the portrait sets the sex; a portrait
  step draws a name. Glossary rows if a new term comes up.

## Open points (implementer's choice; warn the user)

* A name the player typed: a portrait step still replaces it (the user's words, simplest), or only a drawn/preset
  name is replaced. Default: always replace; the player types the name last.
* A "new name" button (a die by the name field) to draw again without stepping the portrait: not asked, leave out
  unless trivial.
* Four portraits per sex: two members of one sex can share a face only if the player picks it (any member any one
  stays).

## Fixed when

* A test that names the plan fails before the fix and passes after it: a unit test in
  `tests/unit/party_create_test.cpp`: a portrait step sets the portrait's sex and a name from that sex's list, not
  another member's; the sex has no click action.
* Table loader tests: a bad sex, a too long name, invalid UTF-8 refused.
* Name field tests: "ė" typed is kept, a 14-letter name with Lithuanian letters fits, Backspace on "Eglė" leaves
  "Egl".
* `make check` clean.

## Play-test

* `bin/game --create`: click the sex tile on any card: nothing changes.
* Step a card's portrait through all 8: the sex follows the face, the name changes each step to one of that sex.
* Witch's card: a man's portrait shows Sorcerer.
* Click a name, type "ąčęėįšųūž", Backspace a few times: the letters show and go one at a time.
