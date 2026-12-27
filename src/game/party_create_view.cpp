#include "party_create_view.h"
#include "party_hud.h"
#include "../render/gl/gl_includes.h"
#include "../render/ui_draw.h"
#include "../world/monster_row.h"
#include "../world/rule_names.h"
#include "../rules/party_tables.h"
#include <algorithm>
#include <format>
#include <string>
#include <vector>

namespace {

using ui::Rect;

const ClassRow* classOf(const PartyCreateFrame& frame, const CreationChoice& c) {
	return frame.tables->classRow(c.classId);
}

bool hovered(const PartyCreateFrame& frame, const Rect& r) { return frame.pointer && r.contains(frame.x, frame.y); }

std::string capitalised(std::string text) {
	if (!text.empty() && text[0] >= 'a' && text[0] <= 'z')
		text[0] = static_cast<char>(text[0] - 'a' + 'A');
	return text;
}

std::string signedNumber(int n) { return n > 0 ? std::format("+{}", n) : std::to_string(n); }

} // namespace

void PartyCreateView::button(const PartyCreateFrame& frame, const Rect& r, const char* sign, bool enabled) {
	const Rect t = ui::tile(r, enabled ? ui::TileStyle::Linen : ui::TileStyle::Disabled, hovered(frame, r), false);
	ui::beginText();
	ui::textCenteredIn(body_, t, sign, enabled ? ui::palette().ink : ui::palette().inkDim);
	ui::beginShapes();
}

void PartyCreateView::draw(const PartyCreateFrame& frame, int resX, int resY, int now) {
	if (!loaded_) {
		loaded_ = true;
		loadPortraits(portraits_);
	}
	ui::ensureScreenFonts(title_, heading_, body_, small_, 6.f, fontGeneration_);
	glViewport(0, 0, resX, resY); // the window may have been resized (plan create-screen-resize)
	glDisable(GL_DEPTH_TEST);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	const Rect area = ui::pageArea(resX, resY);
	ui::beginCanvas(area);
	ui::beginShapes();
	ui::fillRect(area, ui::BLACK, ui::BLACK, 1.f);
	const PartyCreation& creation = *frame.creation;
	const CreationChoice& shown = creation.choices[static_cast<size_t>(creation.member)];
	const ClassRow* row = classOf(frame, shown);
	const PartyCreationLayout layout = partyCreation(row != nullptr ? static_cast<int>(row->pickSkills.size()) : 0);
	ui::panel(layout.page, 1.f);

	// The title on a field label of its own, the ornament band either side: dark text reads on any skin's panel.
	const char* title = "Make your party";
	const float titleW = title_.TextWidth(title) + 8.f;
	const Rect label = {layout.title.cx() - titleW / 2, layout.title.y, titleW, layout.title.h};
	const float bandH = 2.4f, bandY = layout.title.cy() - bandH / 2;
	ui::ornamentBand({layout.title.x, bandY, label.x - 1.f - layout.title.x, bandH});
	ui::ornamentBand(
		{label.x + label.w + 1.f, bandY, layout.title.x + layout.title.w - label.x - label.w - 1.f, bandH}
	);
	ui::field(label, 1.f);
	ui::strokeRect(label, ui::WOOD, 1.f, 1.5f);
	ui::beginText();
	ui::textCenteredIn(title_, label, title, ui::palette().ink);
	ui::beginShapes();

	for (int i = 0; i < PARTY_SIZE; i++)
		card(frame, layout.cards[static_cast<size_t>(i)], i, now);
	details(frame, layout);
	ui::drawInfo(small_);
	ui::endScreen();
}

void PartyCreateView::card(const PartyCreateFrame& frame, const CreationCard& card, int member, int now) {
	const PartyCreation& creation = *frame.creation;
	const CreationChoice& c = creation.choices[static_cast<size_t>(member)];
	const bool shown = member == creation.member;
	if (shown)
		ui::ring(card.card, 1.6f, ui::ORNAMENT_RED, 0.5f, 0.f);
	ui::field(card.card, 1.f, shown ? ui::LINEN : ui::LINEN_SHADE);
	ui::strokeRect(card.card, shown ? ui::ORNAMENT_RED : ui::WOOD, 1.f, shown ? 2.5f : 1.5f);
	if (const Texture& t = portraits_[static_cast<size_t>(c.portrait % PORTRAITS)]; t.ID() != 0)
		ui::texturedRect(card.face, t.ID(), {1.f, 1.f, 1.f});
	ui::strokeRect(card.face, ui::WOOD, 1.f, 1.5f);
	button(frame, card.prev, "<", true);
	button(frame, card.next, ">", true);
	if (hovered(frame, card.face))
		ui::info(card.face, std::format("Portrait {} of {}", c.portrait + 1, PORTRAITS));

	// The name's field; while it is edited, a red frame and a caret blinking.
	const bool editing = shown && creation.editingName;
	ui::field(card.name, 1.f);
	if (editing || hovered(frame, card.name))
		ui::hoverFill(card.name);
	ui::strokeRect(card.name, editing ? ui::ORNAMENT_RED : ui::WOOD_LIGHT, 1.f, editing ? 2.f : 1.f);
	if (hovered(frame, card.name) && !editing)
		ui::info(card.name, "Click to type a name");
	const std::string name = c.name + (editing && now / 500 % 2 == 0 ? "_" : "");
	const ClassRow* row = classOf(frame, c);
	const std::string line = std::format(
		"{}, {}",
		row != nullptr ? className(*row, c.sex) : c.classId,
		SEX_NAMES[static_cast<size_t>(c.sex)]
	);
	ui::beginText();
	ui::textCenteredIn(body_, card.name, name.c_str(), ui::palette().ink);
	ui::textCenteredIn(small_, card.line, line.c_str(), ui::palette().inkDim);
	ui::beginShapes();
}

