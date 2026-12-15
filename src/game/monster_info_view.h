#ifndef MONSTER_INFO_VIEW_H
#define MONSTER_INFO_VIEW_H

// The monster info box (plan monster-info, MM8's): drawn over the view while the right button is held on a monster or
// a villager. Its text (src/rules/monster_info.h) and layout (ui::monsterInfoLayout) are GL-free; here the panel, the
// health bar, the text and the picture: the monster's own model drawn live in the dark square, turning slowly.

#include "../render/font.h"
#include "../rules/monster_info.h"
#include <functional>

class MonsterInfoView {
  public:
	// Draws the model at unit size at the origin, turned yawDeg from facing the viewer; false: nothing drawn.
	using Picture = std::function<bool(float yawDeg)>;
	// In a w x h window (pixels); nowMs turns the picture.
	void draw(const MonsterInfo& info, const Picture& picture, int w, int h, int nowMs);

  private:
	Font title_, heading_, body_, small_;
	int fontGeneration_ = -1;
};

#endif
