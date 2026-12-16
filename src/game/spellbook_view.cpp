#include "spellbook_view.h"
#include "../render/gl/gl_includes.h"
#include "../core/paths.h"
#include "../render/ui_draw.h"
#include "../rules/magic.h"
#include "../rules/spellbook_page.h"
#include <algorithm>
#include <cmath>
#include <format>

using ui::Rect;

namespace {

constexpr ui::Color PAGE_INK = {0.24f, 0.15f, 0.07f}; // the names on the parchment
constexpr ui::Color TITLE_GOLD = {0.95f, 0.84f, 0.45f}; // the info box's spell name
constexpr ui::Color BOOKMARK = {0.88f, 0.82f, 0.68f}, BOOKMARK_SHOWN = {0.97f, 0.93f, 0.82f};
constexpr float IDLE_ALPHA = 0.75f; // a spell not hovered: grey and a little faded (the user, 2026-12-16)

// Grey by luminance, the alpha kept.
void greyscale(unsigned char* data, int pixels, int components) {
	for (int i = 0; i < pixels; i++) {
		unsigned char* p = data + static_cast<ptrdiff_t>(i) * components;
		const auto y = static_cast<unsigned char>(std::lround(0.299 * p[0] + 0.587 * p[1] + 0.114 * p[2]));
		p[0] = p[1] = p[2] = y;
	}
}

} // namespace

int SpellIcons::texture(const std::string& name, bool grey) {
	auto& textures = grey ? grey_ : colour_;
	auto [it, fresh] = textures.try_emplace(name);
	if (fresh) {
		it->second.LoadPNG(
			Paths::find(MEDIA_DIR "textures/spells", name + ".png").c_str(),
			TexFilter::Mipmapped,
			grey ? greyscale : nullptr
		);
		it->second.ClampToEdge();
	}
	return static_cast<int>(it->second.ID());
}

