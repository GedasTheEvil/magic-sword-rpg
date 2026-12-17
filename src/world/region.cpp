#include "region.h"

#include "png_grid.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <sstream>

namespace {

std::string kindList() {
	std::string list;
	for (const char* name : SURFACE_NAMES)
		list += (list.empty() ? "" : ", ") + std::string(name);
	return list;
}

// The once-only lines and where they were, for "twice" errors and the missing ones.
struct Seen {
	int region = 0, heights = 0, surfaces = 0, water = 0, start = 0;
};

bool once(int& seenAt, const MapLine& line, MapErrors& errors) {
	if (seenAt != 0) {
		errors.add(line.number, "'" + line.words[0] + "' again (first on line " + std::to_string(seenAt) + ")");
		return false;
	}
	seenAt = line.number;
	return true;
}

void readSurface(const MapLine& line, RegionText& text, MapErrors& errors) {
	LineReader r(line, errors, "surface INDEX KIND");
	const int index = r.integer(1, "index");
	if (!r.ok())
		return;
	const std::optional<SurfaceKind> kind = surfaceKindNamed(r.word(2));
	if (index < 0 || index > 255)
		errors.add(line.number, "surface index " + std::to_string(index) + " is not 0 to 255");
	else if (!kind)
		errors.add(line.number, "unknown surface kind '" + r.word(2) + "' (" + kindList() + ")");
	else if (text.legend[static_cast<size_t>(index)])
		errors.add(line.number, "surface " + std::to_string(index) + " again");
	else
		text.legend[static_cast<size_t>(index)] = kind;
}

void readEdge(const MapLine& line, RegionText& text, MapErrors& errors) {
	LineReader r(line, errors, "edge SIDE REGION DAYS");
	const int days = r.integer(3, "days");
	if (!r.ok())
		return;
	const auto side = std::find(SIDE_NAMES.begin(), SIDE_NAMES.end(), r.word(1));
	if (side == SIDE_NAMES.end()) {
		errors.add(line.number, "unknown side '" + r.word(1) + "' (north, east, south, west)");
		return;
	}
	RegionEdge& edge = text.edges[static_cast<size_t>(side - SIDE_NAMES.begin())];
	if (edge.line != 0)
		errors.add(line.number, "edge " + r.word(1) + " again (first on line " + std::to_string(edge.line) + ")");
	else if (days < 1)
		errors.add(line.number, "travel days must be 1 or more");
	else
		edge = {r.word(2), days, line.number};
}

void readMonster(const MapLine& line, RegionText& text, MapErrors& errors) {
	LineReader r(line, errors, "monster ID X Z [count N] [radius METRES] [wander METRES]");
	PlacedMonster m{r.word(1), r.number(2, "x"), r.number(3, "z"), 1, 0.f, line.number};
	m.count = r.optionInteger("count", 1);
	m.radius = r.optionNumber("radius", 0.f);
	if (r.has("wander"))
		m.wander = r.optionNumber("wander", 0.f);
	if (!r.ok())
		return;
	if (m.count < 1 || m.radius < 0.f || m.wander.value_or(0.f) < 0.f)
		errors.add(line.number, "count must be 1 or more, radius and wander 0 or more");
	else
		text.monsters.push_back(m);
}

// plan foraging
void readForage(const MapLine& line, RegionText& text, MapErrors& errors) {
	LineReader r(line, errors, "forage ITEM X Z [count N] [radius METRES]");
	const PlacedForage f{
		r.word(1),
		r.number(2, "x"),
		r.number(3, "z"),
		r.optionInteger("count", 1),
		r.optionNumber("radius", 0.f),
		line.number
	};
	if (!r.ok())
		return;
	if (f.count < 1 || f.radius < 0.f)
		errors.add(line.number, "count must be 1 or more, radius 0 or more");
	else
		text.forage.push_back(f);
}

constexpr float GOLDEN_ANGLE = 2.39996f; // as a monster group's spread (monsters.cpp)

// A number that is all of `text`; none otherwise.
std::optional<float> wholeNumber(const std::string& text) {
	float value = 0.f;
	const char* end = text.c_str() + text.size();
	const auto [stop, ec] = std::from_chars(text.c_str(), end, value);
	if (text.empty() || ec != std::errc{} || stop != end || !std::isfinite(value))
		return std::nullopt;
	return value;
}

// `X,Z;X,Z...` into points; false on a bad one.
bool readPath(std::string_view word, std::vector<std::pair<float, float>>& out) {
	size_t at = 0;
	while (at < word.size()) {
		const size_t end = std::min(word.find(';', at), word.size());
		const std::string_view point = word.substr(at, end - at);
		const size_t comma = point.find(',');
		if (comma == std::string_view::npos)
			return false;
		const std::optional<float> x = wholeNumber(std::string(point.substr(0, comma)));
		const std::optional<float> z = wholeNumber(std::string(point.substr(comma + 1)));
		if (!x || !z)
			return false;
		out.emplace_back(*x, *z);
		at = end + 1;
	}
	return !out.empty();
}

void readWalker(const MapLine& line, RegionText& text, MapErrors& errors) {
	LineReader r(line, errors, "walker ID X Z [radius METRES] [path X,Z;X,Z...]");
	PlacedWalker w{r.word(1), r.number(2, "x"), r.number(3, "z"), r.optionNumber("radius", 0.f), {}, line.number};
	const std::string path = r.optionWord("path", "");
	if (!r.ok())
		return;
	if (w.radius < 0.f)
		errors.add(line.number, "radius must be 0 or more");
	else if (!path.empty() && !readPath(path, w.path))
		errors.add(line.number, "path must be points X,Z apart by ';' (path 10,20;14,26)");
	else if (!w.path.empty() && w.radius > 0.f)
		errors.add(line.number, "a walker has a radius or a path, not both");
	else
		text.walkers.push_back(w);
}

void readDoor(const MapLine& line, RegionText& text, MapErrors& errors) {
	const bool toMap = line.words.size() > 3 && line.words[3] == "map";
	LineReader r(line, errors, toMap ? "door X Z map NAME entrance ID [yaw DEG]" : "door X Z screen ID [yaw DEG]");
	RegionDoor door{r.number(1, "x"), r.number(2, "z"), {}, {}, {}, r.optionNumber("yaw", 0.f), line.number};
	if (!r.ok())
		return;
	if (toMap) {
		door.map = r.word(4);
		door.entrance = r.word(6);
	} else
		door.screen = r.word(4);
	text.doors.push_back(door);
}

} // namespace

