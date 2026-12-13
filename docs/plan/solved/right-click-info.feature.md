# Info on right-click only, no hover tooltips (MM6-8)

Status: solved 2026-12-13 (play-tested by the user). Was: implemented 2026-12-13, waiting for the user's play-test. Was: draft 2026-12-13, size M, needs nothing first.

## Idea

The user, 2026-12-13 (refine of character-skills-page): every tooltip goes, info shows only on a right-click, MM6-8's
way. Hovering shows nothing (a hover colour on a button stays).

## Plan

* `ui_draw`'s tooltip becomes an info box shown while the right button is held (MM's: it goes on release), at the
  pointer, the same linen look; the hover timer goes. [ui.md](../../ui.md) and design.md UI say so.
* Every hover tooltip today moves to the right-click: the party bar's portraits (name, class, level, health, mana,
  conditions) and the spellbook button (`src/game/party_hud.cpp`); the character screen's items in the grid and on
  the doll (`CharacterView::hoverTooltip`); the creation screen's portrait, name, class, sex, Accept (why refused),
  Reset and skill picks (`src/game/party_create_view.cpp`).
* A right-click on an item still tries to identify it first (design.md Items), then shows its info box (identified or
  the refusal).
* `main.cpp`'s `hideTooltip` calls follow (the box hides on release or when the screen changes).
* Tests: a unit test for the info box's state (shown while held, gone on release); the scenarios that `shot` a tooltip
  use a right-click held (`click right`, a hold if the runner lacks one); docs: glossary row (info box), Where is X.

## Done

* `ui::info` / `ui::drawInfo` (was `tooltip` / `drawTooltip`); `InfoHold` (`core/ui_layout.h`) replaces the hover
  timer: a right press meant for info holds it, the release, a key or a left click ends it.
* The box sits beside the pointed element (the old tooltip's placement, `infoRect`), not on the pointer itself: it
  then never covers what it describes.
* In the fixed camera, the right button on a portrait or the spellbook button shows info; elsewhere it still looks
  around.
* Scenario commands `press X Y [right]` and `release [right]` (a held button); scenarios `right-click-info`,
  `right-click-info-create`; unit test in `ui_layout_test.cpp`.

## Play-test

* `bin/game`: hovering a portrait, the spellbook button or an item shows nothing; holding the right button on it shows
  its info, releasing hides it.
* The creation screen: the same for its cards and Accept.