void PartyCreateView::details(const PartyCreateFrame& frame, const PartyCreationLayout& layout) {
	const PartyCreation& creation = *frame.creation;
	const CreationChoice& c = creation.choices[static_cast<size_t>(creation.member)];
	const ClassRow* row = classOf(frame, c);
	ui::field(layout.details, 1.f);
	ui::strokeRect(layout.details, ui::WOOD, 1.f, 1.5f);

	// The class and the sex.
	button(frame, layout.classPrev, "<", true);
	button(frame, layout.classNext, ">", true);
	const std::string cls = row != nullptr ? className(*row, c.sex) : c.classId;
	const Rect sex = ui::tile(layout.sex, ui::TileStyle::Linen, false, false); // the portrait's sex: no hover
	// The homeland (plan class-homelands): a Fighter's tile cycles it, another class's is its own (no hover).
	const bool anyLand = row != nullptr && !row->homeland.has_value();
	const Rect land =
		ui::tile(layout.homeland, ui::TileStyle::Linen, anyLand && hovered(frame, layout.homeland), false);
	const Homeland homeland = homelandOf(*frame.tables, c);
	if (hovered(frame, layout.homeland) && row != nullptr)
		ui::info(
			layout.homeland,
			anyLand ? std::format("Homeland {}: click for the next one", homelandName(homeland))
					: std::format("Homeland {}: the {}'s", homelandName(homeland), row->name)
		);
	if (hovered(frame, layout.className) && row != nullptr)
		ui::info(
			layout.className,
			std::format("{} (or {})", cls, className(*row, c.sex == Sex::Male ? Sex::Female : Sex::Male))
		);

	// Health and mana as made.
	const PartyTables& tables = *frame.tables;
	const Character made = createCharacter(tables, c);
	ui::beginText();
	ui::textCenteredIn(heading_, layout.className, cls.c_str(), ui::palette().ink);
	ui::textCenteredIn(body_, sex, capitalised(SEX_NAMES[static_cast<size_t>(c.sex)]).c_str(), ui::palette().ink);
	ui::textCenteredIn(body_, land, homelandName(homeland), anyLand ? ui::palette().ink : ui::palette().inkDim);
	const Rect& s = layout.stats;
	ui::textMiddle(body_, s.x, s.y + s.h * 0.75f, std::format("Health {}", made.healthMax).c_str(), ui::palette().ink);
	ui::textMiddle(
		body_,
		s.x,
		s.y + s.h * 0.25f,
		made.manaMax > 0 ? std::format("Mana {}", made.manaMax).c_str() : "No mana",
		made.manaMax > 0 ? ui::palette().ink : ui::palette().inkDim
	);
	// Why the last click or Accept was refused.
	if (!creation.refusal.empty()) {
		const std::vector<std::string> lines = ui::wrap(small_, creation.refusal, layout.refusal.w);
		float y = layout.refusal.y + layout.refusal.h - ui::INFO_LINE;
		for (const std::string& l : lines) {
			ui::text(small_, layout.refusal.x, y, l.c_str(), ui::palette().inkRed);
			y -= ui::INFO_LINE;
		}
	}
	ui::beginShapes();

	// Accept: red while the party follows the rule; its info box lists what keeps it refused.
	const std::vector<std::string> refusals = creationRefusals(tables, creation);
	const Rect accept = ui::tile(
		layout.accept,
		refusals.empty() ? ui::TileStyle::Red : ui::TileStyle::Linen,
		hovered(frame, layout.accept),
		false
	);
	const Rect reset = ui::tile(layout.reset, ui::TileStyle::Linen, hovered(frame, layout.reset), false);
	if (hovered(frame, layout.accept)) {
		std::string why = refusals.empty() ? "Start the game with this party (Enter)" : "Not yet:";
		for (size_t i = 0; i < refusals.size() && i < 4; i++)
			why += "\n" + refusals[i];
		ui::info(layout.accept, why);
	}
	if (hovered(frame, layout.reset))
		ui::info(layout.reset, c.name.empty() ? "This character as preset" : "Back to the preset character");
	ui::beginText();
	ui::textCenteredIn(heading_, accept, "Accept", refusals.empty() ? ui::ORNAMENT_WHITE : ui::palette().ink);
	ui::textCenteredIn(heading_, reset, "Reset", ui::palette().ink);
	ui::beginShapes();

	if (row != nullptr) {
		attributes(frame, layout);
		skills(frame, layout);
	}
}

