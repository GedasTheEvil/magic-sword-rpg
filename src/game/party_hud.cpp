#include "party_hud.h"
#include "../rules/hirelings.h"
#include "../rules/turn_mode.h"
#include "../render/gl/gl_includes.h"
#include "../world/daylight.h"
#include "../world/item_row.h"
#include "../world/monster_row.h"
#include "../world/people_row.h"
#include "../world/rule_names.h"
#include "../world/spell_row.h"
#include "../rules/class_row.h"
#include "../rules/party_tables.h"
#include "../world/tables.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <numbers>
#include <ranges>
#include <string>
#include <string_view>

namespace {

using ui::Color;
using ui::Rect;

constexpr float RECOVERING_TINT = 0.45f; // a recovering character's portrait (plan monster-combat)
constexpr float ACTED_FLASH_MS = 400.f; // the acting one's frame flashes this long

// The minimap's colour of a tone (MapTone's order).
constexpr std::array<Color, 11> TONE_COLOURS = {{
	{0.20f, 0.17f, 0.14f}, // none: off the map
	{0.42f, 0.58f, 0.28f}, // grass
	{0.53f, 0.41f, 0.26f}, // dirt
	{0.84f, 0.77f, 0.55f}, // sand
	{0.68f, 0.62f, 0.51f}, // road
	{0.52f, 0.51f, 0.49f}, // rock
	{0.46f, 0.41f, 0.32f}, // lakebed
	{0.47f, 0.35f, 0.22f}, // field
	{0.33f, 0.30f, 0.18f}, // forest
	{0.38f, 0.46f, 0.20f}, // moss
	{0.24f, 0.44f, 0.68f}, // water
}};
constexpr Color DECOR_DOT = {0.16f, 0.30f, 0.12f};
// Far Sight's (plan far-sight-dot-colours): enemies, friends, the dead; from expert items; from master traps and
// chests.
constexpr Color MONSTER_DOT = {0.85f, 0.08f, 0.05f};
constexpr Color PEACEFUL_DOT = {0.55f, 0.95f, 0.45f};
constexpr Color CORPSE_DOT = {0.95f, 0.85f, 0.2f};
constexpr Color ITEM_DOT = {0.1f, 0.2f, 0.9f}; // deep: it must read on the water
constexpr Color TRAP_DOT = {0.55f, 0.85f, 1.f};
constexpr float BUFF_ICON = 5.f; // a party buff's icon over the view, canvas units
// The clock's dial (plan time-of-day).
constexpr Color SUN_DOT = {1.f, 0.86f, 0.42f}, MOON_DOT = {0.86f, 0.88f, 0.95f};
constexpr Color GROUND_TOP = {0.24f, 0.32f, 0.15f}, GROUND_LOW = {0.17f, 0.24f, 0.1f};
// The sundial (plan calendar): a pale stone slab, its cut lines, the metal style, its shadow; the night's tint.
constexpr Color STONE_TOP = {0.86f, 0.86f, 0.83f}, STONE_SIDE = {0.62f, 0.62f, 0.6f}, STONE_CUT = {0.6f, 0.6f, 0.58f};
constexpr Color STONE_TEXT = {0.2f, 0.2f, 0.2f};
constexpr float VIEW_DEG = 35.f; // the dial's north on screen, clockwise from straight up
constexpr Color STYLE = {0.62f, 0.63f, 0.66f}, STYLE_EDGE = {0.85f, 0.86f, 0.88f};
constexpr Color SHADOW = {0.25f, 0.25f, 0.28f};
constexpr Color NIGHT_TINT = {0.16f, 0.2f, 0.32f};

// A vertical bar filled from the bottom to `ratio`.
void meter(const Rect& r, float ratio, Color c) {
	ui::fillRect(r, ui::BAR_EMPTY, ui::BAR_EMPTY, 0.9f);
	const float h = r.h * std::clamp(ratio, 0.f, 1.f);
	if (h > 0.f)
		ui::fillRect({r.x, r.y, r.w, h}, ui::mix(c, ui::ORNAMENT_WHITE, 0.25f), c, 1.f);
	ui::strokeRect(r, ui::WOOD, 1.f, 1.f);
}

float ratio(int value, int max) { return max > 0 ? static_cast<float>(value) / static_cast<float>(max) : 0.f; }

// The info box of a portrait: name, class and level, health, mana, every condition set, its buffs (plan
// magic-normal-spells).
std::string portraitText(const PartyTables& tables, const Tables* data, const Character& c) {
	const ClassRow* row = tables.classRow(c.classId);
	std::string text =
		std::format("{}, {} level {}", c.name, row != nullptr ? className(*row, c.sex) : c.classId, c.level);
	text += std::format("\nHealth {} / {}", c.health, c.healthMax);
	if (c.manaMax > 0)
		text += std::format("\nMana {} / {}", c.mana, c.manaMax);
	std::string conditions;
	for (int i = 1; i < CONDITIONS; i++)
		if (c.conditions.test(static_cast<size_t>(i)))
			conditions += (conditions.empty() ? "" : ", ") + tables.condition(static_cast<Condition>(i)).name;
	text += "\n" + (conditions.empty() ? tables.condition(Condition::Good).name : conditions);
	std::string buffs;
	for (const Buff& b : c.buffs)
		if (const std::string name = data != nullptr ? buffName(*data, b) : std::string{}; !name.empty())
			buffs += (buffs.empty() ? "" : ", ") + name;
	if (!buffs.empty())
		text += "\n" + buffs;
	return text;
}

// The zoom column's part under a point (plan minimap-zoom); null: none.
const Rect* zoomPart(const ui::PartyBarLayout& layout, float x, float y) {
	for (const Rect* r : {&layout.zoomGlass, &layout.zoomIn, &layout.zoomOut})
		if (r->contains(x, y))
			return r;
	return nullptr;
}

std::string zoomText(const ui::PartyBarLayout& layout, const Rect& part, bool zooms) {
	const std::string text = part == layout.zoomIn	  ? "Zoom in (+)"
							 : part == layout.zoomOut ? "Zoom out (-)"
													  : "The minimap's zoom (+ and -)";
	return zooms ? text : text + "\nNeeds cartography";
}

} // namespace

