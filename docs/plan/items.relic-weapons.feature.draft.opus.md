# Relic weapons: the Sun hammer, the Thunder axe, the Trident of the waves, the Hearth staff

Status: draft 2026-12-29, size L, needs [sword-types](solved/sword-types.feature.md), [axe-types](solved/axe-types.feature.md), [spear-types](solved/spear-types.feature.md), [mace-types](solved/mace-types.feature.md), [staff-types](solved/staff-types.feature.md), [enchantment-prices](balance.enchantment-prices.feature.draft.opus.md) first.

## Idea

The user, 2026-12-29: the smith god's hammer belongs in a draft of relics (artifacts), and no relic stands among the basic weapons. The
Thunder axe and the Trident of the waves, first drafted as the tops of their ranges, moved here for the same reason.

## Decided (the user)

* Relics are apart from the basic ranges ([sword-types](solved/sword-types.feature.md), [axe-types](solved/axe-types.feature.md),
  [spear-types](solved/spear-types.feature.md), [mace-types](solved/mace-types.feature.md)): none of those lists holds one.
* The Sun hammer is a relic: the hammer of Kalvelis, the smith god who forged the sun.
* Found in the hardest dungeons, or on the strongest monsters: by a chance, never for sure.
* The attack bonus is +20 to +30, clearly above every basic weapon.
* Several enchantments each, baked in: always the same ones, and no other can be added. A normal item has one at most.
* Elemental damage of a relic starts at 15 a hit, never less (the user, 2026-12-29).
* Drawbacks (the user, 2026-12-29), part of the relic as its enchantments are:
  * an elemental weapon takes 20 off the wearer's resistance to the opposing element: fire and water, air and earth. Poison and body
    have no opposite;
  * a relic that raises two or more schools of magic takes 10 off endurance; from three schools on also 10 off the attribute its magic
    runs on (personality or intellect). Never might: a caster would not feel it;
  * no hidden curse: the info box shows the drawback in red once the relic is identified, and it works only while worn.
* These four are the old gods'; Christian ones come later (plan [relic-christian](items.relic-christian.feature.draft.opus.md)).
* A fourth relic, a staff of fire and air magic.
* The price is 30,000 to 50,000 gold, by the type.

## The relics

The agent's within these limits, open to change: which bonus, price, enchantments and look each has.

| id | Name | Whose | Attack | Damage | Enchantments | Drawback | Price | Look |
|---|---|---|---|---|---|---|---|---|
| `sun_hammer` | Sun hammer | Kalvelis, the smith | 22 | 1d6 | 15 fire a hit, endurance +15, hit points +30 | water resistance -20 | 30,000 | a great blunt head of red gold, a sun's rays cut in its face, that glows at the edges; one-handed |
| `thunder_axe` | Thunder axe | Perkūnas, thunder | 25 | 1d9 | 17 air a hit, might +15, speed +10 | earth resistance -20 | 38,000 | a double-curved blade inlaid with golden lightning, a haft of black oak; one-handed |
| `wave_trident` | Trident of the waves | Bangpūtys, sea and waves | 30 | 2d10 | 19 water a hit, accuracy +15, armour +10 | fire resistance -20 | 50,000 | green bronze, three tines like breaking waves, amber in the socket; two-handed, as spears are |
| `hearth_staff` | Hearth staff | Gabija, the hearth fire | 20 | 2d4 | Fire and Air Magic (each skill up by half, rounded down), spell points +30 | endurance -10 | 45,000 | a charred oak stave, its split head holding a live ember that a draught keeps glowing; two-handed |

## Plan

* **Enchantments of the row**: a new column `relic` of the item tables, a list of effect and amount (`damage_fire 15, endurance 15, hit_points 30`),
  the effects those of `enchantments.tsv`; an item with it is a relic. An `Item` holds one enchantment and that stays so: the relic's are read from
  its row, nothing new is saved. Every reader of `activeEnchantment` (worn effects in character_stats.cpp, the damage parts in combat.cpp, the
  info box) asks for a list instead: the item's own one, or the row's several.