RegionText parseRegionText(std::string_view source, MapErrors& errors) {
	RegionText text;
	Seen seen;
	for (const MapLine& line : splitMapLines(source)) {
		const std::string& keyword = line.words[0];
		if (keyword == "region") {
			LineReader r(line, errors, "region NAME");
			if (r.ok() && once(seen.region, line, errors))
				text.name = r.word(1);
		} else if (keyword == "heights") {
			LineReader r(line, errors, "heights FILE scale METRES base METRES");
			const float scale = r.number(3, "scale"), base = r.number(5, "base");
			if (!r.ok() || !once(seen.heights, line, errors))
				continue;
			if (scale <= 0.f)
				errors.add(line.number, "scale must be above 0");
			text.heightsFile = r.word(1);
			text.heightScale = scale;
			text.heightBase = base;
		} else if (keyword == "surfaces") {
			LineReader r(line, errors, "surfaces FILE");
			if (r.ok() && once(seen.surfaces, line, errors))
				text.surfacesFile = r.word(1);
		} else if (keyword == "surface")
			readSurface(line, text, errors);
		else if (keyword == "water") {
			LineReader r(line, errors, "water HEIGHT");
			const float height = r.number(1, "height");
			if (r.ok() && once(seen.water, line, errors))
				text.water = height;
		} else if (keyword == "edge")
			readEdge(line, text, errors);
		else if (keyword == "start") {
			LineReader r(line, errors, "start X Z [yaw DEG]");
			const RegionStart start{r.number(1, "x"), r.number(2, "z"), r.optionNumber("yaw", 0.f), line.number};
			if (r.ok() && once(seen.start, line, errors))
				text.start = start;
		} else if (keyword == "decor") {
			LineReader r(line, errors, "decor ID X Z [yaw DEG]");
			const PlacedDecor d{r.word(1), r.number(2, "x"), r.number(3, "z"), r.optionNumber("yaw", 0.f), line.number};
			if (r.ok())
				text.decor.push_back(d);
		} else if (keyword == "monster")
			readMonster(line, text, errors);
		else if (keyword == "walker")
			readWalker(line, text, errors);
		else if (keyword == "forage")
			readForage(line, text, errors);
		else if (keyword == "door")
			readDoor(line, text, errors);
		else
			errors.add(line.number, "unknown keyword '" + keyword + "'");
	}
	if (seen.region == 0)
		errors.addFile("no 'region NAME' line");
	if (seen.heights == 0)
		errors.addFile("no 'heights FILE scale METRES base METRES' line");
	if (seen.surfaces == 0)
		errors.addFile("no 'surfaces FILE' line");
	return text;
}

