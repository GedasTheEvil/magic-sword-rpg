# Paper doll: body armour hides the left hand

Status: draft 2026-12-31, size S, needs nothing first.

The user, 2026-12-31, with a screenshot (`docs/plan/screenshots/armor-hides-left-hand.png`, not in git): the armour hides
the left hand. The user's possible fix: the left hand as a cropped copy of the existing figure, a layer above the armour,
below the weapon or shield. Then, the same day: the left hand should look like it grips a second weapon too, as the right
one does. So the fist goes over an off-hand weapon, under a shield.

## Repro

1. A character with any body armour, no gloves, nothing in the off hand; open the character screen (I).

Seen with the pictures laid over each other: all six body armours do it (`leather_armour`, `fur_armour`, `mail_hauberk`,
`plate_armour`, `knights_plate`, `leitis_armour`).

## Expected

The whole left fist in front of the armour, as on the bare figure.

## Actual

Only a stump of the wrist shows, with plate and Leitis armour nothing: the fist is part of `figure.png`, and the armour is
drawn over it (`dollLayers`, `src/rules/character_screen.cpp`). The right fist has its own layer (`DollPart::Fist`,
`hand.png`), the left has none. With leather gloves it looks right: their picture has both hands and comes after the armour.

## Plan

* Pictures: `media/textures/doll/<n>/hand_left.png`, whole frame, for the 24 portraits: `figure.png` cropped by a mask. The
  fist stands at the same place on every figure, so one mask should do: the left fist alone rendered once
  (`right_hand` in `tools/blender/models/paper_doll.py` made to take a side, `W["handL"]`), its alpha the mask. Not the
  gloves' picture as the mask: it is thicker than the hand and would take the tunic's edge along. No figure is rendered
  again. If the one mask does not fit a figure, render `hand_left_<n>` for it as the right fist is.
* `tools/paper_doll.py` makes the crops, also after a figure is rendered again, or they go stale; its `FULL_SET` sheet
  shows the layer.
* `DollPart::LeftFist` in `dollLayers`, at most once, its place by the off hand:
  * a weapon there (a row whose slot is not `OffHand`): right after the weapon, with or without armour, as the right fist
    after the main hand's;
  * a shield or nothing there: right after the body armour, only with one worn; so below the gloves, the belt, the shield.
  Not an item: `dollItemAt` passes it by, a click there takes the item under it.
* Gloves with an off-hand weapon: the bare fist would cover the glove, so the gloved left fist goes over it, as
  `glovedFist` does on the right: `media/textures/doll/leather_gloves/hand_left.png`, rendered (`gloves(fist=True)` made to
  take a side). In the place after the armour none is needed: the gloves' own picture covers the fist.
* `CharacterView::dollTexture` and `glovedFist` load the left ones (`src/game/character_view.cpp`).
* The weapon's grip must run through the left fist: it is the right hand's picture moved by `OFF_HAND_X`, `OFF_HAND_Y`.
  Check on a shot, correct the two numbers if it is off.
* Update the comments on the layer order (`character_screen.h`, `character_view.h`, `paper_doll.py`) and items.md if it
  names the layers.

## Fixed when

* Unit test naming the plan (`tests/unit/character_screen_test.cpp`): with armour the left fist comes after Body and before
  Hands and OffHand; without armour no such layer (the bare doll stays one layer); with an off-hand weapon it comes right after OffHand, with
  and without armour, and only once; with a shield before it. A click on the fist takes the item under it. The
  present order test gets the new layer.
* Every portrait folder and `leather_gloves` has a `hand_left.png` (test or `tools/media_check.py`).
* A contact sheet looked at: the six armours, on light and dark skin (portrait 3), no tunic edge round the fist, a clean
  wrist at the plate's cuff.

## Play-test

* Character screen, each body armour without gloves: the left fist is whole, in front of the armour.
* Then with gloves, with a shield: each lies over the fist.
* With a second weapon: the left fist closes round its grip as the right one does, bare and gloved, with and without armour.