* **Drawbacks** are entries of the same list with a negative amount (`resist_water -20`, `endurance -10`), so they come and go with the rest.
  Resistances below 0 already work: `resistedDamage` (combat.cpp) goes down to `WEAKEST`, -100, twice the damage. Check what else reads a character's
  resistance (the chance to catch a condition, the Stats page's "less N damage taken" text: "more" below 0), and that an attribute
  never falls below 1 nor health above its lowered maximum. In the info box `INK_RED`.
* **The staff's schools** use the effects of plan [enchantment-prices](balance.enchantment-prices.feature.draft.opus.md); a ring of Fire Magic beside it does not add up.
* **No other on top**: `parseItem`, `rollTreasure`, the shops' enchanted stock and whatever enchants later refuse a relic. A weapon oil
  still coats one: it is no enchantment.
* **The chance**: a percent in two places, `relic N%` on a chest of a map and a `relic` column of `monsters.tsv`, rolled beside the usual
  loot, never in its place. Then one of the relics this game has not given yet, each as likely; none left: nothing. Proposed: the last
  chest of one of the hardest dungeons 15 %, the strongest monsters 5 %, one that comes back after a reset 1 %.
* **One of each in a game**: the ids given are saved (a new tag; an old save has given none). One left lying counts as given.
* **Which places**: the hardest dungeons and monsters are not built yet. Of today's: the last chests of vilkakalnis-mine and
  fire-proving-grounds (level 10), the nykštukai headman of the mine and the old bear, at the low end. Each later dungeon's draft sets its own.
* **Never** in the usual treasure (`treasure` 0) and never in a shop's stock. A shop that buys its kind takes one, at the usual share: 30 % of
  50,000 is 15,000 gold, far above anything else, so selling one asks first ("Sell the Trident of the waves for 15000?").
* **Unidentified** when found, at the highest difficulty (6). No rank needed to use one, only the skill.
* **Breaking**: a relic never breaks (by the value its repair would need a power above 1000).
* **Models**: four in `tools/blender/models/items.py`, pictures by `tools/weapon_render.py`. They must stand out from every basic weapon at a glance.
* **The Leitis gear** is the best of its kind short of relics (design/items.md): `leitis_gear_test.cpp` leaves the relics out.
* **The magic sword** ([magic-sword](items.magic-sword.feature.draft.opus.md)) is a story of its own and stays the most powerful sword; its
  numbers, open there, have to stand beside these (+20 to +30, several enchantments).
* **Elemental damage** is flat, 15 to 19 (the agent's numbers above 15): above a normal weapon's best tier (3d6, 10.5 on average, plan
  [enchantment-prices](balance.enchantment-prices.feature.draft.opus.md)), below the magic sword's 20 an element.
* **Balance**: the trident hits for 41 with its bonus and 19 water, a basic two-handed sword at best for 33. Run `tools/fight_sim.py` with a
  relic on the hardest map.
* **Lore**: Kalvelis is new to the game: add him to game-lore.md (Baltic myth: the smith who forged the sun and hung it in the
  sky) and to the glossary, with "relic" and "opposing element"; the pairs also in design/magic.md. The schools' patrons stay as they are.
* **Tests**: each relic +20 to +30, elemental damage 15 or more, 30,000 to 50,000 gold, two enchantments at least, a drawback each by the rule, above every basic weapon of its skill; all its effects
  work worn, none while unidentified; never in `rollTreasure` nor a shop's stock; the chance; no second one of a kind in a
  game, also after a load; it does not break. Docs: design/items.md (Relics), combat.md (loot), maps.md (the chest's `relic`).

## Open questions (to refine with the user)

* More kinds later: a bow, a dagger, a sword? The Christian relics (a mace, a crossbow, a heavy armour) are plan [relic-christian](items.relic-christian.feature.draft.opus.md).

## Play-test

* `tests/play/relic-weapons.txt`: a party of a master each in Mace, Axe, Spear and Staff (the last a Sorcerer) with a chest of the four, unidentified, and a monster
  to strike. The info box lists every enchantment and the drawback in red, the Stats page changes with the relic on (the opposing resistance too), the staff raises Fire and Air on the
  Skills page, a hit names its extra damage; a smith
  asks before he buys one.