void checkRegionIds(const RegionText& text, const Tables& tables, MapErrors& errors) {
	for (const PlacedDecor& d : text.decor)
		if (tables.decorRow(d.id) == nullptr)
			errors.add(d.line, "unknown decor '" + d.id + "' (not in decor.tsv)");
	for (const PlacedMonster& m : text.monsters)
		if (tables.monster(m.id) == nullptr)
			errors.add(m.line, "unknown monster '" + m.id + "' (not in monsters.tsv)");
	for (const PlacedWalker& w : text.walkers) {
		const NpcRow* row = tables.npc(w.id);
		if (row == nullptr)
			errors.add(w.line, "unknown walker '" + w.id + "' (not in npcs.tsv)");
		else if (row->model.empty())
			errors.add(w.line, "'" + w.id + "' has no model in npcs.tsv: not a walker");
	}
	for (const PlacedForage& f : text.forage) {
		const ItemRow* row = tables.item(f.item);
		if (row == nullptr)
			errors.add(f.line, "unknown item '" + f.item + "' (not in items/)");
		else if (row->plant.empty())
			errors.add(f.line, "'" + f.item + "' has no plant in reagents.tsv: not foraged");
	}
}

std::vector<std::pair<float, float>> forageSpread(const PlacedForage& f) {
	std::vector<std::pair<float, float>> out;
	for (int i = 0; i < f.count; i++) {
		const float r = f.count == 1
							? 0.f
							: f.radius * std::sqrt((static_cast<float>(i) + 0.5f) / static_cast<float>(f.count));
		const float a = GOLDEN_ANGLE * static_cast<float>(i);
		out.emplace_back(f.x + r * std::cos(a), f.z + r * std::sin(a));
	}
	return out;
}

float Region::height(int i, int j) const {
	i = std::clamp(i, 0, width - 1);
	j = std::clamp(j, 0, depth - 1);
	return heights[static_cast<size_t>(j) * static_cast<size_t>(width) + static_cast<size_t>(i)];
}

SurfaceKind Region::surface(int i, int j) const {
	i = std::clamp(i, 0, width - 1);
	j = std::clamp(j, 0, depth - 1);
	return surfaces[static_cast<size_t>(j) * static_cast<size_t>(width) + static_cast<size_t>(i)];
}

float Region::heightAt(float x, float z) const {
	const float gx = std::clamp(x / CELL_METRES, 0.f, static_cast<float>(width - 1));
	const float gz = std::clamp(z / CELL_METRES, 0.f, static_cast<float>(depth - 1));
	const int i = static_cast<int>(gx), j = static_cast<int>(gz);
	const float fx = gx - static_cast<float>(i), fz = gz - static_cast<float>(j);
	const float north = height(i, j) + (height(i + 1, j) - height(i, j)) * fx;
	const float south = height(i, j + 1) + (height(i + 1, j + 1) - height(i, j + 1)) * fx;
	return north + (south - north) * fz;
}

SurfaceKind Region::surfaceAt(float x, float z) const {
	return surface(static_cast<int>(std::floor(x / CELL_METRES)), static_cast<int>(std::floor(z / CELL_METRES)));
}

namespace {

void checkInside(const Region& region, float x, float z, int line, const char* what, MapErrors& errors) {
	if (!region.contains(x, z))
		errors.add(
			line,
			std::string(what) + " outside the region (x 0 to " + std::to_string(static_cast<int>(region.sizeX())) +
				", z 0 to " + std::to_string(static_cast<int>(region.sizeZ())) + ")"
		);
}

} // namespace

