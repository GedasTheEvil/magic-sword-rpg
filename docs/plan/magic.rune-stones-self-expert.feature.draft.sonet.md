# Self expert rune stones: the spirit, mind and body expert spells learned from stones too

Status: draft 2026-12-30, size S, needs nothing first.

## Idea

The user, 2026-12-30: rune stones for the elements up to grandmaster, for the self schools up to master; books for the
elements up to master, for the self schools up to grandmaster ([Where spells come from](../design/magic.md#where-spells-come-from)).
Today the self schools have stones at normal and Cure Poison alone at expert; this plan adds the other expert ones. Their
pictures are there (plan [rune-stone-looks](solved/rune-stone-looks.feature.md): `rune_spirit_expert`, `rune_mind_expert`,
`rune_body_expert`). The master ones: plan [rune-stones-master](magic.rune-stones-master.feature.draft.sonet.md).

## Plan

The points below are the agent's proposals.

* `items/runes.tsv`: eight rows, `rune_<spell>`, picture `rune_<school>_expert`, as the expert rows there (value 15 % below
  the book's, rune lore, `signs` the school's in the middle and two that fit the spell):

  | School | Spells |
  |---|---|
  | spirit | lift_curse, battle_song, held_soul |
  | mind | free_limbs, dread, calm |
  | body | body_resistance, blight, slow_mending |

* One description per school, fitting the picture: dark slate ground smooth, the school's symbol (spirit a sun, mind a
  head, body a man with arms spread) and one sign cut under it in chalk (spirit a bird, mind an eye, body the grass
  snake; body's is Cure Poison's text). The file's head comment names the ranks: update it.
* Sold where the self normal stones are: Kernavė's self-school guilds (plan [self-runes](solved/self-runes.feature.md)), one of
  each a week. Learning still needs the expert rank.
* Tests: a self expert spell has a stone (picture, value, `teaches`), as the elemental ones (`magic_test.cpp`).
* Docs: design/magic.md (what is built: "Rune stones, up to expert" and the Not built yet line), skills-audit.md if it
  lists the stones.

## Play-test

* `tests/play/rune-stones-self-expert.txt`: an expert of spirit, mind and body with rune lore, a Battle Song, a Calm and a
  Blight stone in the pack, at a Kernavė guild with gold. The guilds sell them; right-click shows name, signs and text.
* Drop each on the caster's figure: the spell is learned, the stone is gone. One without the rank is refused.
