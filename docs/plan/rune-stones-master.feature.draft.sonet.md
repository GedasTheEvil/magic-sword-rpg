# Master rune stones: the master spells learned from stones too

Status: draft 2026-12-29, size M, needs [rune-stone-looks](solved/rune-stone-looks.feature.md) first.

## Idea

The user, 2026-12-29: master and grandmaster rune stones become real items. This changes the user's rule of 2026-12-27 (master
spells from books only). This plan is the master rank; the grandmaster stones come with
[magic-grandmaster](magic.magic-grandmaster.feature.draft.opus.md).

* Elements (fire, air, water, earth): a stone for each master spell, beside its book, which stays.
* Self schools (spirit, mind, body): a stone for each master spell too (the user, 2026-12-30: stones for the elements up to
  grandmaster, for the self schools up to master; was "still books only"). Pictures: `rune_<school>_master`, all seven there.
* Every school up to master, elemental and self, is open to both paths (the user, 2026-12-29): no stone and no seller here asks
  for a path; only the master teacher does, one on each path ([The path](../design/party.md#the-path)).

## Plan

The points below are the agent's proposals.

* `runes.tsv`: eighteen rows, `rune_<spell>`, picture `rune_<school>_master`:

  | School | Spells |
  |---|---|
  | fire | falling_fire, sea_of_flames, burning_cloak |
  | air | crushing_air, unseen |
  | water | ice_burst, way_home |
  | earth | stone_rain, soften_stone |
  | spirit | call_back, shared_bread, soul_lash |
  | mind | clear_mind, great_dread, mind_storm |
  | body | cure_disease, heavy_hand, ward_of_flesh |

  The self ones are sold by Kernavė's self-school guilds (plan [self-runes](solved/self-runes.feature.md)), one of each a week,
  for members; Clear Mind nowhere while nothing turns insane, as its book.

* Value: 15 % below the book's, rounded as the expert stones'. Read with rune lore. `signs`: the school's in the middle, two
  that fit the spell. One description per school, fitting the new look. The file's head comment names the ranks: update it.
* Sold on the Baltic side, one of each a week, as the books at Wendel: Skaistė's magic shop in Kernavė has all but
  Soften Stone (no shop sells it while nothing turns to stone); Visvaldas in Medvėgalis has Stone Rain too, for members.
  Learning still needs the master rank, from either path's teacher.
* Loot: as the other rune stones (not in it, if they are not).
* Tests: `magic_test.cpp`, case "magic-master: each spell has a scroll ...": every master spell has a stone (picture, value,
  `teaches`). It checks today that no master stone exists, and that `teacherOf` returns the book: decide which
  of the two `teacherOf` gives, as it does for expert spells.
* Docs: design/magic.md (what is built, the shops), skills-audit.md (line of magic-master).

## Play-test

* `tests/play/rune-stones-master.txt`: a party of either path, a master of fire with rune lore, a Falling Fire stone in the pack, at
  Skaistė's shop with gold. She sells the master stones; right-click shows name, signs and text.
* Drop the stone on the caster's figure: the spell is learned, the stone is gone. One without the rank is refused.