// ---- the minimap's picture ----

bool MinimapView::fresh(int step, float x, float z) const {
	const float cell = area.metres / static_cast<float>(area.cells);
	return !tones.empty() && area.metres == MINIMAP_STEPS[static_cast<size_t>(step)].metres &&
		   std::abs(x - area.x) < cell && std::abs(z - area.z) < cell;
}

void MinimapView::dropUnseen(const ExploredGrid* seen) {
	if (seen == nullptr)
		return;
	blankUnseen(tones, area, *seen);
	std::erase_if(shownDecor, [&](const ui::Point& p) { return !minimapShows(area, *seen, p.x, p.y); });
}

void MinimapView::follow(const Region& region, const ExploredGrid* seen, int step, float x, float z) {
	if (fresh(step, x, z))
		return;
	area = minimapArea(step, x, z);
	tones = minimapTones(region, area);
	shownDecor = decor;
	dropUnseen(seen);
}

void MinimapView::follow(
	const IndoorMap& map,
	const Tables& tables,
	const ExploredGrid* seen,
	int step,
	float x,
	float z,
	float feet
) {
	if (fresh(step, x, z))
		return;
	area = minimapArea(step, x, z);
	tones = minimapTones(map, tables, area, feet);
	const std::vector<bool> hidden = hiddenSectors(map);
	shownDecor.clear();
	for (const ui::Point& p : decor) {
		bool shown = true;
		for (size_t i = 0; i < map.sectors.size() && shown; i++)
			shown = !hidden[i] || !map.sectors[i].contains(p.x, p.y);
		if (shown)
			shownDecor.push_back(p);
	}
	dropUnseen(seen);
}

// ---- the bar ----

void PartyHud::load() {
	loaded_ = true;
	conditionIcons_.LoadPNG(MEDIA_DIR "textures/ui/conditions.png", TexFilter::Flat);
	conditionIcons_.ClampToEdge();
}

