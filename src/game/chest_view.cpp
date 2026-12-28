#include "chest_view.h"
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

ChestScreen::ChestScreen(
	const Tables& tables,
	const PartyTables& partyTables,
	GameState& game,
	const ActionSounds& sounds,
	std::function<void(int)> select,
	std::function<void()> coins
)
	: tables_(tables), partyTables_(partyTables), game_(game), sounds_(sounds), select_(std::move(select)),
	  coins_(std::move(coins)) {}

ChestOpener ChestScreen::opener() const {
	return {tables_, partyTables_, game_.party, game_.selected, game_.fight.rng(), [this](const ItemRow& item) {
				return pictures_.cells(item);
			}};
}

void ChestScreen::open(int chest) {
	ui::releaseInfo();
	inside_.open(chest, game_.chests, opener());
}

int ChestScreen::gold() const { return isOpen() ? game_.chests.inside(static_cast<size_t>(inside_.chest())).gold : -1; }

int ChestScreen::items() const {
	return isOpen() ? static_cast<int>(game_.chests.inside(static_cast<size_t>(inside_.chest())).items.size()) : -1;
}

std::vector<script::Tile> ChestScreen::tiles(int windowW, int windowH) const {
	std::vector<script::Tile> out;
	if (!isOpen())
		return out;
	out.push_back(screenTile("Exit", {"exit"}, layout_.exit, windowW, windowH));
	std::set<std::string> named; // of two alike the first: a name means one
	for (const PlacedItem& p : inside_.grid().items())
		if (named.insert(p.item.id).second)
			out.push_back(screenTile(
				isGold(p.item) ? "Gold" : itemName(tables_, p.item),
				{p.item.id, "item:" + p.item.id},
				gridRect(layout_.grid, layout_.cell, p.x, p.y, p.cells),
				windowW,
				windowH
			));
	return out;
}

void ChestScreen::tell(const ChestAct& act) {
	if (!act.text.empty())
		ui::message(act.text);
	if (act.coins)
		coins_();
	sounds_.play(act.event);
	if (act.close)
		close();
}

void ChestScreen::key(SDL_Scancode key) {
	if (key == SDL_SCANCODE_ESCAPE)
		close();
	else if (key == SDL_SCANCODE_SPACE)
		tell(inside_.takeAll(game_.chests, opener()));
	else if (key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_4)
		select_(static_cast<int>(key - SDL_SCANCODE_1));
}

void ChestScreen::leftDown(const SDL_Event& event, const ScreenContext& c) {
	const ui::Point bar = c.barPoint(event.button.x, event.button.y);
	const ui::Point p = c.screenPoint(event.button.x, event.button.y);
	ui::releaseInfo();
	if (const int slot = ui::portraitAt(c.barLayout(), bar.x, bar.y); slot >= 0)
		select_(slot);
	else if (layout_.exit.contains(p.x, p.y))
		close();
	else if (inside_.press(layout_, p.x, p.y))
		sounds_.play({ActionEvent::Kind::PickUp});
}

bool ChestScreen::handle(const SDL_Event& event, ScreenContext& c) {
	if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
		key(event.key.scancode);
	else if (event.type == SDL_EVENT_MOUSE_MOTION) {
		const ui::Point p = c.screenPoint(event.motion.x, event.motion.y);
		inside_.move(p.x, p.y);
	} else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT)
		leftDown(event, c);
	else if (event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.button == SDL_BUTTON_LEFT) {
		const ui::Point bar = c.barPoint(event.button.x, event.button.y);
		const ui::Point p = c.screenPoint(event.button.x, event.button.y);
		const int portrait = ui::portraitAt(c.barLayout(), bar.x, bar.y);
		tell(inside_.release(layout_, p.x, p.y, portrait, game_.chests, opener()));
	} else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_RIGHT &&
			   !inside_.held()) {
		const ui::Point p = c.screenPoint(event.button.x, event.button.y);
		if (const std::string text = inside_.identify(layout_, p.x, p.y, game_.chests, opener()); !text.empty())
			ui::message(text);
		ui::holdInfo();
	}
	return true;
}

// The gold's amount at the heap's bottom right, light on dark on every skin.
void ChestScreen::drawAmount(const Rect& r, int amount) {
	const std::string text = std::to_string(amount);
	const float w = small_.TextWidth(text.c_str()) + 1.2f, h = 2.9f;
	const Rect label = {r.x + r.w - w - 0.2f, r.y + 0.2f, w, h};
	ui::fillRect(label, ui::BLACK, ui::BLACK, 0.65f);
	ui::beginText();
	ui::textCenteredIn(small_, label, text.c_str(), ui::LINEN);
	ui::beginShapes();
}

void ChestScreen::drawInfo(const Item& item) {
	const Character& who = game_.party.members[static_cast<size_t>(std::max(game_.selected, 0))];
	const ItemRow* row = chestRow(tables_, item);
	if (row == nullptr)
		return;
	const ItemInfoBox box = isGold(item) ? goldInfo(partyTables_, game_.party, item.amount)
										 : itemInfoBox(tables_, partyTables_, item, &who, game_.time.minutes);
	drawItemInfo(infoFonts_, icons_, pictures_, tables_, *row, item.broken, box);
}

void ChestScreen::draw(const ScreenContext& c) {
	ui::ensureScreenFonts(title_, heading_, body_, small_, 6.f, fontGeneration_);
	glDisable(GL_DEPTH_TEST);
	ui::beginCanvas(ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, c.resX, c.resY));
	ui::beginShapes();
	ui::chestPicture(layout_.picture);

	const ui::Point p = c.screenPoint(c.mouse.x, c.mouse.y);
	const HeldItem* held = inside_.held() ? &*inside_.held() : nullptr;
	const ItemGridFrame frame{layout_.grid, layout_.cell, held, c.pointerAt().has_value(), p.x, p.y};
	if (held != nullptr && frame.pointer) {
		const ChestDrop to = chestDrop(layout_, *held, p.x, p.y, -1, inside_.travelled());
		if (to.on == ChestDropOn::Grid)
			drawDropCells(
				gridRect(layout_.grid, layout_.cell, to.x, to.y, held->cells),
				inside_.grid().fits(to.x, to.y, held->cells)
			);
	}
	for (const PlacedItem& placed : inside_.grid().items()) {
		drawGridItem(frame, icons_, small_, placed, chestRow(tables_, placed.item), true);
		if (isGold(placed.item))
			drawAmount(gridRect(layout_.grid, layout_.cell, placed.x, placed.y, placed.cells), placed.item.amount);
	}

	const bool pointed = frame.pointer && held == nullptr;
	const Rect exit = ui::tile(layout_.exit, ui::TileStyle::Linen, pointed && layout_.exit.contains(p.x, p.y), false);
	ui::field(layout_.hint, 0.92f);
	ui::beginText();
	ui::textCenteredIn(heading_, exit, "Exit", ui::palette().ink);
	ui::textCenteredIn(small_, layout_.hint, "Space: take all", ui::palette().ink);
	ui::beginShapes();

	if (pointed)
		if (const auto cell = gridCellAt(layout_.grid, layout_.cell, p.x, p.y))
			if (const PlacedItem* placed = inside_.grid().at(cell->first, cell->second))
				drawInfo(placed->item);
	if (held != nullptr && frame.pointer)
		if (const ItemRow* row = chestRow(tables_, held->item))
			drawHeldItem(frame, icons_, *row);
	ui::endScreen();
}
