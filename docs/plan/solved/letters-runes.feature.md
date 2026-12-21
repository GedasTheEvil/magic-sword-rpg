# Reading: letters for Christian books and spell books, rune lore for Baltic signs

Status: solved 2026-12-21 (play-tested by the user). Was: implemented 2026-12-21, waiting for the user's play-test. Was: draft 2026-12-14, size L, needs first: [knowledge](knowledge.feature.md).

## Idea

From the user (2026-12-14): in the Baltic lands of the time reading was rare. Spell books are sold only in Christian
towns, and a character must read to learn from one. A reading skill eating skill points makes little sense, so it is a
knowledge (plan knowledge), bought for gold. Baltic "books" are different: runes, carved signs and paintings, read with
their own knowledge.

The user, 2026-12-15: the look of the runes, a lore rule for the whole game ([game-lore.md](../../game-lore.md#runes)).
The core is pictures of nature and daily life (fire, sun, tree, grass snake, horse, axe, ...), with a few borrowed
letters (Latin, Slavic, Norse, a rare odd sign) as a light addition that never dominates.

## Plan

* Two knowledges: **letters** (taught by a monk or a clerk, in or near a Christian town) and **rune lore** (taught by
  a žynys, a seer, in the Baltic lands).
* Items: a `script letters|runes` column for the readable items (books kind; the first ones: a letter, a prayer
  book, a rune staff, a painted cloth, and a **rune stone** of normal fire magic (the user, 2026-12-15): its dominant
  sign is the fire sign, centred and larger than the others. It is sold in Baltic magic shops and can be read, but
  it teaches no spell until the magic plan exists: it says so in its text, and a use does nothing else. The other
  schools' stones come with the magic plan; the rule is in [game-lore.md](../../game-lore.md#runes)). Reading one (a right-click, or a use
  from the grid) needs the reader (the selected character) to know its script; else "Egle cannot read this" and only
  the picture.
* **The rune signs**: a set of about 16 to 24 signs drawn after the [Runes](../../game-lore.md#runes) rule. At least
  four in five are nature or daily-life pictures; the rest are borrowed letters. Each sign is a few cut strokes, with
  straight lines and sharp angles, because it is carved, not written. They are drawn as our own sprites, not a font,
  in an atlas or one PNG each (the implementer picks), each with an id and its meaning (`content/tables/runes.tsv`:
  `id`, `meaning`, `origin nature|borrowed`). A rune item's text is a line of sign ids. A reader without rune lore
  sees the signs. A reader with rune lore sees the signs and the meaning under them (our own text per item).
* Spell books and rune stones (once magic exists, design.md open question 1): learning a spell from a book needs
  letters and the book's tongue; learning one from a rune stone needs rune lore, the learner's own (plan
  [knowledge-per-person](knowledge-per-person.feature.md): one reader in the party is not enough). The
  magic plan applies the check, this plan provides it. Open point: a caster starts with a book or rune stone per
  school (plan magic-normal-spells); with the check, a Missionary (Germanic: letters, no Latin) could not learn
  from a Latin spell book, a Baltic Herbalist (rune lore, no letters) from a book. Pick: spell books in the
  caster's tongue, or the starting items always readable by their owner.
* Not in this plan (the user, 2026-12-15): rune signs carved into the world (stones, posts, shrines). That is a later
  plan.
* A book in letters has a tongue too (`tongue` column: Latin for the church's books and spell books, Germanic for
  the Order's charters and letters): reading it needs letters and that tongue (plan languages; Latin is a tongue,
  the user, 2026-12-14). Rune signs are Baltic: rune lore alone.
* Unit tests: read allowed / refused per script and knowledge; runes.tsv loads, every rune item's signs exist, at
  most one sign in five of the set is borrowed.
* docs: design.md (Knowledge paragraph names it), game-lore.md (Tongues and letters, Runes: link the
  table), glossary rows (rune sign, rune lore).

## Implementation notes

* Magic came first (plan magic-normal-spells): the rune stones teach real spells, so the fire stone's "teaches nothing
  yet" is gone; every stone has signs around its school's dominant one (`+fire`, centred, larger), and a reader with
  rune lore sees "Teaches Torchlight".
* The open point, picked: the starting items are readable by their owner. A Missionary knows Latin from birth (the
  clergy's tongue, knowledge.tsv `start missionary`), so he reads his spell books; a caster who reads neither the
  stone nor the book of its school's first spell (a Slavic Hunter: no rune lore, no letters) knows that spell from the
  start.
* The signs' table is `content/tables/rune_signs.tsv` (`runes.tsv` is the rune stones' item table): 22 signs, 18
  nature, 4 borrowed (a Latin R, a Cyrillic Ж, a Norse arrow, an odd eye). One atlas,
  `media/textures/runes/signs.png`, drawn by `tools/textures/runes.py`; the info box tints them in its ink.
* Items in books.tsv: `script` (letters, runes, empty: anyone), `tongue`, `signs`; the spell books are in Latin
  letters. New: Commander's letter (Germanic), Prayer book (Latin), Rune staff, Painted cloth.
* Teachers: Brother Anselm (a monk) teaches letters and Latin; Audrius, the wind reader of the Guild of Air, rune lore.
* Learning a spell checks the skill first, then the script ("Eglė cannot read this: it needs Letters and Latin").

## Play-test

`bin/game --play tests/play/letters-runes.txt` (at Brother Anselm's door, 2000 gold).

* Eglė (4): right-click the prayer book and the commander's letter: "cannot read this: it needs Letters and Latin";
  drop the Fire Bolt book on her doll: refused the same way. Learn Letters and Latin from Anselm: the texts show, the
  book teaches.
* Bruno (3): right-click the rune staff and the painted cloth: only the signs (mostly nature pictures, a borrowed
  letter), "it needs Rune lore". Learn Rune lore from Audrius at the Guild of Air in Laumkiemis: the meaning shows under
  the signs.
* The fire rune stone: three signs, the fire one centred and larger; Bruno cannot read it, Eglė sees "Teaches
  Torchlight".