void SpellbookView::draw(const SpellbookViewFrame& frame, int resX, int resY) {
	ui::ensureScreenFonts(title_, heading_, body_, small_, 8.f, fontGeneration_);
	glDisable(GL_DEPTH_TEST);
	ui::beginCanvas(ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, resX, resY));
	ui::beginShapes();
	const ui::Palette& ink = ui::palette();
	const Character* c = frame.character;
	const std::vector<Skill> schools = c != nullptr ? knownSchools(*frame.partyTables, *c) : std::vector<Skill>{};
	const Skill school = frame.tab >= 0 && frame.tab < static_cast<int>(schools.size())
							 ? schools[static_cast<size_t>(frame.tab)]
							 : Skill::None;
	const std::vector<const SpellRow*> spells = school != Skill::None ? schoolSpells(*frame.tables, school)
																	  : std::vector<const SpellRow*>{};
	const auto known = [&](size_t slot) {
		return c != nullptr && slot < spells.size() && knowsSpell(*c, spells[slot]->id);
	};
	const SpellbookLayout l = spellbookLayout(static_cast<int>(schools.size()));
	const SpellbookHit hit = frame.pointer ? spellbookAt(l, frame.x, frame.y) : SpellbookHit{};
	const auto schoolPicture = [&](Skill s) {
		return icons_.texture("school_" + std::string(SKILL_NAMES[static_cast<size_t>(s)]));
	};
	// The bookmarks under the page's edge, the shown one lighter; a school's picture's middle square on each.
	for (size_t i = 0; i < l.tabs.size(); i++) {
		const Rect& t = l.tabs[i];
		const bool shown = static_cast<int>(i) == frame.tab;
		const bool hovered = hit.kind == SpellbookHit::Kind::Tab && hit.index == static_cast<int>(i);
		const ui::Color body = shown || hovered ? BOOKMARK_SHOWN : BOOKMARK;
		ui::fillRect(t, body, ui::mix(body, ui::WOOD_LIGHT, 0.3f), 1.f);
		ui::strokeRect(t, ui::WOOD, 1.f, 1.f);
		const float side = std::min(t.w, t.h) - 1.5f;
		ui::texturedRect(
			{t.x + 0.5f + (t.w - 1.f - side) / 2.f, t.cy() - side / 2.f, side, side},
			schoolPicture(schools[i]),
			{1.f, 1.f, 1.f},
			0.3f,
			0.1f,
			0.7f,
			0.9f
		);
	}
	ui::texturedRect(l.page, icons_.texture("book"), {1.f, 1.f, 1.f});
	if (school != Skill::None)
		ui::texturedRect(l.pictures[0], schoolPicture(school), {1.f, 1.f, 1.f});
	for (size_t slot = 0; slot < spells.size(); slot++) {
		if (!known(slot))
			continue; // an unknown spell's slot: empty parchment
		const bool hovered = hit.kind == SpellbookHit::Kind::Spell && hit.index == static_cast<int>(slot);
		ui::texturedRect(
			l.pictures[slot + 1],
			icons_.texture(spells[slot]->icon, !hovered),
			{1.f, 1.f, 1.f},
			0.f,
			0.f,
			1.f,
			1.f,
			hovered ? 1.f : IDLE_ALPHA
		);
	}
	const std::array<std::pair<const Rect*, const char*>, 2> buttons = {
		{{&l.quick, "Quick spell"}, {&l.close, "Close"}}
	};
	std::array<Rect, 2> faces;
	for (size_t i = 0; i < buttons.size(); i++) {
		const bool hovered = (i == 0 && hit.kind == SpellbookHit::Kind::Quick) ||
							 (i == 1 && hit.kind == SpellbookHit::Kind::Close);
		faces[i] = ui::tile(
			*buttons[i].first,
			i == 0 && frame.setting ? ui::TileStyle::Red : ui::TileStyle::Linen,
			hovered,
			false
		);
	}
	ui::beginText();
	for (size_t slot = 0; slot < spells.size(); slot++) {
		if (!known(slot))
			continue;
		const bool hovered = hit.kind == SpellbookHit::Kind::Spell && hit.index == static_cast<int>(slot);
		const Rect& name = l.names[slot + 1];
		ui::textCenteredIn(small_, name, spells[slot]->name.c_str(), PAGE_INK, hovered ? 1.f : IDLE_ALPHA);
		if (c->quickSpell == spells[slot]->id) { // the quick spell: a red Z at its picture's top right
			const Rect& p = l.pictures[slot + 1];
			ui::text(small_, p.x + p.w - 1.f, p.y + p.h - small_.CapHeight() - 2.f, "Z", ui::INK_RED);
		}
	}
	for (size_t i = 0; i < buttons.size(); i++)
		ui::textCenteredIn(body_, faces[i], buttons[i].second, i == 0 && frame.setting ? ui::LINEN : ink.ink);
	bool anyKnown = false;
	for (size_t slot = 0; slot < spells.size(); slot++)
		anyKnown = anyKnown || known(slot);
	const char* empty = c == nullptr	  ? "No one can cast now"
						: schools.empty() ? "No magic skill"
						: !anyKnown		  ? "No spells of this school yet: read a book or a rune stone"
										  : nullptr;
	if (empty != nullptr)
		ui::textCenteredIn(body_, l.page, empty, PAGE_INK);
	if (frame.setting)
		ui::textCenteredIn(small_, {l.page.x, l.quick.y, l.quick.x - l.page.x, l.quick.h}, "Click a spell", PAGE_INK);
	// A hovered bookmark names its school (a tooltip, no button held).
	if (hit.kind == SpellbookHit::Kind::Tab && !ui::infoHeld()) {
		const Rect& t = l.tabs[static_cast<size_t>(hit.index)];
		const std::string& name = frame.partyTables->skill(schools[static_cast<size_t>(hit.index)]).name;
		const float w = ui::infoW(small_.TextWidth(name.c_str()));
		const Rect tip = {t.x - w - 0.5f, t.cy() - ui::infoH(1) / 2.f, w, ui::infoH(1)};
		ui::beginShapes();
		ui::field(tip, 0.97f);
		ui::strokeRect(tip, ink.rim, 1.f, 1.f);
		ui::beginText();
		ui::textCenteredIn(small_, tip, name.c_str(), ink.ink);
	}
	ui::beginShapes();
	switch (hit.kind) {
	case SpellbookHit::Kind::Spell:
		if (known(static_cast<size_t>(hit.index)) && ui::infoHeld())
			spellInfo(frame, *spells[static_cast<size_t>(hit.index)]);
		break;
	case SpellbookHit::Kind::Tab:
	case SpellbookHit::Kind::School: {
		const Skill s = hit.kind == SpellbookHit::Kind::Tab ? schools[static_cast<size_t>(hit.index)] : school;
		ui::info(
			hit.kind == SpellbookHit::Kind::Tab ? l.tabs[static_cast<size_t>(hit.index)] : l.pictures[0],
			frame.partyTables->skill(s).name + "\n" + frame.partyTables->skill(s).text
		);
		break;
	}
	case SpellbookHit::Kind::Quick:
		ui::info(l.quick, "The quick spell: Z casts it\nPress, then click a spell (Z on a spell sets it too)");
		break;
	case SpellbookHit::Kind::Close:
		ui::info(l.close, "Closes the spellbook (C, Escape)");
		break;
	case SpellbookHit::Kind::None:
		break;
	}
	ui::drawInfo(small_);
	ui::endScreen();
}

