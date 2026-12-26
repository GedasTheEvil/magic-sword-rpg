# Alchemy: master potions (attack, damage, armour) and hardening an item

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-22, size M, needs [alchemy-elements](alchemy-elements.feature.md) first.

## Idea

Split from [alchemy-elements](alchemy-elements.feature.md) (2026-12-22). The user, 2026-12-22: master potions
give resistances, an attack bonus or a damage bonus, as spells such as bless, heroism and shield do. A permanent potion
at expert or master hardens an item: 80 % protection from being broken compared with one not hardened.

## Plan

* **Buff potions**, rank master, 30 game minutes per power, on `Buff` as alchemy-elements' resistances: attack, damage,
  armour class, and one that gives two resistances. The mixes (each from two element essences or finished potions) and
  the amounts: the implementer's choice, amounts near the Bless spell's at the same power. Our own names. The same
  effect from a spell and a potion: the stronger counts.
* **Hardening**, rank master (the agent's choice of the two): dropped on a weapon, armour, ring or amulet as an oil is, used up,
  permanent. When a monster's hit would break the item, a hardened one stays whole 80 % of the time (a constant). A
  broken or already hardened item refuses, nothing lost. The info box says "Hardened"; saved, not hardened in old saves.
* design.md Alchemy and Broken items; unit tests: each row, the 80 % by the roll, the refusals, the save round trip.

## Built

Chosen by the agent, all in tables unless said, easy to change:

* The mixes, names and numbers: design.md, Alchemy, The master potions. The one of two resistances is fire and water.
* Attack and damage count for blows and shots alike. The damage potion is a new effect (`SpellEffect::Damage`), no spell has it yet.
* The hardening is one potion, the Tempering oil, at master (not expert); it goes on armour and jewels too.
* A Herbalist cannot brew at master before the promotion, so the two potions are bought: Skaistė, the charm seller in
  Kernavė, two of the falcon and two of oak bark, 250 gold each before the haggle. None lies in the bog cave (that plan's
  other default). They come to old saves too.
* Milda says where to look, and trains Alchemy's master rank (2000 gold, level 7), which had no teacher in the game.
* From the play-test (the user, 2026-12-26): a potion on the same potion no longer explodes, it is refused with a message
  and both are kept.

## Play-test

* `bin/game --play tests/play/alchemy-master.txt` (Rūta, a master alchemist, her pack open): drag the Essence of fire on the
  Essence of air: the Potion of the falcon; drink it (drop it on her figure): the bonus on the Stats page, gone after its time.
  The Tempering oil on the sword: its info box says "Hardened"; a second oil is refused.
* `bin/game --play tests/play/alchemy-master.milda.txt`: before Milda's house with all four lots: Rūta becomes an Alchemist;
  then learn the master's rank from Milda.
* `bin/game --play tests/play/alchemy-master.shop.txt`: at Skaistė's in Kernavė: the two potions on her shelf.