void buildRegion(
	Region& region,
	const std::vector<std::uint16_t>& greys,
	int greyWidth,
	int greyDepth,
	const std::vector<std::uint8_t>& indices,
	int indexWidth,
	int indexDepth,
	MapErrors& errors
) {
	const RegionText& text = region.text;
	if (greyWidth > MAX_REGION_CELLS || greyDepth > MAX_REGION_CELLS || greyWidth < 2 || greyDepth < 2) {
		errors.addFile(
			text.heightsFile + " is " + std::to_string(greyWidth) + " x " + std::to_string(greyDepth) + ", not 2 to " +
			std::to_string(MAX_REGION_CELLS) + " a side"
		);
		return;
	}
	if (indexWidth != greyWidth || indexDepth != greyDepth) {
		errors.addFile(
			text.surfacesFile + " is " + std::to_string(indexWidth) + " x " + std::to_string(indexDepth) + ", " +
			text.heightsFile + " " + std::to_string(greyWidth) + " x " + std::to_string(greyDepth) + ": not the same"
		);
		return;
	}
	region.width = greyWidth;
	region.depth = greyDepth;
	region.heights.resize(greys.size());
	for (size_t c = 0; c < greys.size(); c++)
		region.heights[c] = text.heightBase + static_cast<float>(greys[c]) * text.heightScale;
	region.surfaces.assign(indices.size(), SurfaceKind::Grass);
	std::array<bool, 256> reported{};
	for (size_t c = 0; c < indices.size(); c++) {
		const std::optional<SurfaceKind> kind = text.legend[indices[c]];
		if (kind)
			region.surfaces[c] = *kind;
		else if (!reported[indices[c]]) {
			reported[indices[c]] = true;
			const auto x = static_cast<int>(c % static_cast<size_t>(greyWidth));
			const auto y = static_cast<int>(c / static_cast<size_t>(greyWidth));
			errors.addFile(
				text.surfacesFile + " uses index " + std::to_string(indices[c]) + " (first at pixel " +
				std::to_string(x) + ", " + std::to_string(y) + ") without a 'surface " + std::to_string(indices[c]) +
				" KIND' line"
			);
		}
	}
	if (text.start)
		checkInside(region, text.start->x, text.start->z, text.start->line, "the start is", errors);
	for (const PlacedDecor& d : text.decor)
		checkInside(region, d.x, d.z, d.line, ("decor " + d.id + " is").c_str(), errors);
	for (const PlacedMonster& m : text.monsters)
		checkInside(region, m.x, m.z, m.line, ("monster " + m.id + " is").c_str(), errors);
	for (const PlacedWalker& w : text.walkers) {
		checkInside(region, w.x, w.z, w.line, ("walker " + w.id + " is").c_str(), errors);
		for (const auto& [x, z] : w.path)
			checkInside(region, x, z, w.line, ("walker " + w.id + "'s path is").c_str(), errors);
	}
	for (const PlacedForage& f : text.forage)
		checkInside(region, f.x, f.z, f.line, ("forage " + f.item + " is").c_str(), errors);
	for (const RegionDoor& d : text.doors)
		checkInside(region, d.x, d.z, d.line, "the door is", errors);
}

std::optional<Region> loadRegion(const std::string& dir, const Tables& tables, std::vector<std::string>& errors) {
	const std::string path = dir + "/region.map";
	MapErrors fileErrors(path);
	std::ifstream in(path);
	if (!in) {
		errors.push_back("cannot read " + path);
		return std::nullopt;
	}
	std::stringstream source;
	source << in.rdbuf();
	Region region;
	region.text = parseRegionText(source.str(), fileErrors);
	checkRegionIds(region.text, tables, fileErrors);
	if (fileErrors.empty()) {
		const PngGrid<std::uint16_t> greys = readGrey16Png(dir + "/" + region.text.heightsFile);
		const PngGrid<std::uint8_t> indices = readIndexedPng(dir + "/" + region.text.surfacesFile);
		if (!greys.error.empty())
			fileErrors.addFile(greys.error);
		if (!indices.error.empty())
			fileErrors.addFile(indices.error);
		if (fileErrors.empty())
			buildRegion(
				region,
				greys.cells,
				greys.width,
				greys.height,
				indices.cells,
				indices.width,
				indices.height,
				fileErrors
			);
	}
	errors.insert(errors.end(), fileErrors.all().begin(), fileErrors.all().end());
	if (!fileErrors.empty())
		return std::nullopt;
	return region;
}
