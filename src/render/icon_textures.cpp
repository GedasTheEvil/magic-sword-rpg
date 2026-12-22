#include "icon_textures.h"

#include "../core/paths.h"
#include <cmath>
#include <cstddef>

namespace {

// Grey by luminance, the alpha kept.
void greyscale(unsigned char* data, int pixels, int components) {
	for (int i = 0; i < pixels; i++) {
		unsigned char* p = data + static_cast<ptrdiff_t>(i) * components;
		const auto y = static_cast<unsigned char>(std::lround(0.299 * p[0] + 0.587 * p[1] + 0.114 * p[2]));
		p[0] = p[1] = p[2] = y;
	}
}

} // namespace

int IconTextures::texture(const std::string& name, bool grey) {
	auto& textures = grey ? grey_ : colour_;
	auto [it, fresh] = textures.try_emplace(name);
	if (fresh) {
		it->second.LoadPNG(Paths::find(dir_, name + ".png").c_str(), TexFilter::Mipmapped, grey ? greyscale : nullptr);
		it->second.ClampToEdge();
	}
	return static_cast<int>(it->second.ID());
}