void PartyHud::draw(const PartyHudFrame& frame, int resX, int resY, int now) {
	if (!loaded_)
		load();
	ui::ensureScreenFonts(title_, heading_, body_, small_, 8.f, fontGeneration_);
	glDisable(GL_DEPTH_TEST);
	const float canvasW = ui::beginSquareCanvas(ui::hudCanvasH(), resX, resY);
	const float canvasH = ui::hudCanvasH();
	const ui::PartyBarLayout layout = ui::partyBar(canvasW);

	ui::beginShapes();
	if (frame.glare > 0.004f) // the sun's glare washes the view (plan weather-sunlight)
		ui::fillRect(
			{0.f, layout.bar.h, canvasW, canvasH - layout.bar.h},
			frame.glareColour,
			frame.glareColour,
			frame.glare
		);
	if (frame.fade > 0.f) // the whole party down (plan monster-combat): the view goes black
		ui::fillRect(
			{0.f, layout.bar.h, canvasW, canvasH - layout.bar.h},
			{0.f, 0.f, 0.f},
			{0.f, 0.f, 0.f},
			frame.fade
		);
	if (frame.crosshair) { // free look: what a click attacks (plan monster-combat)
		constexpr float ARM = 1.2f;
		ui::line(
			canvasW / 2.f - ARM,
			canvasH / 2.f,
			canvasW / 2.f + ARM,
			canvasH / 2.f,
			ui::ORNAMENT_WHITE,
			0.8f,
			1.5f
		);
		ui::line(
			canvasW / 2.f,
			canvasH / 2.f - ARM,
			canvasW / 2.f,
			canvasH / 2.f + ARM,
			ui::ORNAMENT_WHITE,
			0.8f,
			1.5f
		);
	}
	ui::panelFill(layout.bar, 1.f);
	ui::ornamentBand(layout.band);
	ui::line(0.f, layout.bar.h, canvasW, layout.bar.h, ui::WOOD, 1.f, 2.f);
	updateIdle(frame, now);
	for (int i = 0; i < ui::PARTY_SLOTS; i++)
		portrait(frame, layout.slots[i], i, now);
	hirelings(layout, frame);
	barButton(layout.spellbook, "spellbook", "C", frame.spellbook, frame);
	barButton(layout.notes, "notes", "N", frame.notes, frame); // plan party-notes
	compass(layout.compass, frame.game->cam.yawDeg);
	minimap(layout.minimap, frame);
	zoom(layout, frame);
	counts(layout, frame);
	sundial(layout, frame);
	messageLine(layout.message, now);
	if (!frame.banner.empty())
		banner(layout.message, frame.banner, frame.steps);
	if (frame.pointer && !frame.screenInfo) {
		const int hovered = ui::portraitAt(layout, frame.pointerX, frame.pointerY);
		if (hovered >= 0)
			ui::info(
				layout.slots[hovered].face,
				portraitText(*frame.tables, frame.data, frame.game->party.members[static_cast<size_t>(hovered)])
			);
		else if (layout.spellbook.contains(frame.pointerX, frame.pointerY))
			ui::info(layout.spellbook, "Spellbook (C)");
		else if (layout.notes.contains(frame.pointerX, frame.pointerY))
			ui::info(layout.notes, "Notes (N)");
		else if (layout.minimap.contains(frame.pointerX, frame.pointerY))
			ui::info(layout.minimap, "Map (M)");
		else if (const Rect* part = zoomPart(layout, frame.pointerX, frame.pointerY); part != nullptr)
			ui::info(*part, zoomText(layout, *part, frame.zooms));
		else if (layout.food.contains(frame.pointerX, frame.pointerY)) {
			const int days = frame.game->party.food;
			ui::info(layout.food, std::format("Food: {} day{}", days, days == 1 ? "" : "s"));
		} else if (layout.gold.contains(frame.pointerX, frame.pointerY))
			ui::info(layout.gold, std::format("Gold: {}", frame.game->party.gold));
		else if (layout.dial.contains(frame.pointerX, frame.pointerY))
			ui::info(
				layout.dial,
				frame.months != nullptr && frame.weekdays != nullptr
					? timeText(*frame.months, *frame.weekdays, frame.game->time, frame.calendar) + "\nRest (R)"
					: frame.game->time.clockText()
			);
		else if (!frame.look.empty())
			ui::info({frame.pointerX - 1.f, frame.pointerY - 1.f, 2.f, 2.f}, frame.look);
	}
	if (!frame.screenInfo)
		buffs(frame, canvasW);
	if (!frame.screenInfo) // one drawInfo a frame: the screen's
		ui::drawInfo(small_, {0.f, 0.f, canvasW, canvasH});
	ui::endScreen();
}

// The neutral faces' blinks, glances, head rolls and yawns (plan living-portraits).
void PartyHud::updateIdle(const PartyHudFrame& frame, int now) {
	const GameState& g = *frame.game;
	std::array<Expression, PARTY_SIZE> faces{};
	for (int i = 0; i < PARTY_SIZE; i++)
		faces[static_cast<size_t>(i)] = g.hurtFaces
											.expression(*frame.tables, g.party.members[static_cast<size_t>(i)], i, now);
	idle_.update(faces, yawnsMore(g.time.hour()), now);
}

