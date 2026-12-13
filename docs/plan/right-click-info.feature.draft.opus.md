# Info on right-click only, no hover tooltips (MM6-8)

Status: draft 2026-12-13, size M, needs nothing first.

## Idea

The user, 2026-12-13 (refine of character-skills-page): every tooltip goes, info shows only on a right-click, MM6-8's
way. Hovering shows nothing (a hover colour on a button stays).

## Plan

* `ui_draw`'s tooltip becomes an info box shown while the right button is held (MM's: it goes on release), at the
  pointer, the same linen look; the hover timer goes. [ui.md](../ui.md) and design.md UI say so.
* Every hover tooltip today moves to the right-click: the party bar's portraits (name, class, level, health, mana,
  conditions) and the spellbook button (`src/game/party_hud.cpp`); the character screen's items in the grid and on
  the doll (`CharacterView::hoverTooltip`); the creation screen's portrait, name, class, sex, Accept (why refused),
  Reset and skill picks (`src/game/party_create_view.cpp`).
* A right-click on an item still tries to identify it first (design.md Items), then shows its info box (identified or
  the refusal).
* `main.cpp`'s `hideTooltip` calls follow (the box hides on release or when the screen changes).
* Tests: a unit test for the info box's state (shown while held, gone on release); the scenarios that `shot` a tooltip
  use a right-click held (`click right`, a hold if the runner lacks one); docs: glossary row (info box), Where is X.

## Play-test

* `bin/game`: hovering a portrait, the spellbook button or an item shows nothing; holding the right button on it shows
  its info, releasing hides it.
* The creation screen: the same for its cards and Accept.