// MM6's info box over the page: left the spell's picture, its school and its mana; right its name, what it does and a
// line per rank.
void SpellbookView::spellInfo(const SpellbookViewFrame& frame, const SpellRow& spell) {
	const SpellInfoBox box = spellInfoBox(*frame.partyTables, spell);
	const SpellbookLayout l = spellbookLayout(0);
	constexpr float LEFT = 24.f, PAD = 2.f;
	const float w = l.page.w - 6.f;
	const float textW = w - LEFT - 2.f * PAD;
	std::vector<std::string> lines = ui::wrap(body_, box.text, textW);
	const size_t textLines = lines.size();
	lines.emplace_back();
	for (const std::string& rank : box.ranks)
		for (std::string& line : ui::wrap(small_, rank, textW))
			lines.push_back(std::move(line));
	constexpr float TITLE_H = 6.f;
	const float h = std::max(32.f, TITLE_H + static_cast<float>(lines.size()) * ui::INFO_LINE + 2.f * PAD + 1.f);
	const Rect r = {l.page.x + 3.f, std::max(ui::SCREEN_BOTTOM + 1.f, l.page.cy() - h / 2.f), w, h};
	ui::fillRect({r.x + 0.7f, r.y - 1.f, r.w, r.h}, ui::BLACK, ui::BLACK, 0.45f);
	ui::panel(r, 0.98f);
	const float top = r.y + r.h - PAD - 1.f;
	const float side = 14.f;
	const Rect picture = {r.x + PAD + (LEFT - side) / 2.f, top - side, side, side};
	ui::texturedRect(picture, icons_.texture(spell.icon), {1.f, 1.f, 1.f});
	ui::beginText();
	const ui::Palette& ink = ui::palette();
	const Rect left = {r.x + PAD, 0.f, LEFT, ui::INFO_LINE + 1.f};
	ui::textCenteredIn(body_, {left.x, picture.y - 2.f - left.h, left.w, left.h}, box.school.c_str(), ink.ink);
	ui::textCenteredIn(body_, {left.x, picture.y - 3.f - 2.f * left.h, left.w, left.h}, box.mana.c_str(), ink.ink);
	const float x = r.x + PAD + LEFT;
	ui::textCenteredIn(heading_, {x, top - TITLE_H, textW, TITLE_H}, box.name.c_str(), TITLE_GOLD);
	float cy = top - TITLE_H - ui::INFO_LINE / 2.f;
	for (size_t i = 0; i < lines.size(); i++, cy -= ui::INFO_LINE)
		ui::textMiddle(i < textLines ? body_ : small_, x, cy, lines[i].c_str(), ink.ink);
	ui::beginShapes();
}