void PartyHud::portrait(const PartyHudFrame& frame, const ui::PortraitSlot& slot, int member, int now) {
	const PartyTables& tables = *frame.tables;
	const Character& c = frame.game->party.members[static_cast<size_t>(member)];
	const Rect& f = slot.face;
	if (member == frame.game->selected) {
		ui::ring(slot.slot, 1.6f, ui::ORNAMENT_RED, 0.5f, 0.f);
		ui::fillRect(slot.slot, ui::LINEN, ui::LINEN_SHADE, 0.6f);
	}
	ui::beginShapes();
	// The face shows the condition (plan portraits): no tint over it, the icon names it.
	const Condition worst = worstCondition(tables, c.conditions);
	const Expression face = expressionOf(worst, frame.game->hurtFaces.hurtAt(member), now);
	const int picture = face == Expression::Neutral ? portraits_.texture(c.portrait, idle_.frame(member))
													: portraits_.texture(c.portrait, face);
	// Recovering after a blow (plan monster-combat): greyed.
	const float grey = frame.recovering[static_cast<size_t>(member)] > 0.f ? RECOVERING_TINT : 1.f;
	if (picture != 0)
		ui::texturedRect(f, picture, {grey, grey, grey});
	else
		ui::field(f, 1.f);
	ui::strokeRect(f, ui::WOOD, 1.f, 1.5f);
	if (worst != Condition::Good) {
		ui::atlasIcon(slot.icon, conditionIcons_.ID(), static_cast<int>(worst), CONDITIONS, 1, {1.f, 1.f, 1.f});
	}
	meter(slot.health, ratio(c.health, c.healthMax), ui::healthColour(ratio(c.health, c.healthMax)));
	if (c.manaMax > 0)
		meter(slot.mana, ratio(c.mana, c.manaMax), ui::MANA);
	memberBuffs(frame, slot, c);
	if (member == frame.game->selected)
		ui::strokeRect(slot.slot, ui::ORNAMENT_RED, 1.f, 2.5f);
	if (member == frame.turn) // plan turn-mode: its turn waits for the player
		ui::strokeRect(f, ui::HEALTH_HALF, 1.f, 3.f);
	if (member == frame.acted && frame.actedAt >= 0 && now - frame.actedAt < ACTED_FLASH_MS) // it just acted
		ui::strokeRect(f, ui::ORNAMENT_WHITE, 1.f - static_cast<float>(now - frame.actedAt) / ACTED_FLASH_MS, 3.f);
}

// The hired help and the quest followers (plan fort-steward). Greyed: a healer who has healed today. Above the bar they
// would lie on an open screen: not drawn.
void PartyHud::hirelings(const ui::PartyBarLayout& layout, const PartyHudFrame& frame) {
	if (frame.data == nullptr)
		return;
	const std::vector<Hireling>& hired = frame.game->party.hirelings;
	const std::vector<std::string> people = company(frame.game->party);
	for (size_t i = 0; i < people.size() && i < ui::HIRED_SLOTS; i++) {
		const NpcRow* who = frame.data->npc(people[i]);
		if (who == nullptr || (layout.aboveBar(static_cast<int>(i)) && frame.screenInfo))
			continue;
		const Rect& r = layout.hired[i];
		const bool spent = i < hired.size() && hired[i].castDay == frame.game->time.day();
		const float tint = spent ? RECOVERING_TINT : 1.f;
		ui::beginShapes();
		if (const int id = people_.texture(who->portrait); id != 0)
			ui::texturedRect(r, id, {tint, tint, tint});
		else
			ui::field(r, 1.f);
		const bool hovered = frame.pointer && r.contains(frame.pointerX, frame.pointerY);
		ui::strokeRect(r, hovered ? ui::ORNAMENT_WHITE : ui::WOOD, 1.f, 1.5f);
	}
	ui::beginShapes();
}

void PartyHud::barButton(const Rect& at, const char* icon, const char* key, bool open, const PartyHudFrame& frame) {
	const bool hovered = frame.pointer && at.contains(frame.pointerX, frame.pointerY);
	const Rect r = ui::tile(at, open ? ui::TileStyle::Red : ui::TileStyle::Linen, hovered, false);
	const float side = std::min(r.w * 0.85f, r.h * 0.6f);
	const float y = r.y + r.h * 0.32f + (r.h * 0.6f - side) / 2;
	ui::texturedRect({r.cx() - side / 2, y, side, side}, barIcons_.texture(icon), {1.f, 1.f, 1.f});
	ui::beginText();
	ui::textCentered(body_, r.cx(), r.y + r.h * 0.08f, key, open ? ui::ORNAMENT_WHITE : ui::palette().ink);
	ui::beginShapes();
}

