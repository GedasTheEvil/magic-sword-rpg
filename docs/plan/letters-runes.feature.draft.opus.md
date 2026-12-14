# Reading: letters for Christian books and spell books, rune lore for Baltic signs

Status: draft 2026-12-14, size M, needs first: [knowledge](knowledge.feature.draft.opus.md).

## Idea

From the user (2026-12-14): in the Baltic lands of the time reading was rare. Spell books are sold only in Christian
towns, and a character must read to learn from one. A reading skill eating skill points makes little sense, so it is a
knowledge (plan knowledge), bought for gold. Baltic "books" are different: runes, carved signs and paintings, read with
their own knowledge.

## Plan

* Two knowledges: **letters** (taught by a monk or a clerk, in or near a Christian town) and **rune lore** (taught by
  a žynys, a seer, in the Baltic lands).
* Items: a `script letters|runes` column for the readable items (books kind; the first ones: a letter, a prayer
  book, a rune staff, a painted cloth; implementer's picks, our own texts). Reading one (a right-click, or a use
  from the grid) needs the reader (the selected character) to know its script; else "Egle cannot read this" and only
  the picture.
* Spell books (once magic exists, design.md open question 1): learning a spell from a book needs letters (or rune lore
  for a Baltic rune book, if the magic plan makes them); the magic plan applies the check, this plan provides it.
* A book in letters has a tongue too (`tongue` column: Latin for the church's books and spell books, Germanic for
  the Order's charters and letters): reading it needs letters and that tongue (plan languages; Latin is a tongue,
  the user, 2026-12-14). Rune signs are Baltic: rune lore alone.
* Unit tests: read allowed / refused per script and knowledge.
* docs: design.md (Knowledge paragraph names it), game-lore.md (Tongues and letters).

## Play-test

* `bin/game --play tests/play/reading.txt`: a character without letters right-clicks a prayer book: cannot read it;
  learn letters, again: the text shows. The same with a rune staff and rune lore.
