#include "item_icons.h"
#include "../core/paths.h"

int ItemIcons::texture(const ItemRow& item) {
	auto [it, added] = pictures_.try_emplace(item.id);
	if (added) {
		const std::string path = Paths::find(MEDIA_DIR "textures/inventory", item.picture + ".png");
		if (it->second.LoadPNG(path.c_str(), TexFilter::Flat) != 0)
			it->second.ClampToEdge();
	}
	return static_cast<int>(it->second.ID());
}

ui::InfoSigns ItemIcons::signs(const Tables& tables, const ItemRow& item) {
	if (item.signs.empty() || tables.runeSigns.empty())
		return {};
	if (!signsLoaded_) {
		signsLoaded_ = true;
		const std::string path = std::string(MEDIA_DIR) + RUNE_SIGNS_PICTURE;
		if (signs_.LoadPNG(path.c_str(), TexFilter::Mipmapped) != 0)
			signs_.ClampToEdge();
	}
	ui::InfoSigns out;
	out.texture = signs_.ID();
	out.columns = RUNE_SIGN_COLUMNS;
	out.rows = (static_cast<int>(tables.runeSigns.size()) + RUNE_SIGN_COLUMNS - 1) / RUNE_SIGN_COLUMNS;
	for (const RuneMark& mark : item.signs)
		if (const int cell = tables.runeSign(mark.id); cell >= 0)
			out.signs.push_back({cell, mark.big});
	return out;
}

void ItemIcons::draw(const ItemRow& item, const ui::Rect& r, float alpha) {
	if (const int id = texture(item); id != 0)
		ui::texturedRect(r, id, {1.f, 1.f, 1.f}, 0, 0, 1, 1, alpha);
	else
		ui::field(r, alpha);
}

void ItemIcons::unknownMark(const ui::Rect& r, Font& small) {
	const float side = 2.2f;
	const ui::Rect mark = {r.x + r.w - side - 0.2f, r.y + r.h - side - 0.2f, side, side};
	ui::fillRect(mark, ui::LINEN, ui::LINEN_SHADE, 1.f); // light on every skin: a mark must catch the eye
	ui::strokeRect(mark, ui::WOOD_LIGHT, 1.f, 1.f);
	ui::beginText();
	ui::textCenteredIn(small, mark, "?", ui::ORNAMENT_RED, 1.f);
	ui::beginShapes();
}
