#ifndef ICON_TEXTURES_H
#define ICON_TEXTURES_H

#include "textures.h"
#include <map>
#include <string>
#include <utility>

// The pictures of one folder by name (the spells' icons, the talk tiles' coin and scroll), group folders included
// (Paths::find), loaded at their first use, in colour and in grey; 0: none. Destroy it before the GL context.
class IconTextures {
  public:
	explicit IconTextures(std::string dir) : dir_(std::move(dir)) {}
	[[nodiscard]] int texture(const std::string& name, bool grey = false);

  private:
	std::string dir_;
	std::map<std::string, Texture> colour_, grey_;
};

#endif
