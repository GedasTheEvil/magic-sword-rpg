// bin/mapcheck (plan map-check, design.md Maps, Checks): is every map playable? Loads each map directory named (a
// region or an indoor map, with the maps its links name, from beside it) and runs the checker (src/world/map_check.h):
// the links and their ways back, the arrivals, what the party reaches from them with the movement's own body, the
// movers' triggers, the lights. Prints the errors and warnings (`file:line: message`), with -v the notes too (the
// places only a jump reaches, the places reached). A region with plots or quests' lines (plan map-stages) twice: as a
// new game finds it, and with every quest done and every plot built on. `make check` runs it on content/maps/: no
// warnings on any shipped map. Runs from the repo root (Paths::enterRootDir); the directories are relative to where it
// was started.
//
// Usage: bin/mapcheck [-v] MAPDIR...
// Exit: 0 all well, 1 an error or a warning, 2 usage or the tables do not load.

#include "../../src/core/paths.h"
#include "../../src/model/md3_mesh.h"
#include "../../src/render/flame_light.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/quests.h"
#include "../../src/world/links.h"
#include "../../src/world/map_check.h"
#include "../../src/world/map_stages.h"
#include "../../src/world/tables.h"
#include "../../src/world/decor_row.h"
#include <algorithm>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <print>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr const char* CHEST = "chest_shut"; // its box, shut or open (src/rules/chests.h)

// What blocks the party: the decor row's boxes, else the box round its model's frame 0 (as the game's addObstacle).
std::vector<Obstacle> obstaclesOf(const DecorRow& row, float x, float y, float z, float yawDeg) {
	std::vector<Obstacle> out;
	if (!row.box.solid)
		return out;
	for (const CollisionBox& box : row.box.boxes)
		out.push_back(Obstacle{box, x, y, z, yawDeg, true, true});
	if (!row.box.boxes.empty())
		return out;
	static std::map<std::string, std::optional<CollisionBox>> models;
	auto [it, added] = models.try_emplace(row.model);
	if (added) {
		Md3Mesh mesh;
		if (mesh.Load(Paths::find(MEDIA_DIR "models/decor", row.model + ".md3").c_str())) {
			const XZBox foot = mesh.Footprint(0);
			it->second = boxOfExtents(foot.minX, foot.maxX, foot.minZ, foot.maxZ, mesh.YRange(0).second, 1.f);
		}
	}
	if (it->second) // else tablecheck reports the missing model
		out.push_back(Obstacle{*it->second, x, y, z, yawDeg, true, true});
	return out;
}

// A placed decor's boxes and flame light, its base at height y (the ground's outdoors, its line's indoors).
void addDecor(CheckedMap& map, const Tables& tables, const PlacedDecor& d, float y) {
	const DecorRow* row = tables.decorRow(d.id);
	if (row == nullptr)
		return; // the loader reported it
	for (const Obstacle& o : obstaclesOf(*row, d.x, y, d.z, d.yawDeg))
		map.obstacles.push_back(o);
	if (const std::optional<Flame> f = flameOf(*row, d.x, y, d.z, d.yawDeg, d.line); f && givesLight(f->kind))
		map.lights.push_back({f->x, f->y + FLAME_LIGHT_LIFT, f->z, lightOf(f->kind).radius});
}

// What stands on the region: its decor's and its chests' boxes and lights.
void blockRegion(CheckedMap& map, const Region& region, const Tables& tables) {
	for (const PlacedDecor& d : region.text.decor)
		if (const DecorRow* row = tables.decorRow(d.id)) // the loader reported a missing one
			addDecor(map, tables, d, decorHeight(region, *row, d.x, d.z));
	for (const PlacedChest& c : region.text.chests)
		addDecor(map, tables, {CHEST, c.x, c.z, c.yawDeg, c.line}, region.heightAt(c.x, c.z));
}

// The map in `dir` loaded for the check; none (its errors added) when it does not load.
std::unique_ptr<CheckedMap> loadMap(const std::string& dir, const Tables& tables, std::vector<std::string>& errors) {
	auto map = std::make_unique<CheckedMap>();
	map->dir = dir;
	map->tables = &tables;
	map->maxLights = Lighting::MAX_LIGHTS;
	if (std::filesystem::exists(dir + "/indoor.map")) {
		map->indoor = loadIndoor(dir, tables, errors);
		if (!map->indoor)
			return nullptr;
		for (const IndoorLight& l : map->indoor->lights)
			map->lights.push_back({l.x, l.y, l.z, l.radius});
		for (const PlacedDecor& d : map->indoor->decor)
			addDecor(*map, tables, d, d.y);
		for (const PlacedChest& c : map->indoor->chests) // plan dungeon-chests
			addDecor(*map, tables, {CHEST, c.x, c.z, c.yawDeg, c.line}, c.y);
		return map;
	}
	map->region = loadRegion(dir, tables, errors);
	if (!map->region)
		return nullptr;
	stageRegion(map->region->text, tables, {}, {}); // plan map-stages: as a new game finds it
	blockRegion(*map, *map->region, tables);
	return map;
}