void PartyHud::compass(const Rect& r, float yawDeg) {
	ui::field(r, 1.f);
	const float heading = ui::headingOf(yawDeg);
	const float half = r.w / 2 - 1.2f;
	std::vector<std::pair<float, std::string>> labels;
	for (const ui::CompassMark& m : ui::compassMarks(heading)) {
		const float x = r.cx() + m.offset * half;
		const std::string label = ui::compassLabel(m.degrees);
		if (label.empty() || std::abs(m.offset) > 0.8f) // a label at the ends would stick out
			ui::line(x, r.y + 0.3f, x, r.y + r.h * 0.35f, ui::palette().inkDim, 1.f, 1.f);
		else
			labels.emplace_back(x, label);
	}
	ui::triangle(r.cx() - 0.8f, r.y + r.h, r.cx() + 0.8f, r.y + r.h, r.cx(), r.y + r.h - 0.9f, ui::ORNAMENT_RED, 1.f);
	ui::beginText();
	for (const auto& [x, label] : labels)
		ui::textMiddle(
			small_,
			x - small_.TextWidth(label.c_str()) / 2,
			r.cy() - 0.2f,
			label.c_str(),
			label == "N" ? ui::palette().inkRed : ui::palette().ink
		);
	ui::beginShapes();
	ui::strokeRect(r, ui::WOOD, 1.f, 1.5f);
}

void PartyHud::minimap(const Rect& r, const PartyHudFrame& frame) {
	const MinimapView& view = *frame.minimap;
	const MinimapArea& area = view.area;
	std::vector<Color> colours;
	colours.reserve(view.tones.size());
	for (MapTone t : view.tones)
		colours.push_back(toneColour(t));
	ui::cellGrid(r, area.cells, area.cells, colours, 1.f);
	// The dots inside the square, a dot's size in from its edges.
	const float dot = r.w * 0.03f;
	auto inside = [&](const auto& world) { // ui::Point or PlanPoint: (x, z)
		std::vector<ui::Point> out;
		for (const auto& [worldX, worldZ] : world) {
			const float u = area.u(worldX), v = area.v(worldZ);
			const float x = r.x + u * r.w, y = r.y + v * r.h;
			if (x > r.x + dot && x < r.x + r.w - dot && y > r.y + dot && y < r.y + r.h - dot)
				out.push_back({x, y});
		}
		return out;
	};
	ui::diamonds(inside(view.shownDecor), dot, DECOR_DOT, 1.f);
	// The last on top.
	ui::diamonds(inside(view.sight.items), dot, ITEM_DOT, 1.f);
	ui::diamonds(inside(view.sight.corpses), dot, CORPSE_DOT, 1.f);
	ui::diamonds(inside(view.sight.traps), dot, TRAP_DOT, 1.f);
	ui::diamonds(inside(view.sight.secrets), dot * 1.2f, ui::ORNAMENT_WHITE, 1.f);
	ui::diamonds(inside(view.sight.friends), dot * 1.2f, PEACEFUL_DOT, 1.f);
	ui::diamonds(inside(view.sight.enemies), dot * 1.2f, MONSTER_DOT, 1.f);
	// The party: an arrow turned to its heading, north up.
	drawPartyArrow(
		r.x + area.u(frame.game->cam.body.x) * r.w,
		r.y + area.v(frame.game->cam.body.z) * r.h,
		r.w * 0.07f,
		frame.game->cam.yawDeg
	);
	ui::strokeRect(r, ui::WOOD, 1.f, 1.5f);
}

// The minimap's zoom (plan minimap-zoom): greyed for a party that reads no maps, and a tile with no step left.
void PartyHud::zoom(const ui::PartyBarLayout& layout, const PartyHudFrame& frame) {
	const float light = frame.zooms ? 1.f : 0.45f;
	ui::texturedRect(layout.zoomGlass, barIcons_.texture("zoom"), {light, light, light});
	const auto button = [&](const Rect& r, int by, bool plus) {
		const bool on = frame.zooms && minimapStep(frame.zoomStep, by) != frame.zoomStep;
		const bool hovered = on && frame.pointer && r.contains(frame.pointerX, frame.pointerY);
		const Rect t = ui::tile(r, on ? ui::TileStyle::Linen : ui::TileStyle::Disabled, hovered, false);
		const Color c = on ? ui::palette().ink : ui::palette().inkDim;
		const float alpha = on ? 1.f : 0.5f, arm = t.w * 0.25f, half = t.w * 0.06f;
		ui::fillRect({t.cx() - arm, t.cy() - half, 2 * arm, 2 * half}, c, c, alpha);
		if (plus)
			ui::fillRect({t.cx() - half, t.cy() - arm, 2 * half, 2 * arm}, c, c, alpha);
	};
	button(layout.zoomIn, -1, true);
	button(layout.zoomOut, 1, false);
}

ui::Color toneColour(MapTone tone) { return TONE_COLOURS[static_cast<size_t>(tone)]; }

