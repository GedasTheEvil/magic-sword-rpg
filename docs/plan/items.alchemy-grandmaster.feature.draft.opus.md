# Alchemy: the grandmaster's permanent potions and the memory of failures

Status: draft 2026-12-20, size M, prio low, needs [alchemy-base](solved/alchemy-base.feature.md) first. On hold: only a third tier Herbalist reaches grandmaster (skills.tsv), so nobody can use it before [third-promotions](mechanics.third-promotions.feature.draft.opus.md); the limit of the permanent potions waits for the user.

## Idea

The user, 2026-12-20: the grandmaster alchemist keeps a list of failed combinations and refuses to mix one that
would explode a second time. Found by trial and error: an unknown pair explodes the first time. Only pairs tried
after reaching grandmaster count. Split from the former alchemy-mixes.

## Plan

* **The memory of failures**: a character with Alchemy at grandmaster keeps a list of the pairs that exploded in
  their hands since they reached grandmaster (failures before do not count). A pair on the list is refused,
  nothing lost: the message line says why ("Darius remembers: these two explode"). An unknown pair still explodes
  the first time. Per character, the brewer's own list (another character, or the same before grandmaster, explodes
  as before). Saved: a new tag, an empty list for old saves.
* **The permanent potions**: below.
* The Pagan path's master herbalist for the fort, who sells up to grandmaster potions (split from plan [fort-masters-path](skills.fort-masters-path.feature.draft.opus.md)).
* design.md Alchemy; unit tests: the first try explodes, the second is refused, a failure before grandmaster is not
  listed, another character's list is its own, the save round trip and an old save.

## The permanent potions (the user, 2027-01-02)

Not one-time potions, as Might and Magic's are. Six, one an attribute, mixed at grandmaster:

* Drunk, the attribute rises **for good by 4, + 1 per 10 of the potion's power**.
* Each member can drink each kind **once a month**. Each attribute has its own wait: might and endurance on the same day is fine, might again only a month later.

The agent's, open to change:

* A month is 30 days from that member's last drink of that kind, not the calendar month (else the 31st and the 1st both count).
* Drunk too early it is refused, nothing lost; the message says how long is left.
* Saved per member: the day of the last drink of each attribute; a new tag, never drunk for old saves. The gain goes to the base attribute.
* Mixes, each of two master potions, no pair used yet:

| Attribute | Mix |
|---|---|
| might | potion_attack + potion_damage |
| endurance | potion_armour + potion_health_regen |
| accuracy | potion_attack + potion_mana_regen |
| speed | potion_attack + potion_health_regen |
| intellect | potion_mana_regen + potion_resist_fire_water |
| personality | potion_mana_regen + potion_health_regen |

* The numbers: a brewer of Alchemy 10 makes power 50, + 9 a drink; Alchemy 20 power 100, + 14. The bonus table flattens (50 gives +9, 100 +11, 200 +15, 500 +30),
  so many drinks are worth less and less.
* The teacher: Milda, as she is, once the Herbalist's third promotion exists.
* Tests: the gain by power; the wait a member and an attribute; another attribute the same day; refused and kept; the save.

## Open questions (to refine with the user)

* **A limit?** Time costs the party almost nothing (a rest in the fort's dwelling is free), so a year slept away is 12 drinks an attribute, + 108 at power 50.
  The agent's pick: at most + 50 an attribute and member from potions, in all. Or none: whoever wants to sleep for years may.

## Play-test

* `bin/game --play tests/play/alchemy-grandmaster.txt` (a grandmaster alchemist with a few essences): mix an
  unknown pair: it explodes; the same pair again: refused, nothing lost.
* A permanent Potion of might and one of endurance drunk together: both rise. Might again: refused, the potion kept; 30 days later it works.
