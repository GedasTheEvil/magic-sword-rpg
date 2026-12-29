#include "storage_view.h"
#include "item_grid_view.h"
#include "../render/gl/gl_includes.h"
#include "../render/ui_draw.h"
#include "../world/item_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <set>
#include <string>
#include <utility>

using ui::Rect;

StorageScreen::StorageScreen(
	const Tables& tables,
	const PartyTables& partyTables,
	GameState& game,
	const ActionSounds& sounds,
	std::function<void(int)> select
)
	: tables_(tables), partyTables_(partyTables), game_(game), sounds_(sounds), select_(std::move(select)) {}

void StorageScreen::open() {
	ui::releaseInfo();
	open_ = true;
}

void StorageScreen::close() {
	drag_.putBack(game_.party);
	open_ = false;
}

int StorageScreen::member() const { return std::max(game_.selected, 0); }

std::vector<script::Tile> StorageScreen::tiles(int windowW, int windowH) const {
	std::vector<script::Tile> out;
	if (!open_)
		return out;
	out.push_back(screenTile("Exit", {"exit"}, layout_.exit, windowW, windowH));
	const auto add = [&](const Rect& grid, const InventoryGrid& items, const std::string& where) {
		std::set<std::string> named; // of two alike the first: a name means one
		for (const PlacedItem& p : items.items())
			if (named.insert(p.item.id).second)
				out.push_back(screenTile(
					itemName(tables_, p.item),
					{where + p.item.id},
					gridRect(grid, layout_.cell, p.x, p.y, p.cells),
					windowW,
					windowH
				));
	};
	add(layout_.chest, game_.party.fort.storage, "chest:");
	add(layout_.pack, game_.party.members[static_cast<size_t>(member())].inventory, "pack:");
	return out;
}

void StorageScreen::choose(int wanted) {
	drag_.putBack(game_.party); // out of the pack that goes from view
	select_(wanted);
}

void StorageScreen::leftDown(const SDL_Event& event, const ScreenContext& c) {
	const ui::Point bar = c.barPoint(event.button.x, event.button.y);
	const ui::Point p = c.screenPoint(event.button.x, event.button.y);
	ui::releaseInfo();
	if (const int slot = ui::portraitAt(c.barLayout(), bar.x, bar.y); slot >= 0)
		choose(slot);
	else if (layout_.exit.contains(p.x, p.y))
		close();
	else if (drag_.press(layout_, game_.party, member(), p.x, p.y))
		sounds_.play({ActionEvent::Kind::PickUp});
}

void StorageScreen::leftUp(const SDL_Event& event, const ScreenContext& c) {
	const ui::Point bar = c.barPoint(event.button.x, event.button.y);
	const ui::Point p = c.screenPoint(event.button.x, event.button.y);
	const int portrait = ui::portraitAt(c.barLayout(), bar.x, bar.y);
	const StorageAct act = drag_.release(layout_, tables_, game_.party, p.x, p.y, portrait);
	if (!act.text.empty())
		ui::message(act.text);
	sounds_.play(act.event);
}

bool StorageScreen::handle(const SDL_Event& event, ScreenContext& c) {
	if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
		const SDL_Scancode key = event.key.scancode;
		if (key == SDL_SCANCODE_ESCAPE)
			close();
		else if (key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_4)
			choose(static_cast<int>(key - SDL_SCANCODE_1));
	} else if (event.type == SDL_EVENT_MOUSE_MOTION) {
		const ui::Point p = c.screenPoint(event.motion.x, event.motion.y);
		drag_.move(p.x, p.y);
	} else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT)
		leftDown(event, c);
	else if (event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.button == SDL_BUTTON_LEFT)
		leftUp(event, c);
	else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_RIGHT && !drag_.held())
		ui::holdInfo();
	return true;
}

void StorageScreen::drawGrid(
	const Rect& grid,
	const InventoryGrid& items,
	bool chest,
	const ScreenContext& c,
	bool pointed
) {
	const ui::Point p = c.screenPoint(c.mouse.x, c.mouse.y);
	const HeldItem* held = drag_.held() ? &*drag_.held() : nullptr;
	const ItemGridFrame frame{grid, layout_.cell, held, c.pointerAt().has_value(), p.x, p.y};
	if (const auto to = drag_.over(layout_, p.x, p.y); to && frame.pointer && to->chest == chest)
		drawDropCells(gridRect(grid, layout_.cell, to->x, to->y, held->cells), items.fits(to->x, to->y, held->cells));
	for (const PlacedItem& placed : items.items())
		drawGridItem(frame, icons_, small_, placed, tables_.item(placed.item.id), chest);
	if (!pointed)
		return;
	const auto cell = gridCellAt(grid, layout_.cell, p.x, p.y);
	const PlacedItem* under = cell ? items.at(cell->first, cell->second) : nullptr;
	if (const ItemRow* row = under != nullptr ? tables_.item(under->item.id) : nullptr) {
		const Character& who = game_.party.members[static_cast<size_t>(member())];
		const ItemInfoBox box = itemInfoBox(tables_, partyTables_, under->item, &who, game_.time.minutes);
		drawItemInfo(infoFonts_, icons_, pictures_, tables_, *row, under->item.broken, box);
	}
}

void StorageScreen::draw(const ScreenContext& c) {
	ui::ensureScreenFonts(title_, heading_, body_, small_, 6.f, fontGeneration_);
	glDisable(GL_DEPTH_TEST);
	ui::beginCanvas(ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, c.resX, c.resY));
	ui::beginShapes();
	ui::chestPicture(layout_.picture);
	if (!ui::gridPicture(layout_.pack)) {
		ui::field(layout_.pack, 1.f);
		ui::strokeRect(layout_.pack, ui::WOOD_LIGHT, 1.f, 1.f);
	}
	const Character& who = game_.party.members[static_cast<size_t>(member())];
	const ui::Point p = c.screenPoint(c.mouse.x, c.mouse.y);
	const bool pointed = c.pointerAt().has_value() && !drag_.held();
	const Rect exit = ui::tile(layout_.exit, ui::TileStyle::Linen, pointed && layout_.exit.contains(p.x, p.y), false);
	ui::field(layout_.title, 0.92f);
	ui::beginText();
	ui::textCenteredIn(heading_, exit, "Exit", ui::palette().ink);
	ui::textCenteredIn(heading_, layout_.title, (who.name + "'s pack").c_str(), ui::palette().ink);
	ui::beginShapes();
	drawGrid(layout_.chest, game_.party.fort.storage, true, c, pointed);
	drawGrid(layout_.pack, who.inventory, false, c, pointed);
	if (drag_.held() && c.pointerAt())
		if (const ItemRow* row = tables_.item(drag_.held()->item.id))
			drawHeldItem({layout_.pack, layout_.cell, &*drag_.held(), true, p.x, p.y}, icons_, *row);
	ui::endScreen();
}