void PartyCreateView::attributes(const PartyCreateFrame& frame, const PartyCreationLayout& layout) {
	const PartyTables& tables = *frame.tables;
	const PartyCreation& creation = *frame.creation;
	const CreationChoice& c = creation.choices[static_cast<size_t>(creation.member)];
	const ClassRow& row = *classOf(frame, c);
	const int left = pointsLeft(row, c.attributes);
	const std::string points = std::format("Bonus points left: {}", left);
	ui::beginText();
	ui::textMiddle(
		body_,
		layout.points.x,
		layout.points.cy(),
		points.c_str(),
		left > 0 ? ui::palette().inkRed : ui::palette().ink
	);
	ui::beginShapes();
	for (int a = 0; a < ATTRIBUTES; a++) {
		const CreationAttributeRow& r = layout.attributes[static_cast<size_t>(a)];
		const AttributeRange& range = row.attributes[static_cast<size_t>(a)];
		const int value = c.attributes[static_cast<size_t>(a)];
		if (hovered(frame, r.row))
			ui::hoverFill(r.row);
		button(frame, r.lower, "-", value > range.min);
		button(frame, r.raise, "+", value < range.max && left > 0);
		if (hovered(frame, r.row))
			ui::info(
				r.row,
				std::format(
					"{} {}: bonus {}\nThe class's base {}, {} to {}",
					capitalised(ATTRIBUTE_NAMES[static_cast<size_t>(a)]),
					value,
					signedNumber(attributeBonus(tables, value)),
					range.base,
					range.min,
					range.max
				)
			);
		ui::beginText();
		ui::textMiddle(
			body_,
			r.row.x,
			r.row.cy(),
			capitalised(ATTRIBUTE_NAMES[static_cast<size_t>(a)]).c_str(),
			ui::palette().ink
		);
		ui::textCenteredIn(
			body_,
			r.value,
			std::to_string(value).c_str(),
			value != range.base ? ui::palette().inkRed : ui::palette().ink
		);
		const std::string bonus = signedNumber(attributeBonus(tables, value));
		ui::textMiddle(small_, r.raise.x + r.raise.w + 1.f, r.row.cy(), bonus.c_str(), ui::palette().inkDim);
		ui::beginShapes();
	}
}

void PartyCreateView::skills(const PartyCreateFrame& frame, const PartyCreationLayout& layout) {
	const PartyTables& tables = *frame.tables;
	const PartyCreation& creation = *frame.creation;
	const CreationChoice& c = creation.choices[static_cast<size_t>(creation.member)];
	const ClassRow& row = *classOf(frame, c);
	const int picked = static_cast<int>(c.picks.size());
	ui::beginText();
	ui::textMiddle(body_, layout.skillsTitle.x, layout.skillsTitle.cy(), "Skills", ui::palette().ink);
	const Rect& f = layout.fixed; // the names alone: no pick tile says enough (plan creation-fixed-skills-label)
	for (size_t i = 0; i < row.fixedSkills.size() && i < 2; i++) {
		const std::string line = tables.skill(row.fixedSkills[i]).name;
		ui::textMiddle(body_, f.x + 1.f, f.y + f.h * (i == 0 ? 0.75f : 0.25f), line.c_str(), ui::palette().inkDim);
	}
	const std::string pick = std::format("Pick {}: {} picked", STARTING_SKILLS, picked);
	ui::textMiddle(
		body_,
		layout.picksTitle.x,
		layout.picksTitle.cy(),
		pick.c_str(),
		picked == STARTING_SKILLS ? ui::palette().ink : ui::palette().inkRed
	);
	ui::beginShapes();
	for (size_t i = 0; i < layout.picks.size() && i < row.pickSkills.size(); i++) {
		const Skill s = row.pickSkills[i];
		const bool on = std::ranges::contains(c.picks, s);
		const bool open = on || picked < STARTING_SKILLS;
		const Rect& r = layout.picks[i];
		const Rect t = ui::tile(
			r,
			on	   ? ui::TileStyle::Red
			: open ? ui::TileStyle::Linen
				   : ui::TileStyle::Disabled,
			hovered(frame, r),
			false
		);
		if (hovered(frame, r))
			ui::info(
				r,
				std::format(
					"{} ({}): {}",
					tables.skill(s).name,
					SKILL_GROUP_NAMES[static_cast<size_t>(tables.skill(s).group)],
					on	   ? "click to take it back"
					: open ? "click to pick it"
						   : "take another back first"
				)
			);
		ui::beginText();
		ui::textCenteredIn(
			small_,
			t,
			tables.skill(s).name.c_str(),
			on	   ? ui::ORNAMENT_WHITE
			: open ? ui::palette().ink
				   : ui::palette().inkDim
		);
		ui::beginShapes();
	}
}