// Plan map-stages: a region with plots or quests' lines once more at the story's other end: every quest done, every
// plot taken by a building as large as may be. None: no such line on it.
std::unique_ptr<CheckedMap> fullMap(const CheckedMap& start, const Tables& tables) {
	if (!start.region || (start.region->text.plots.empty() && start.region->text.gates.empty()))
		return nullptr;
	std::vector<std::string> known; // it loaded before
	auto map = std::make_unique<CheckedMap>();
	map->dir = start.dir;
	map->tables = &tables;
	map->maxLights = start.maxLights;
	map->region = loadRegion(start.dir, tables, known);
	if (!map->region)
		return nullptr;
	RegionText& text = map->region->text;
	const std::vector<Obstacle> blocks = plotBlocks(*map->region);
	fillPlots(text, tables);
	const std::vector<PlacedPlot> plots = std::exchange(text.plots, {}); // the blocks stand for them
	stageRegion(text, tables, {}, {1, [](const std::string&) { return true; }});
	text.plots = plots;
	blockRegion(*map, *map->region, tables);
	map->obstacles.insert(map->obstacles.end(), blocks.begin(), blocks.end());
	return map;
}

void addNew(std::vector<std::string>& all, const std::vector<std::string>& more) {
	for (const std::string& m : more)
		if (!std::ranges::contains(all, m))
			all.push_back(m);
}

} // namespace

int main(int argc, char** argv) {
	Paths::enterRootDir();
	std::vector<std::string> dirs;
	bool verbose = false, usage = false;
	for (int i = 1; i < argc; i++) {
		const std::string arg = argv[i];
		if (arg == "-v")
			verbose = true;
		else if (arg.starts_with("-"))
			usage = true;
		else
			dirs.push_back(Paths::fromLaunchDir(arg));
	}
	if (usage || dirs.empty()) {
		std::println(stderr, "usage: bin/mapcheck [-v] MAPDIR...");
		return 2;
	}
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	const std::optional<PartyTables> partyTables = loadPartyTables(TABLES_DIR, errors); // the quests that open ways
	if (!tables || !partyTables) {
		for (const std::string& e : errors)
			std::println(stderr, "{}", e);
		return 2;
	}
	// Every map loaded once, by directory; the links' maps beside the one that names them. A linked map's load errors
	// are its own check's (a link to a map that does not load is an error of the link).
	std::map<std::string, std::unique_ptr<CheckedMap>> loaded;
	std::vector<std::string> linkedErrors;
	auto load = [&](const std::string& dir, std::vector<std::string>& loadErrors) -> const CheckedMap* {
		const std::string key = std::filesystem::path(dir).lexically_normal().string();
		auto [it, added] = loaded.try_emplace(key);
		if (added)
			it->second = loadMap(key, *tables, loadErrors);
		return it->second.get();
	};
	for (const std::string& dir : dirs)
		load(dir, errors); // first, so their load errors are reported
	int warnings = 0;
	for (const std::string& dir : dirs) {
		const CheckedMap* map = load(dir, errors);
		if (map == nullptr)
			continue;
		const FindMap find = [&](const std::string& name) { return load(siblingMap(dir, name), linkedErrors); };
		MapReport report = checkMap(*map, find);
		if (const auto full = fullMap(*map, *tables)) { // plan map-stages
			const MapReport more = checkMap(*full, find);
			addNew(report.errors, more.errors);
			addNew(report.warnings, more.warnings);
		}
		checkCoaches(*map, *tables, find, errors);
		checkMusic(*map, MEDIA_DIR "sounds/music/", errors); // plan map-music
		checkAmbience(*map, MEDIA_DIR "sounds/nature/", errors); // plan nature-ambience
		if (map->region)
			checkEdgeQuests(*partyTables, *map->region, map->dir, errors); // plan travel-locks
		errors.insert(errors.end(), report.errors.begin(), report.errors.end());
		for (const std::string& w : report.warnings)
			std::println(stderr, "{}", w);
		warnings += static_cast<int>(report.warnings.size());
		if (verbose)
			for (const std::string& n : report.notes)
				std::println("{}", n);
	}
	for (const std::string& e : errors)
		std::println(stderr, "{}", e);
	if (!errors.empty() || warnings > 0)
		std::println(
			stderr,
			"mapcheck: {} error{}, {} warning{}",
			errors.size(),
			errors.size() == 1 ? "" : "s",
			warnings,
			warnings == 1 ? "" : "s"
		);
	return errors.empty() && warnings == 0 ? 0 : 1;
}
