#include "portrait_pictures.h"
#include "../core/paths.h"
#include <string>

int PortraitPictures::load(const std::string& picture) {
	if (const auto it = textures_.find(picture); it != textures_.end())
		return it->second.ID();
	Texture& t = textures_[picture];
	const std::string path = MEDIA_DIR + picture;
	if (t.LoadPNG(path.c_str(), TexFilter::Mipmapped) != 0)
		t.ClampToEdge();
	return t.ID();
}

int PortraitPictures::texture(int portrait, Expression e) { return load(portraitPicture(portrait, e)); }

int PortraitPictures::texture(int portrait, IdleFrame f) {
	const int id = load(idlePicture(portrait, f));
	return id != 0 ? id : texture(portrait, Expression::Neutral);
}

void loadPortraits(std::array<Texture, PORTRAITS>& portraits) {
	for (size_t i = 0; i < portraits.size(); i++) {
		const std::string path = MEDIA_DIR + portraitPicture(static_cast<int>(i), Expression::Neutral);
		if (portraits[i].LoadPNG(path.c_str(), TexFilter::Mipmapped) != 0)
			portraits[i].ClampToEdge();
	}
}
