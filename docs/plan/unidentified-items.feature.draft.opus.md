# Unidentified items: what they do before identifying

Status: draft 2026-12-11, size M, needs [data-tables](solved/data-tables.feature.md) first.

## Idea

From the data-tables grill (2026-12-11): items can be unidentified, shown as "Unknown" and their type ("Unknown
sword", "Unknown ring", "Unknown potion"); the type comes from the item's table (skill, slot or kind). Open: what an
unidentified item does. The user's two options:

1. MM's way: identified or not, it behaves the same; identifying only shows its name, bonuses and value.
2. Other games' way: until identified, its magic does not work (or it works at a reduced strength).

## Plan

* Decided (user, 2026-12-11): option 2, its magic is off until identified (not reduced); in design.md.
* Which items start unidentified: a table column (data-tables: plain gear known, magic items and potions not).
* How to identify: a skill (MM's Identify Item, by rank), a shop service, a scroll or spell.
* The item's price at a shop while unidentified (MM: sold cheap).
* Unit tests of the rules.

## Play-test

* Pick up an unknown ring: its name shows "Unknown ring"; identify it: its name and bonus show.
