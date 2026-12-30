#ifndef SKILL_INFO_VIEW_H
#define SKILL_INFO_VIEW_H

// A skill's info box (plan skill-info-box, MM8's layout), drawn by the Skills page and a teacher's tiles while the
// right button is held on a skill: over the screen's middle, the gold name, the description, a line per rank in the
// colour of its reach, the bonus. The words: skillInfoBox (rules/skill_info.h); the places: ui::skillInfoLayout.

#include "item_info_view.h"
#include "../rules/skill_info.h"

// In the item info box's fonts and frame, over everything on the 160 x 100 canvas, between shapes; nothing while the
// right button is not held for info.
void drawSkillInfo(ItemInfoFonts& fonts, const SkillInfoBox& box);

#endif
