#ifndef PORTRAIT_PICTURES_H
#define PORTRAIT_PICTURES_H

// The portraits' pictures (plan portraits): one texture a portrait and expression, loaded at its first use
// (media/textures/portraits/<portrait>/<expression>.png, tools/portraits.py). Destroy it before the GL context.

#include "../render/textures.h"
#include "../rules/portrait.h"
#include <array>
#include <map>
#include <utility>

class PortraitPictures {
  public:
	// The texture's id, 0 when the picture is missing (the caller draws a field instead).
	int texture(int portrait, Expression e);

  private:
	std::map<std::pair<int, Expression>, Texture> textures_;
};

// Loads every portrait's neutral face, by Character::portrait (the creation screen's; a missing one keeps its texture
// empty: drawn as a plain field).
void loadPortraits(std::array<Texture, PORTRAITS>& portraits);

#endif
