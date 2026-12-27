#include "item_icons.h"
#include "../core/paths.h"
#include "../world/item_row.h"
#include "../world/rule_names.h"
#include "../world/tables.h"
#include <format>

int ItemIcons::load(const std::string& path) {
	auto [it, added] = pictures_.try_emplace(path);
	if (added && it->second.LoadPNG(path.c_str(), TexFilter::Flat) != 0)
		it->second.ClampToEdge();
	return static_cast<int>(it->second.ID());
}

int ItemIcons::texture(const ItemRow& item) { return load(itemPictureFile(item, MEDIA_DIR)); }

int ItemIcons::gridTexture(const ItemRow& item) {
	auto [it, added] = gridFiles_.try_emplace(item.id);
	if (added)
		it->second = itemGridPictureFile(item, MEDIA_DIR);
	return load(it->second);
}

ui::InfoSigns ItemIcons::signs(const Tables& tables, const ItemRow& item) {
	ui::InfoSigns out;
	for (const RuneMark& mark : item.signs) {
		if (tables.runeSign(mark.id) < 0)
			continue;
		auto [it, added] = signs_.try_emplace(mark.id);
		if (added) {
			const std::string path = std::format("{}{}/{}.png", MEDIA_DIR, RUNE_SIGNS_FOLDER, mark.id);
			if (it->second.LoadPNG(path.c_str(), TexFilter::Mipmapped) != 0)
				it->second.ClampToEdge();
		}
		if (const int id = static_cast<int>(it->second.ID()); id != 0)
			out.signs.push_back({id, mark.big});
	}
	return out;
}

void ItemIcons::draw(const ItemRow& item, const ui::Rect& r, float alpha, ui::Color tint) {
	if (const int id = gridTexture(item); id != 0)
		ui::texturedRect(r, id, tint, 0, 0, 1, 1, alpha);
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

void ItemIcons::coatMark(const ui::Rect& r, const Coat& coat) {
	ui::Color colour{0.75f, 0.75f, 0.78f};
	switch (coat.type) {
	case DamageType::Fire:
		colour = {0.95f, 0.38f, 0.10f};
		break;
	case DamageType::Air:
		colour = {0.60f, 0.82f, 1.f};
		break;
	case DamageType::Water:
		colour = {0.18f, 0.45f, 0.95f};
		break;
	case DamageType::Earth:
		colour = {0.62f, 0.44f, 0.22f};
		break;
	case DamageType::Poison:
		colour = {0.58f, 0.80f, 0.12f};
		break;
	case DamageType::Body:
		colour = {0.66f, 0.36f, 0.90f};
		break;
	default:
		break;
	}
	if (coat.drain) // the Wasting oil's dark rose (plan alchemy-elements)
		colour = {0.72f, 0.16f, 0.32f};
	const auto drop = [&](float radius, const ui::Color& c) { // y up: its tip on top
		const float x = r.x + 1.4f, y = r.y + r.h - 2.2f;
		ui::disc(x, y, radius, radius, c, 1.f);
		ui::triangle(
			x - radius * 0.9f,
			y + radius * 0.4f,
			x + radius * 0.9f,
			y + radius * 0.4f,
			x,
			y + radius * 2.2f,
			c,
			1.f
		);
	};
	drop(1.f, ui::WOOD); // a dark rim: the drop reads on any picture
	drop(0.72f, colour);
}
