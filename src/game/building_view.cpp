// A building's screen drawn (plan building-screen; the rest of LinkScreens: link_screens.cpp): the picture of its
// inside, the action bar right of it, the text's box or a shop's wares over the picture.

#include "link_screens.h"

#include "../core/paths.h"
#include "../world/people_row.h"
#include <algorithm>

namespace {

using ui::Rect;

constexpr float PICTURE_ASPECT = 16.f / 9.f; // of the files in media/textures/interiors/ (tools/interiors.py)
constexpr size_t MOST_LINES = 2; // of a button's title, of a name

// The lines `text` takes in `width`, at most MOST_LINES.
int linesIn(const Font& font, const std::string& text, float width) {
	return static_cast<int>(std::clamp<size_t>(ui::wrap(font, text, width).size(), 1, MOST_LINES));
}

// Lines centred on `r`, `pitch` apart.
void textBlock(Font& font, const Rect& r, const std::string& text, float width, float pitch) {
	const std::vector<std::string> lines = ui::wrap(font, text, width);
	float y = r.cy() + pitch * static_cast<float>(lines.size() - 1) / 2;
	for (const std::string& line : lines) {
		ui::textMiddle(font, r.cx() - font.TextWidth(line.c_str()) / 2, y, line.c_str(), ui::palette().ink);
		y -= pitch;
	}
}

} // namespace

const NpcRow& LinkScreens::cardPerson(size_t card) const {
	return *people_[shop_.isOpen() ? static_cast<size_t>(picked_) : card]; // a shop's page: its keeper alone
}

ui::TalkLayout LinkScreens::buildingLayout(const Rect& area) {
	const int fixed = inSubmenu() ? 2 : 1;
	std::vector<ui::TalkTitle> titles;
	titles.reserve(options_.size());
	for (size_t i = 0; i < options_.size(); i++) {
		const bool icon = !shop_.isOpen() && choices_[i].icon != TalkOption::Icon::None;
		const float well = icon ? ui::TALK_ICON_WELL : 0.f;
		titles.push_back(
			{small_.TextWidth(options_[i].c_str()), well, linesIn(small_, options_[i], ui::buttonTextW(well))}
		);
	}
	const int people = shop_.isOpen() ? 1 : static_cast<int>(people_.size());
	int labelLines = 1;
	for (size_t i = 0; i < static_cast<size_t>(people); i++)
		labelLines = std::max(labelLines, linesIn(small_, cardPerson(i).name, ui::personLabelW(people)));
	if (shop_.isOpen())
		return ui::shopLayout(area, titles, fixed, labelLines);
	ui::TalkLayout l = ui::buildingLayout(area, people, titles, fixed, page_, labelLines);
	page_ = l.tilePage;
	pages_ = l.tilePages;
	const TextLines text = textLines(textWidth(l));
	const std::string heading = textHeading();
	float widest = heading.empty() ? 0.f : heading_.TextWidth(heading.c_str());
	for (const std::string& line : text.lines)
		widest = std::max(widest, small_.TextWidth(line.c_str()));
	l.text = ui::textBox(l, !heading.empty(), widest, text.paragraph);
	return l;
}

// Before the party bar, whose message line shows over the picture.
void LinkScreens::drawGround(const ScreenContext& c) {
	ui::screenGround(c.resX, c.resY);
	const std::string name = building_ != nullptr ? building_->picture : "home_baltic"; // a door to no known building
	if (name != pictureName_) {
		pictureName_ = name;
		if (picture_.LoadPNG((MEDIA_DIR "textures/interiors/" + name + ".png").c_str(), TexFilter::Mipmapped) != 0)
			picture_.ClampToEdge();
	}
	const ui::TalkLayout l = talkLayout(c.resX, c.resY);
	// The whole area covered, what is over cut off evenly at both sides.
	const float aspect = l.picture.w / l.picture.h;
	const float u = std::min(1.f, aspect / PICTURE_ASPECT) / 2, v = std::min(1.f, PICTURE_ASPECT / aspect) / 2;
	glDisable(GL_DEPTH_TEST);
	ui::beginCanvas(ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, c.resX, c.resY));
	ui::beginShapes();
	ui::texturedRect(l.picture, picture_.ID(), {1.f, 1.f, 1.f}, 0.5f - u, 0.5f - v, 0.5f + u, 0.5f + v);
	ui::endScreen();
}

void LinkScreens::drawBuilding(const ui::TalkLayout& l, int hoveredPerson, int hoveredOption, ui::Point pointer) {
	ui::ornamentBandUp(l.band);
	ui::field(l.title, 1.f);
	ui::strokeRect(l.title, ui::WOOD, 1.f, 1.5f);
	drawFaces(l, hoveredPerson);
	ui::beginText();
	// The name in the title font where it fits a line, else smaller in two.
	if (titleFont_.TextWidth(title_.c_str()) <= l.title.w - 2.f)
		ui::textCenteredIn(titleFont_, l.title, title_.c_str(), ui::palette().ink);
	else
		textBlock(heading_, l.title, title_, l.title.w - 2.f, 4.f);
	for (size_t i = 0; i < l.people.size(); i++)
		textBlock(small_, l.people[i].label, cardPerson(i).name, l.people[i].label.w, 2.9f);
	ui::beginShapes();
	drawTiles(l, hoveredOption);
	if (shop_.isOpen()) {
		shop_.draw(l, pointer.x, pointer.y, deal(), {&heading_, &small_});
		return;
	}
	if (l.text.w <= 0.f)
		return;
	ui::field(l.text, 0.94f);
	ui::strokeRect(l.text, ui::WOOD_LIGHT, 1.f, 1.f);
	ui::beginText();
	drawText(l);
	ui::beginShapes();
}