void drawPartyArrow(float x, float y, float length, float yawDeg) {
	const float a = ui::headingOf(yawDeg) * std::numbers::pi_v<float> / 180.f;
	const float fx = std::sin(a), fy = std::cos(a); // forward on the map: north up, east right
	auto pt = [&](float along, float across) {
		return ui::Point{x + fx * along + fy * across, y + fy * along - fx * across};
	};
	const ui::Point tip = pt(length, 0.f), left = pt(-length * 0.7f, -length * 0.65f);
	const ui::Point right = pt(-length * 0.7f, length * 0.65f), notch = pt(-length * 0.3f, 0.f);
	ui::triangle(tip.x, tip.y, left.x, left.y, notch.x, notch.y, ui::ORNAMENT_WHITE, 1.f);
	ui::triangle(tip.x, tip.y, notch.x, notch.y, right.x, right.y, ui::ORNAMENT_WHITE, 1.f);
	ui::line(tip.x, tip.y, left.x, left.y, ui::BARK_MARK, 1.f, 1.f);
	ui::line(tip.x, tip.y, right.x, right.y, ui::BARK_MARK, 1.f, 1.f);
}

void drawSky(const Rect& r, int dayOfYear, double minuteOfDay) {
	const Daylight day = dayAt(dayOfYear, minuteOfDay, 1000.f);
	const auto colour = [](const Float3& c) { return Color{c[0], c[1], c[2]}; };
	const float horizon = r.y + r.h * 0.28f;
	ui::fillRect({r.x, horizon, r.w, r.y + r.h - horizon}, colour(day.zenith), colour(day.horizon), 1.f);
	const float body = std::clamp(r.w * 0.11f, 0.9f, 2.4f);
	const float radius = std::min(r.w / 2.f - body - 0.3f, r.y + r.h - horizon - body - 0.3f);
	// The sun's place seen from the north looking south: east on the left, its height up.
	const float az = sunAzimuth(dayOfYear, minuteOfDay) * std::numbers::pi_v<float> / 180.f;
	const float e = sunElevation(dayOfYear, minuteOfDay) * std::numbers::pi_v<float> / 180.f;
	const float dx = -std::sin(az) * std::cos(e) * radius, dy = std::sin(e) * radius;
	if (dy >= -body)
		ui::disc(r.cx() + dx, horizon + dy, body, body, SUN_DOT, 1.f);
	if (-dy >= -body) // the moon, across from it
		ui::disc(r.cx() - dx, horizon - dy, body * 0.85f, body * 0.85f, MOON_DOT, 1.f);
	ui::fillRect({r.x, r.y, r.w, horizon - r.y}, GROUND_TOP, GROUND_LOW, 1.f);
	ui::strokeRect(r, ui::WOOD, 1.f, 1.5f);
}

// The food and gold counts (plan hud-food-gold): an icon, the number right of it.
void PartyHud::counts(const ui::PartyBarLayout& layout, const PartyHudFrame& frame) {
	const Rect rows[2] = {layout.food, layout.gold};
	const char* const icons[2] = {"food", "gold"};
	const std::string texts[2] = {ui::countText(frame.game->party.food), ui::countText(frame.game->party.gold)};
	for (int i = 0; i < 2; i++) {
		const Rect& r = rows[i];
		ui::field(r, 1.f);
		ui::strokeRect(r, ui::WOOD, 1.f, 1.5f);
		ui::texturedRect({r.x + 0.2f, r.y, r.h, r.h}, barIcons_.texture(icons[i]), {1.f, 1.f, 1.f});
	}
	ui::beginText();
	for (int i = 0; i < 2; i++) {
		const Rect& r = rows[i];
		ui::textCenteredIn(small_, {r.x + r.h, r.y, r.w - r.h, r.h}, texts[i].c_str(), ui::palette().ink);
	}
	ui::beginShapes();
}

