# Party creation screen

Status: draft 2026-12-11, size M, needs [party-ui](solved/party-ui.feature.md) first.

## Idea

From the party-stats grill (2026-12-11): the four characters are made at the start, MM7's way
([design.md](../design.md#party)). party-stats ships the rules and a default party; this is the screen.

## Plan

* A screen before the game (the shared look of `ui_draw`): per character a portrait (any of the 8, plan portraits), a name, a class; the
  class's base attributes and the bonus point pool to spread (party-stats' creation rule); the two fixed starting
  skills and two picked from the class's list.
* Preset with the default party: "accept" starts at once.
* Unit tests for the screen's state (points left, a pick allowed or not) through the party-stats rules.

## Play-test

* `bin/game`: the creation screen; change a class, spread the points, pick skills, accept: the party bar shows them.
* Accept the preset at once: the default party (Warrior, Herbalist, Seer, Witch).
