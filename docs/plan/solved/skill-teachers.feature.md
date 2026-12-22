# Skill teachers: a new skill (none to normal) learned from its trade's teacher

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-21, size M, prio high, needs nothing first.

## Idea

A character has only its four starting skills: no one teaches a new one. The user, 2026-12-21: MM7's way, no skill
guild building; shops, guilds and trades teach their own skill sets (a fire guild fire magic and meditation, a
trainer bodybuilding and armsmaster, a herb woman alchemy, ...). This is none to normal only; the ranks above:
plan [rank-trainers](../rank-trainers.feature.draft.opus.md).

Decided (the user, 2026-12-21):
* Price: a default per skill, adjusted like an item's price: by the party's reputation (plan
  [reputation](../reputation.feature.draft.opus.md); until it comes, no adjustment) and the merchant skill's haggle
  ([design.md](../../design.md#items)).
* In a guild everything needs the membership, learning too: a party with no member gets "Members only." and Leave.
* A skill the selected character's class cannot learn (empty in skills.tsv) is not listed at all, MM6-8's way.
  Listed but refused, with the reason on the message line: the character has it already, too little gold.

## Plan

* A person's talk file lists what it teaches: `learn SKILL` lines (as `teaches ID` for a knowledge); a "Learn X"
  tile per skill the selected character's class can take; the skill at level 1, normal rank, no skill points.
* Default price per skill: a `learn_price` column of skills.tsv; the adjustment shared with the shop's price code.
* A shop teaches the skills of what it sells, no more (the user, 2026-12-21): a smith selling maces and daggers
  (Pagirys's) teaches mace and dagger only; an armour merchant selling light armour teaches light armour only. A
  shop's skills follow its stock's item kinds (weapon kind to weapon skill, armour weight to armour skill, shield to
  shield), unless its talk file says otherwise. Others by trade (draft, to confirm per town):

  | Teacher | Teaches |
  |---|---|
  | Magic guild keeper | its school, meditation |
  | Weapon smith / armour merchant | the weapon and armour skills of its stock |
  | Smith | repair |
  | Magic shop | identify item, repair (the user, 2026-12-21) |
  | Drill yard / weapon master | armsmaster, bodybuilding |
  | Herb woman | alchemy |
  | Trader | identify item; never merchant: against its interest (the user, 2026-12-21) |
  | Church / temple / monastery | merchant (the user, 2026-12-22), meditation, learning, identify item |
  | Žynys / seer | learning, perception |
  | Hunter | perception |
  | Tavern | disarm traps (the user, 2026-12-21) |

* Laumkiemis' merchant teacher is the grove's temple, plan [grove-temple](../grove-temple.feature.draft.opus.md), not here.
* Laumkiemis (the proposal, taken as the user asked for the plan to be implemented, 2026-12-22): the two guilds (Ugnė, Audrius), the smith (mace,
  dagger; no repair), Eitvilas the hunter (perception, and identify monster, which plan identify-monster left to this
  one), Žieda the herb woman, the tavern.
* Reputation does not adjust the price yet (plan reputation).
* design.md, Party, Skills: the rule is in (2026-12-21); the trades table goes there once confirmed.
* Unit tests: the list filtered by class; each refusal; skill, level, rank and gold after; the price with haggle.

## Play-test

* `bin/game --play tests/play/skill-teachers.txt`, F: Ugnė. The Fighter (1) sees no Learn tile for a skill; the Sorcerer
  (4) Fire magic, refused (she knows it), and Meditation: learned, 200 gold gone, her maximum mana up.
* 2 (the Herbalist): a Meditation tile, refused: no member.
* The tavern, the smithy, the herb woman: learn Disarm traps (1), Mace (1), Alchemy (4): the gold taken, the skill on the Skills page.
* `bin/game --play tests/play/skill-teachers.stranger.txt`, F: "Members only.", Leave alone.
