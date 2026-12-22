#ifndef PORTRAIT_PICTURES_H
#define PORTRAIT_PICTURES_H

// The portraits' pictures (plan portraits): one texture a portrait and expression or idle frame, loaded at its first
// use (media/textures/portraits/<portrait>/<expression>.png, tools/portraits.py). Destroy it before the GL context.

#include "../render/textures.h"
#include "../rules/portrait.h"
#include <array>
#include <map>
#include <string>

class PortraitPictures {
  public:
	// The texture's id, 0 when the picture is missing (the caller draws a field instead).
	int texture(int portrait, Expression e);
	// An idle frame's (plan living-portraits); the neutral face's when it is missing.
	int texture(int portrait, IdleFrame f);

  private:
	std::map<std::string, Texture> textures_; // by the picture's path
	int load(const std::string& picture);
};

// Loads every portrait's neutral face, by Character::portrait (the creation screen's; a missing one keeps its texture
// empty: drawn as a plain field).
void loadPortraits(std::array<Texture, PORTRAITS>& portraits);

#endif
