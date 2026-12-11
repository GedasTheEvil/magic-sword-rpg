#include "portrait_pictures.h"
#include <string>

int PortraitPictures::texture(int portrait, Expression e) {
	const auto key = std::make_pair(portrait, e);
	if (const auto it = textures_.find(key); it != textures_.end())
		return it->second.ID();
	Texture& t = textures_[key];
	const std::string path = MEDIA_DIR + portraitPicture(portrait, e);
	if (t.LoadPNG(path.c_str(), TexFilter::Mipmapped) != 0)
		t.ClampToEdge();
	return t.ID();
}

void loadPortraits(std::array<Texture, PORTRAITS>& portraits) {
	for (size_t i = 0; i < portraits.size(); i++) {
		const std::string path = MEDIA_DIR + portraitPicture(static_cast<int>(i), Expression::Neutral);
		if (portraits[i].LoadPNG(path.c_str(), TexFilter::Mipmapped) != 0)
			portraits[i].ClampToEdge();
	}
}
