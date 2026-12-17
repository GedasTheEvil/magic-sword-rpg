# Reading: letters for Christian books and spell books, rune lore for Baltic signs

Status: draft 2026-12-14, size L, needs first: [knowledge](solved/knowledge.feature.md).

## Idea

From the user (2026-12-14): in the Baltic lands of the time reading was rare. Spell books are sold only in Christian
towns, and a character must read to learn from one. A reading skill eating skill points makes little sense, so it is a
knowledge (plan knowledge), bought for gold. Baltic "books" are different: runes, carved signs and paintings, read with
their own knowledge.

The user, 2026-12-15: the look of the runes, a lore rule for the whole game ([game-lore.md](../game-lore.md#runes)).
The core is pictures of nature and daily life (fire, sun, tree, grass snake, horse, axe, ...), with a few borrowed
letters (Latin, Slavic, Norse, a rare odd sign) as a light addition that never dominates.

## Plan

* Two knowledges: **letters** (taught by a monk or a clerk, in or near a Christian town) and **rune lore** (taught by
  a žynys, a seer, in the Baltic lands).
* Items: a `script letters|runes` column for the readable items (books kind; the first ones: a letter, a prayer
  book, a rune staff, a painted cloth, and a **rune stone** of normal fire magic (the user, 2026-12-15): its dominant
  sign is the fire sign, centred and larger than the others. It is sold in Baltic magic shops and can be read, but
  it teaches no spell until the magic plan exists: it says so in its text, and a use does nothing else. The other
  schools' stones come with the magic plan; the rule is in [game-lore.md](../game-lore.md#runes)). Reading one (a right-click, or a use
  from the grid) needs the reader (the selected character) to know its script; else "Egle cannot read this" and only
  the picture.
* **The rune signs**: a set of about 16 to 24 signs drawn after the [Runes](../game-lore.md#runes) rule. At least
  four in five are nature or daily-life pictures; the rest are borrowed letters. Each sign is a few cut strokes, with
  straight lines and sharp angles, because it is carved, not written. They are drawn as our own sprites, not a font,
  in an atlas or one PNG each (the implementer picks), each with an id and its meaning (`content/tables/runes.tsv`:
  `id`, `meaning`, `origin nature|borrowed`). A rune item's text is a line of sign ids. A reader without rune lore
  sees the signs. A reader with rune lore sees the signs and the meaning under them (our own text per item).
* Spell books and rune stones (once magic exists, design.md open question 1): learning a spell from a book needs
  letters and the book's tongue; learning one from a rune stone needs rune lore, the learner's own (plan
  [knowledge-per-person](solved/knowledge-per-person.feature.md): one reader in the party is not enough). The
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

## Play-test

* `bin/game --play tests/play/letters-runes.txt`: a character without letters right-clicks a prayer book: cannot read it;
  learn letters, again: the text shows. The same with a rune staff and rune lore. Without rune lore the staff shows
  only its signs (mostly nature pictures, a borrowed letter or two); with it, the meaning shows under them. The fire rune
  stone shows the fire sign at its centre and says it teaches nothing yet.