// The sundial (plan calendar; the user's reference: docs/plan/references/Roman-Sundial-Top-01.webp): a round stone
// slab on the grass seen aslant from the south-west (north away, to the right: the style shows its blade), its hour
// lines engraved; the metal style rises towards the north and its shadow lies on the hour (solar time: sundialShadow).
// Lit by the hour: grey-blue and shadowless at night. With the calendar, hh:mm is cut small into its near edge.
void PartyHud::sundial(const ui::PartyBarLayout& layout, const PartyHudFrame& frame) {
	const GameTime& time = frame.game->time;
	const int doy = dayOfYear(time.day());
	const double minute = time.minuteOfDay();
	const Rect& r = layout.dial;
	ui::fillRect(r, GROUND_TOP, GROUND_LOW, 1.f);
	// The light on the stone: full by day, dim and blue by night.
	const float e = sunElevation(doy, minute);
	const float light = std::clamp((e + 8.f) / 16.f, 0.f, 1.f);
	const auto lit = [&](Color c) { return ui::mix(ui::mix(c, NIGHT_TINT, 0.5f), c, light); };
	// The slab's edge, seen under its top: hh:mm is cut into it with the calendar.
	const float thick = r.h * (frame.calendar ? 0.27f : 0.12f);
	const float rx = r.w / 2.f - 0.7f, ry = (r.h - thick) / 2.f - 0.5f;
	const float cx = r.cx(), cy = r.y + thick + 0.5f + ry;
	// A point on the top at a bearing (degrees clockwise from north) and a share of the radius.
	const auto at = [&](float deg, float share) {
		const float a = (deg + VIEW_DEG) * std::numbers::pi_v<float> / 180.f;
		return ui::Point{cx + std::sin(a) * share * rx, cy + std::cos(a) * share * ry};
	};
	ui::disc(cx, cy - thick, rx, ry, lit(STONE_SIDE), 1.f);
	ui::fillRect({cx - rx, cy - thick, 2.f * rx, thick}, lit(STONE_SIDE), lit(STONE_SIDE), 1.f);
	ui::disc(cx, cy, rx, ry, lit(STONE_TOP), 1.f);
	// The engraved rings and hour lines, 4:00 to 20:00 solar; 6, 12 and 18 longer.
	constexpr int SEGMENTS = 40;
	for (const float ring : {0.93f, 0.8f})
		for (int i = 0; i < SEGMENTS; i++) {
			const ui::Point p = at(360.f * static_cast<float>(i) / SEGMENTS, ring);
			const ui::Point q = at(360.f * static_cast<float>(i + 1) / SEGMENTS, ring);
			ui::line(p.x, p.y, q.x, q.y, lit(STONE_CUT), 1.f, 1.f);
		}
	for (int hour = 4; hour <= 20; hour++) {
		const float deg = hourLineDeg(hour - 12);
		const ui::Point p = at(deg, hour % 6 == 0 ? 0.35f : 0.8f), q = at(deg, 0.93f);
		ui::line(p.x, p.y, q.x, q.y, lit(STONE_CUT), 1.f, hour % 6 == 0 ? 1.5f : 1.f);
	}
	// The style's shadow from its foot on the hour line, narrowing to its tip.
	const ui::Point foot = at(0.f, 0.f);
	if (const SundialShadow shadow = sundialShadow(doy, minute); shadow.cast) {
		const ui::Point tip = at(shadow.angleDeg, shadow.length);
		const ui::Point side1 = at(shadow.angleDeg - 90.f, 0.1f), side2 = at(shadow.angleDeg + 90.f, 0.1f);
		ui::triangle(side1.x, side1.y, side2.x, side2.y, tip.x, tip.y, SHADOW, 0.8f * light);
	}
	// The style: a metal blade from the foot up towards the north.
	const ui::Point back = at(0.f, 0.6f);
	const float rise = ry * 0.5f;
	ui::triangle(foot.x, foot.y, back.x, back.y, back.x, back.y + rise, lit(STYLE), 1.f);
	ui::line(foot.x, foot.y, back.x, back.y + rise, lit(STYLE_EDGE), 1.f, 1.5f);
	ui::strokeRect(r, ui::WOOD, 1.f, 1.5f);
	if (frame.calendar) {
		const std::string text = time.clockText();
		ui::beginText();
		ui::textMiddle(
			small_,
			cx - small_.TextWidth(text.c_str()) / 2.f,
			cy - ry - thick / 2.f,
			text.c_str(),
			lit(STONE_TEXT)
		);
		ui::beginShapes();
	}
}

// plan turn-mode: the banner at the view's top, the message line's look, red above and below.
void PartyHud::banner(const Rect& message, const std::string& text, int steps) {
	constexpr float TOP_GAP = 1.f;
	const float w = body_.TextWidth(text.c_str()) + 6.f;
	const Rect r = {message.cx() - w / 2, ui::hudCanvasH() - message.h - TOP_GAP, w, message.h};
	ui::beginShapes();
	ui::field(r, 0.92f);
	ui::line(r.x, r.y, r.x + r.w, r.y, ui::ORNAMENT_RED, 1.f, 1.5f);
	ui::line(r.x, r.y + r.h, r.x + r.w, r.y + r.h, ui::ORNAMENT_RED, 1.f, 1.5f);
	ui::beginText();
	ui::textCenteredIn(body_, r, text.c_str(), ui::palette().ink, 1.f);
	ui::beginShapes();
	if (steps < 0)
		return;
	// The walk's indicator (plan turn-mode): one pip a step allowed, filled for those left.
	constexpr float PIP = 2.f, GAP = 1.f;
	const float rowW = TurnTuning::WALK_STEPS * PIP + (TurnTuning::WALK_STEPS - 1) * GAP;
	for (int i = 0; i < TurnTuning::WALK_STEPS; i++) {
		const Rect pip = {r.cx() - rowW / 2 + static_cast<float>(i) * (PIP + GAP), r.y - GAP - PIP, PIP, PIP};
		if (i < steps)
			ui::fillRect(pip, ui::HEALTH_HALF, ui::HEALTH_HALF, 1.f);
		else
			ui::fillRect(pip, ui::BAR_EMPTY, ui::BAR_EMPTY, 0.8f);
		ui::strokeRect(pip, ui::WOOD, 1.f, 1.f);
	}
}

