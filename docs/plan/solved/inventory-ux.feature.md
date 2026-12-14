# Inventory: drink a potion on the doll, swap worn gear

Status: solved 2026-12-14 (play-tested by the user). Was: implemented 2026-12-14, waiting for the user's play-test. Was: draft 2026-12-14, size M, needs nothing first.

## Idea

From the user (2026-12-14): two refusals on the character screen get in the way.

* A potion dropped on the paper doll says "Healing potion cannot be worn" (`EquipCheck::NotWorn`). It should be
  drunk by that character instead.
* Armour (or any worn item) dropped on a doll slot that is already taken says "Darius's body is taken"
  (`EquipCheck::SlotTaken`). The new item should replace the worn one, and the worn one goes back into that
  character's inventory grid. Only the real rules still refuse: no skill, rank too low, wrong slot.

Code today: `drop()` and `equipRefusal()` in `src/rules/character_screen.cpp`, `canEquip()` / `equip()` /
`coveredBy()` in `src/rules/character.cpp` (plans inventory-screen, item-skill-ranks).

## Plan

* Swap: on `DropOn::Doll`, when `canEquip` says `SlotTaken` and every other check passes, take off what is in the
  way and equip the new item. "In the way" is every worn item `coveredBy` finds for the target position and for each
  slot the new item `covers` (a two-handed weapon over a worn shield takes off both; a shield over a two-handed
  weapon takes off the weapon). Rings: the dropped-on ring position if taken, else the first free ring
  (`dollPositionFor` already picks it), else the first.
* The taken-off items go into the same character's grid, first free cell (`Inventory::freeCell`). The held item's
  own cells are free again by then (it was picked up), so a swap from grid to doll usually fits. No room for all of
  them: refuse, nothing changes, the message says so ("No room in Darius's pack for the Leather armour").
* Order of checks: skill and rank first (their messages stay as they are), then the swap. `WrongSlot` stays a
  refusal. `SlotTaken` no longer reaches the player from a drop; keep the enum for `canEquip` callers that need it
  (starting items, plan skill-starting-items).
* Drink: a potion (`ItemKind::Potion`) dropped on the doll is drunk by the shown character: the item is used up and
  its effect applies; the message line says it ("Egle drinks the Healing potion"). A potion dropped on a portrait still
  goes to that character's pack (unchanged).
* Potion effects: the potions table has no effect columns yet. Add the smallest set the three shipped potions need:
  `potion_healing` restores health (amount: a column, capped at `healthMax`, `updateHealthConditions` after),
  `potion_antidote` clears the poison condition, `potion_might` a timed Might bonus if a buff/time system exists,
  else drink it with no effect yet and say so in the code (a later alchemy plan, design.md open question 7).
* Unidentified potion: implementer's choice, MM's way is fine (it can be drunk unknown; the effect still applies).
  Write the answer into design.md Items.
* Unit tests (`tests/unit/`): swap body armour, swap a ring with all rings full, two-handed over sword and shield,
  swap refused for no room, swap refused for missing skill (old message), drink healing (health up, capped, item gone),
  drink antidote (poison cleared).
* Docs: design.md Items / UI (drop on doll: equip, swap or drink), glossary rows for swap and drink if missing.

Open questions (implementer's choice unless the user answers):

* Should the taken-off item go onto the cursor (held) instead of the grid, MM's way? The user asked for the grid.
* A potion that does nothing now (full health, not poisoned): drink it anyway or refuse ("Egle is not hurt")?

## Play-test

* `bin/game --play tests/play/inventory-ux.txt` (Darius: leather armour worn, a ring worn, a healing potion, plate
  armour and a spare ring in the grid; Ruta: plate armour without the skill). Press H twice (Darius loses 6 health).
* Drag the healing potion onto Darius's doll: it is gone, his health bar goes up, the message line says he drank it.
* Drag a plate armour onto the doll: it is worn, the leather armour is in the grid. A ring onto the doll with the
  rings full (or onto a taken one) swaps the same way.
* Show Ruta (2), drag her plate armour onto her doll: still refused, "Ruta has no Heavy armour skill".

## Done

* Swap: `swapOn` (character_screen.h) with `inTheWay` (character.h); the taken-off items go into the grid (the
  user's ask, not onto the pointer); no room: refused, nothing changes. `SlotTaken` stays for `canEquip`'s callers.
* Drink: `drink` (character.h); the potions table got `effect` (none, heal, cure_poison, might) and `amount`
  (`PotionEffect`, `ItemRow::potion`, `potionAmount`; healing 10). Might: drunk with no effect yet (no timed effects).
* Open questions, answered (implementer's choice): the taken-off item goes to the grid; a potion that does nothing now
  is drunk anyway (MM's way); an unidentified potion can be drunk and works ("Unknown potion" in the message); the
  dead cannot drink. Written into design.md (Items, the character's screen).
* The doll's frame shows green for a swap or a potion too.
* Tests: `character_screen_test.cpp` (swap body armour, ring with all rings full, two-handed over sword and shield
  and back, no room, no skill; drink heal, cap, antidote unknown, unconscious, dead), `tables_test.cpp` (the
  columns); scenario `inventory-ux`.
