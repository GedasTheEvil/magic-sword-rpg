# Magic: the grandmaster-rank spells

Status: draft 2026-12-15, size M, prio low, needs [magic-master-teachers](solved/magic-master-teachers.feature.md), [monsters-fight-monsters](solved/monsters-fight-monsters.feature.md), [rune-stone-looks](rune-stone-looks.feature.draft.opus.md), [spell-book-looks](spell-book-looks.feature.draft.opus.md), [rune-stick-looks](rune-stick-looks.feature.draft.opus.md), [spell-scroll-looks](spell-scroll-looks.feature.draft.opus.md) first. On hold: grandmaster is a third tier class's and hangs on the path, the user's choice event; the spells below are a proposal.

## Idea

From the magic talk (the user, 2026-12-15): spells come by rank. Grandmaster of an elemental school only on the Pagan path,
of a self school only on the Christian path (design.md The path). One spell a school, after MM7. Proposed 2026-12-24 by the
skill audit; not to be implemented before the path exists: nobody could cast them.

## Plan (a proposal)

| Name | School | Mana | Does |
|---|---|---|---|
| Consuming Fire | fire | 30 | one target: 15 + 1d15 a level fire |
| Falling Stars | air | 30 | outdoors: 20 stars, 20 + 1 a level air each (Falling Fire's rain) |
| Two Shores | water | 30 | marks a place, later takes the party back to it; up to 5, a week a level each |
| Weight of the World | earth | 30 | one target loses 25 % + 2 % a level of its health now, at most 60 % |
| Rise, All | spirit | 30 | everyone dead or unconscious stands with half health, any age |
| Bound Will | mind | 30 | one living monster fights for the party, 10 seconds a level |
| Whole Flesh | body | 30 | the whole party healed for 10 + 5 a level |

* Bound Will needs plan [monsters-fight-monsters](solved/monsters-fight-monsters.feature.md). What the bound monster
  kills gives the party no experience: only the party's own last hit does (the user, 2026-12-26).
* The teachers are there: plan [magic-master-teachers](solved/magic-master-teachers.feature.md), which has no grandmaster
  items to learn from. This plan adds them (the user, 2026-12-29): **elemental spells from rune stones only, never books; self
  spells from books only, never stones**. It follows the path: the elements' grandmaster is Pagan, the self schools' Christian.
* Sold (a proposal): the four stones by Skaistė (K), Weight of the World by Visvaldas (M) too; the three books by Ambrosius (R) and
  Wendel (K). Pictures: `rune_<school>_grandmaster` from [rune-stone-looks](rune-stone-looks.feature.draft.opus.md),
  `book_<school>_grandmaster` from [spell-book-looks](spell-book-looks.feature.draft.opus.md).
* **Sticks and scrolls** (the user, 2026-12-29: grandmaster spells get them, value about 500 each): a value of 500 for every one, no
  price by mana; only the Light scroll and the Dark rune stick are 1500 (plan [magic-light-dark](magic-light-dark.feature.draft.opus.md)). As the stones and books (the agent's reading): the four elemental spells a rune stick only, the three self
  spells a scroll only. Cast at grandmaster rank, level 10 (a proposal; master's are level 7). Pictures:
  `rune_stick_<school>_grandmaster` from [rune-stick-looks](rune-stick-looks.feature.draft.opus.md), `scroll_<school>_grandmaster` from
  [spell-scroll-looks](spell-scroll-looks.feature.draft.opus.md).
* Anyone who reads them can cast them, on either path and before the choice: so they are rare, found or one a week (a proposal).
* Two Shores marks a place and later returns to it: say what one stick does (a proposal: it marks; the return is free, once).

## Play-test

* To write when it comes off hold.