void PartyHud::messageLine(const Rect& r, int now) {
	const ui::Toast& m = ui::messageLine();
	const float alpha = m.Alpha(now);
	if (alpha <= 0.f || m.text.empty())
		return;
	// Its lines (plan traps-secret-doors: a trap's, then the chest's), the last one lowest.
	std::vector<std::string> lines;
	for (const auto part : m.text | std::views::split('\n'))
		lines.emplace_back(part.begin(), part.end());
	for (size_t i = 0; i < lines.size(); i++) {
		const std::string& text = lines[i];
		const float w = std::min(r.w, body_.TextWidth(text.c_str()) + 6.f);
		const Rect label = {r.cx() - w / 2, r.y + r.h * static_cast<float>(lines.size() - 1 - i), w, r.h};
		ui::beginShapes();
		ui::field(label, 0.9f * alpha);
		ui::line(label.x, label.y, label.x + label.w, label.y, ui::ORNAMENT_RED, alpha, 1.5f);
		ui::beginText();
		ui::textCenteredIn(body_, label, text.c_str(), ui::palette().ink, alpha);
	}
	ui::beginShapes();
}

// --- Buffs (plan magic-normal-spells) ---

namespace {

// "42 minutes left", "3 hours 10 minutes left".
std::string leftText(double until, double now) {
	const auto m = static_cast<int>(std::max(0.0, std::ceil(until - now)));
	if (m < 60)
		return std::format("{} minute{} left", m, m == 1 ? "" : "s");
	return std::format("{} h {} min left", m / 60, m % 60);
}

} // namespace

void PartyHud::buffs(const PartyHudFrame& frame, float /*canvasW*/) {
	if (frame.data == nullptr)
		return;
	const GameState& g = *frame.game;
	float x = 1.f;
	const float y = ui::hudCanvasH() - BUFF_ICON - 1.f;
	for (const Buff& b : g.party.buffs) {
		const SpellRow* spell = frame.data->spell(b.spell);
		if (spell == nullptr)
			continue;
		const Rect r = {x, y, BUFF_ICON, BUFF_ICON};
		if (const int id = spellIcons_.texture(spell->icon); id != 0)
			ui::texturedRect(r, id, {1.f, 1.f, 1.f});
		if (frame.pointer && r.contains(frame.pointerX, frame.pointerY))
			ui::info(r, spell->name + ": " + leftText(b.until, g.time.minutes));
		x += BUFF_ICON + 0.6f;
	}
}

void PartyHud::memberBuffs(const PartyHudFrame& frame, const ui::PortraitSlot& slot, const Character& c) {
	if (frame.data == nullptr || c.buffs.empty())
		return;
	const Rect& f = slot.face;
	const float side = f.w / 5.f;
	float x = f.x + 0.3f;
	for (const Buff& b : c.buffs) {
		const SpellRow* spell = frame.data->spell(b.spell);
		const ItemRow* potion = frame.data->item(b.spell); // plan alchemy-elements
		const bool again = &b != &*std::ranges::find(c.buffs, b.spell, &Buff::spell); // two of one potion: one icon
		if ((spell == nullptr && potion == nullptr) || again || x + side > f.x + f.w)
			continue;
		const Rect r = {x, f.y + f.h - side - 0.3f, side, side};
		if (spell != nullptr) {
			if (const int id = spellIcons_.texture(spell->icon); id != 0)
				ui::texturedRect(r, id, {1.f, 1.f, 1.f});
		} else if (const int id = potionIcons_.texture(potion->picture); id != 0) {
			ui::fillRect(r, ui::LINEN, ui::LINEN_SHADE, 1.f);
			// The bottle's coloured belly alone: a square of the 1 x 2 cell picture (v from its bottom).
			ui::texturedRect(r, id, {1.f, 1.f, 1.f}, 0.f, 0.11f, 1.f, 0.61f);
		}
		x += side;
	}
}
