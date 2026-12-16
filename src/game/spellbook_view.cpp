#include "spellbook_view.h"
#include "../render/gl/gl_includes.h"
#include "../render/ui_draw.h"
#include "../rules/magic.h"
#include "../rules/spellbook_page.h"
#include <format>

using ui::Rect;

int SpellIcons::texture(const SpellRow& spell) {
	auto [it, fresh] = icons_.try_emplace(spell.icon);
	if (fresh) {
		it->second.LoadPNG((MEDIA_DIR "textures/spells/" + spell.icon + ".png").c_str(), TexFilter::Mipmapped);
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
	const std::vector<const SpellRow*> spells = c != nullptr && school != Skill::None
													? knownSpells(*frame.tables, *c, school)
													: std::vector<const SpellRow*>{};
	const SpellbookLayout l = spellbookLayout(static_cast<int>(schools.size()), static_cast<int>(spells.size()));
	const SpellbookHit hit = frame.pointer ? spellbookAt(l, frame.x, frame.y) : SpellbookHit{};
	ui::ornamentBand(l.band);
	ui::field(l.field, 1.f);
	ui::strokeRect(l.field, ui::WOOD_LIGHT, 1.f, 1.f);
	const std::string title = c != nullptr ? c->name + "'s spellbook" : "Spellbook";
	const float titleW = title_.TextWidth(title.c_str()) + 8.f;
	const Rect label = {l.title.cx() - titleW / 2, l.title.y, titleW, l.title.h};
	ui::field(label, 1.f);
	ui::strokeRect(label, ui::WOOD, 1.f, 1.5f);
	// The tabs, the rows' hover and their set tiles.
	std::vector<Rect> tabFaces;
	for (size_t i = 0; i < l.tabs.size(); i++) {
		const bool hovered = hit.kind == SpellbookHit::Kind::Tab && hit.index == static_cast<int>(i);
		tabFaces.push_back(
			ui::tile(
				l.tabs[i],
				static_cast<int>(i) == frame.tab ? ui::TileStyle::Red : ui::TileStyle::Linen,
				hovered,
				false
			)
		);
	}
	std::vector<Rect> setFaces;
	for (size_t i = 0; i < l.rows.size(); i++) {
		if (hit.kind == SpellbookHit::Kind::Spell && hit.index == static_cast<int>(i))
			ui::hoverFill(l.rows[i]);
		const bool set = c != nullptr && c->quickSpell == spells[i]->id;
		const bool hovered = hit.kind == SpellbookHit::Kind::Set && hit.index == static_cast<int>(i);
		setFaces.push_back(ui::tile(l.setTiles[i], set ? ui::TileStyle::Red : ui::TileStyle::Linen, hovered, false));
	}
	for (size_t i = 0; i < l.rows.size(); i++) {
		const Rect& r = l.rows[i];
		const float side = r.h - 1.f;
		const bool affordable = c != nullptr && c->mana >= spells[i]->mana;
		const float shade = affordable ? 1.f : 0.45f;
		if (const int id = icons_.texture(*spells[i]); id != 0)
			ui::texturedRect({r.x + 0.5f, r.y + 0.5f, side, side}, id, {shade, shade, shade});
	}
	ui::beginText();
	ui::textCenteredIn(title_, label, title.c_str(), ink.ink);
	for (size_t i = 0; i < tabFaces.size(); i++)
		ui::textCenteredIn(
			body_,
			tabFaces[i],
			frame.partyTables->skill(schools[i]).name.c_str(),
			static_cast<int>(i) == frame.tab ? ui::LINEN : ink.ink
		);
	for (size_t i = 0; i < l.rows.size(); i++) {
		const Rect& r = l.rows[i];
		const SpellRow& s = *spells[i];
		const bool affordable = c != nullptr && c->mana >= s.mana;
		const ui::Color colour = affordable ? ink.ink : ink.inkDim;
		ui::textMiddle(heading_, r.x + r.h + 1.f, r.cy(), s.name.c_str(), colour);
		const std::string mana = std::format("{} mana", s.mana);
		ui::textMiddle(body_, r.x + r.w - body_.TextWidth(mana.c_str()) - 1.f, r.cy(), mana.c_str(), colour);
		const bool set = c != nullptr && c->quickSpell == s.id;
		ui::textCenteredIn(body_, setFaces[i], "Z", set ? ui::LINEN : ink.ink);
	}
	const char* empty = c == nullptr	  ? "No one can cast now"
						: schools.empty() ? "No magic skill"
						: spells.empty()  ? "No spells of this school yet: read a book or a rune stone"
										  : nullptr;
	if (empty != nullptr)
		ui::textCenteredIn(heading_, l.field, empty, ink.inkDim);
	ui::textCenteredIn(
		small_,
		l.hint,
		"Click: cast   Z: the quick spell   Right button: info   1 to 4: whose   Escape closes",
		ink.inkDim
	);
	ui::beginShapes();
	if (hit.kind == SpellbookHit::Kind::Spell && c != nullptr)
		ui::info(
			l.rows[static_cast<size_t>(hit.index)],
			spellInfo(*frame.partyTables, *c, *spells[static_cast<size_t>(hit.index)])
		);
	else if (hit.kind == SpellbookHit::Kind::Set)
		ui::info(l.setTiles[static_cast<size_t>(hit.index)], "The quick spell: Z casts it (a click again clears it)");
	ui::drawInfo(small_);
	ui::endScreen();
}
