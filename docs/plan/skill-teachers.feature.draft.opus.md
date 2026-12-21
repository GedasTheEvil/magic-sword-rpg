# Skill teachers: a new skill (none to normal) learned from its trade's teacher

Status: draft 2026-12-21, size M, prio high, needs nothing first.

## Idea

A character has only its four starting skills: no one teaches a new one. The user, 2026-12-21: MM7's way, no skill
guild building; shops, guilds and trades teach their own skill sets (a fire guild fire magic and meditation, a
trainer bodybuilding and armsmaster, a herb woman alchemy, ...). This is none to normal only; the ranks above:
plan [rank-trainers](rank-trainers.feature.draft.opus.md).

Decided (the user, 2026-12-21):
* Price: a default per skill, adjusted like an item's price: by the party's reputation (plan
  [reputation](reputation.feature.draft.opus.md); until it comes, no adjustment) and the merchant skill's haggle
  ([design.md](../design.md#items)).
* In a guild everything needs the membership, learning too: a party with no member gets "Members only." and Leave.
* A skill the selected character's class cannot learn (empty in skills.tsv) is not listed at all, MM6-8's way.
  Listed but refused, with the reason on the message line: the character has it already, too little gold.

## Plan

* A person's talk file lists what it teaches: `learn SKILL` lines (as `teaches ID` for a knowledge); a "Learn X"
  tile per skill the selected character's class can take; the skill at level 1, normal rank, no skill points.
* Default price per skill: a `learn_price` column of skills.tsv; the adjustment shared with the shop's price code.
* Teachers by trade (draft, to confirm per town):

  | Teacher | Teaches |
  |---|---|
  | Magic guild keeper | its school, meditation |
  | Smith | repair, mace, axe, heavy armour |
  | Weapon master / drill yard | sword, spear, dagger, shield, medium armour, armsmaster, bodybuilding |
  | Hunter | bow, sling, light armour, perception |
  | Herb woman | alchemy |
  | Trader | merchant, identify item |
  | Church / monastery | meditation, learning, identify item |
  | Žynys / seer | learning, perception |
  | (later) scout / thief | disarm traps |

* Open (the user's): which of these Laumkiemis has. Proposal: the two guilds (Ugnė, Audrius), a smith, Eitvilas the
  hunter, Žieda the herb woman.
* design.md, Party, Skills: the rule is in (2026-12-21); the trades table goes there once confirmed.
* Unit tests: the list filtered by class; each refusal; skill, level, rank and gold after; the price with haggle.

## Play-test

* A play script in Laumkiemis: a Fighter at Ugnė's (a member) sees no Fire tile; the Sorcerer sees Meditation if
  it lacks it, learns it for gold; a non-member party gets only "Members only.".
