#include "map_stages.h"
#include "body.h"
#include "decor_row.h"
#include "indoor.h"
#include "people_row.h"
#include "plot_row.h"
#include "map_lines.h"
#include "tables.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <tuple>

namespace {

constexpr float HALF = PLOT_METRES / 2.f;
constexpr float WAY_HALF = 0.9f; // half the way's width from the front to the door: the party's and some room
constexpr float LEVEL = 0.5f; // metres the ground under a plot may rise and fall: a step
constexpr float BLOCK_HEIGHT = 6.f;

// The plot's whole footprint as a box.
Obstacle blockOf(const PlacedPlot& p, float y) {
	return {CollisionBox{HALF, HALF, 0.f, 0.f, BLOCK_HEIGHT}, p.x, y, p.z, p.yawDeg, true, true};
}

// A door on the plot, `forward` metres from its middle to the front; its way out is the front's.
RegionDoor doorOn(const PlacedPlot& p, float forward, const std::string& building) {
	const PlanPoint at = plotFront(p, forward);
	RegionDoor door;
	door.x = at.x;
	door.z = at.z;
	door.screen = building;
	door.yawDeg = p.yawDeg + 180.f; // a model at yaw 0 faces south, the party's yaw 0 is north
	door.line = p.line;
	return door;
}

// How far a model's boxes come to its front: where its door is.
float frontOf(const Tables& tables, const std::string& decor) {
	float front = 0.f;
	if (const DecorRow* row = tables.decorRow(decor))
		for (const CollisionBox& b : row->box.boxes)
			front = std::max(front, b.offZ + b.halfZ);
	return front;
}

const PlotWork& workOn(const PlotWorks& works, const std::string& plot) {
	static const PlotWork NONE;
	const auto it = works.find(plot);
	return it == works.end() ? NONE : it->second;
}

bool stands(const LineGate& gate, const StageTime& time) {
	const auto done = [&time](const std::string& quest) { return time.done && time.done(quest); };
	return (gate.from.empty() || done(gate.from)) && (gate.until.empty() || !done(gate.until));
}

// Their keys as the game counts them (lineKey), set, so that a line taken out does not shift the others'.
template <class Placed> void fixKeys(std::vector<Placed>& lines) {
	std::map<std::string, int> ordinals;
	for (Placed& p : lines)
		p.key = lineKey(ordinals, p.id, p.key);
}

// A state's model: its row there, its boxes given and within the footprint.
const DecorRow*
checkModel(const std::string& id, const char* column, int line, const Tables& tables, MapErrors& errors) {
	const DecorRow* row = tables.decorRow(id);
	if (row == nullptr) {
		errors.add(line, std::format("{}: '{}' is not in decor.tsv", column, id));
		return nullptr;
	}
	if (row->box.solid && row->box.boxes.empty())
		errors.add(line, std::format("{}: '{}' needs its boxes (or none) in decor.tsv", column, id));
	for (const CollisionBox& b : row->box.boxes)
		if (std::abs(b.offX) + b.halfX > HALF || std::abs(b.offZ) + b.halfZ > HALF)
			errors.add(line, std::format("{}: '{}' has a box off the plot ({} m a side)", column, id, PLOT_METRES));
	return row;
}

} // namespace

PlotState plotState(const PlotWork& work, int day) {
	if (work.building.empty())
		return PlotState::Ruin;
	if (work.burnt)
		return PlotState::Burnt;
	return day >= work.readyDay ? PlotState::Built : PlotState::Scaffold;
}

PlotCheck canOrder(
	const RegionText& text,
	const Tables& tables,
	const PlotWorks& works,
	const std::string& plot,
	const std::string& building,
	int day
) {
	const auto placed = std::ranges::find(text.plots, plot, &PlacedPlot::id);
	if (placed == text.plots.end())
		return PlotCheck::NoPlot;
	if (tables.plotBuilding(building) == nullptr)
		return PlotCheck::NoBuilding;
	const PlotState state = plotState(workOn(works, plot), day);
	if (state == PlotState::Scaffold || state == PlotState::Built)
		return PlotCheck::Taken;
	if (!placed->fixed.empty() && placed->fixed != building)
		return PlotCheck::Fixed;
	for (const PlacedPlot& p : text.plots)
		if (p.id != plot && p.fixed == building)
			return PlotCheck::Fixed;
	for (const auto& [id, work] : works)
		if (id != plot && work.building == building)
			return PlotCheck::Elsewhere;
	return PlotCheck::Ok;
}

PlotCheck orderBuilding(
	const RegionText& text,
	const Tables& tables,
	PlotWorks& works,
	const std::string& plot,
	const std::string& building,
	const std::string& craftsman,
	int day
) {
	const PlotCheck check = canOrder(text, tables, works, plot, building, day);
	if (check == PlotCheck::Ok)
		works[plot] = {building, craftsman, day + tables.plotBuilding(building)->days, false};
	return check;
}

bool burnPlot(const Tables& tables, PlotWorks& works, const std::string& plot, int day) {
	const auto it = works.find(plot);
	if (it == works.end() || plotState(it->second, day) != PlotState::Built)
		return false;
	if (const PlotBuildingRow* row = tables.plotBuilding(it->second.building); row != nullptr && row->burnt.empty())
		return false;
	it->second.burnt = true;
	return true;
}

bool pullDown(const RegionText& text, PlotWorks& works, const std::string& plot, int day) {
	const auto placed = std::ranges::find(text.plots, plot, &PlacedPlot::id);
	const auto it = works.find(plot);
	if (placed == text.plots.end() || !placed->fixed.empty() || it == works.end())
		return false;
	if (const PlotState state = plotState(it->second, day); state != PlotState::Built && state != PlotState::Burnt)
		return false;
	works.erase(it);
	return true;
}

std::string craftsmanOf(const PlotWorks& works, const std::string& building) {
	for (const auto& [id, work] : works)
		if (work.building == building)
			return work.craftsman;
	return {};
}

bool campStands(const PlacedPlot& plot, const PlotWorks& works, const StageTime& time) {
	return !plot.camp.empty() && workOn(works, plot.id).building.empty() && time.done && time.done(plot.campFrom);
}

bool campAside(const PlacedPlot& plot, const PlotWorks& works, const StageTime& time) {
	const PlotWork& work = workOn(works, plot.id);
	return plot.aside && !work.building.empty() && plotState(work, time.day) != PlotState::Built && time.done &&
		   time.done(plot.campFrom);
}

PlanPoint plotPoint(const PlacedPlot& plot, PlanPoint off) { return blockOf(plot, 0.f).world(off); }

PlanPoint campFire(const PlacedPlot& plot) { return plotPoint(plot, {-2.5f, HALF + 1.5f}); }

PlanPoint plotFront(const PlacedPlot& plot, float forward) { return plotPoint(plot, {0.f, forward}); }

const PlacedPlot* plotAt(const RegionText& text, float x, float z, float margin) {
	const auto it = std::ranges::find_if(text.plots, [&](const PlacedPlot& p) {
		Obstacle block = blockOf(p, 0.f);
		block.box.halfX += margin;
		block.box.halfZ += margin;
		return block.contains(x, z);
	});
	return it == text.plots.end() ? nullptr : &*it;
}

void stageIndoor(IndoorMap& map, const StageTime& time) {
	std::erase_if(map.chests, [&](const PlacedChest& c) {
		return !c.from.empty() && !(time.done && time.done(c.from));
	});
}

void stageRegion(RegionText& text, const Tables& tables, const PlotWorks& works, const StageTime& time) {
	fixKeys(text.monsters);
	fixKeys(text.walkers);
	const auto gone = [&](const auto& placed) {
		const auto it = text.gates.find(placed.line);
		return it != text.gates.end() && !stands(it->second, time);
	};
	std::erase_if(text.decor, gone);
	std::erase_if(text.monsters, gone);
	std::erase_if(text.walkers, gone);
	std::erase_if(text.doors, gone);
	for (const PlacedPlot& p : text.plots) {
		const PlotWork& work = workOn(works, p.id);
		const PlotBuildingRow* row = tables.plotBuilding(work.building); // null: a ruin, or a row gone since the save
		const PlotState state = row == nullptr ? PlotState::Ruin : plotState(work, time.day);
		std::string model = campStands(p, works, time) ? p.camp : PLOT_RUIN;
		if (state == PlotState::Scaffold)
			model = row->scaffold;
		else if (state == PlotState::Built)
			model = row->built;
		else if (state == PlotState::Burnt && !row->burnt.empty())
			model = row->burnt;
		text.decor.push_back({model, p.x, p.z, p.yawDeg, p.line});
		if (!p.camp.empty() && work.building.empty()) { // plan fort-steward
			const PlanPoint fire = campFire(p);
			text.decor.push_back({CAMP_FIRE, fire.x, fire.z, p.yawDeg, p.line});
			if (campStands(p, works, time))
				text.doors.push_back(doorOn(p, frontOf(tables, p.camp), p.campScreen));
		}
		if (p.aside && campAside(p, works, time)) { // plan fort-buildings
			PlacedPlot beside = p;
			std::tie(beside.x, beside.z) = *p.aside;
			text.decor.push_back({p.camp, beside.x, beside.z, p.yawDeg, p.line});
			text.doors.push_back(doorOn(beside, frontOf(tables, p.camp), p.campScreen));
		}
		if (state == PlotState::Built)
			text.doors.push_back(doorOn(p, row->door, row->building));
	}
}

std::string stageMark(const RegionText& text, const PlotWorks& works, const StageTime& time) {
	std::string mark;
	for (const PlacedPlot& p : text.plots) {
		const PlotWork& work = workOn(works, p.id);
		const PlotState state = plotState(work, time.day);
		mark += std::format("{}={}:{};", p.id, PLOT_STATE_NAMES[static_cast<size_t>(state)], work.building);
		if (campStands(p, works, time)) // plan fort-steward
			mark += "camp;";
	}
	for (const auto& [line, gate] : text.gates)
		mark += stands(gate, time) ? '+' : '-';
	return mark;
}

void fillPlots(RegionText& text, const Tables& tables) {
	if (tables.plotBuildings.empty())
		return;
	for (const PlacedPlot& p : text.plots)
		text.doors.push_back(doorOn(p, HALF, tables.plotBuildings.front().building));
}

std::vector<Obstacle> plotBlocks(const Region& region) {
	std::vector<Obstacle> blocks;
	blocks.reserve(region.text.plots.size());
	for (const PlacedPlot& p : region.text.plots)
		blocks.push_back(blockOf(p, region.heightAt(p.x, p.z)));
	return blocks;
}

void checkPlotBuildings(const std::vector<PlotBuildingRow>& rows, const Tables& tables, MapErrors& errors) {
	if (rows.empty())
		return;
	checkModel(PLOT_RUIN, "every ruin", rows.front().line, tables, errors);
	for (const PlotBuildingRow& row : rows) {
		if (tables.building(row.building) == nullptr)
			errors.add(row.line, "building: '" + row.building + "' is not in buildings.tsv");
		if (!row.burnt.empty())
			checkModel(row.burnt, "burnt", row.line, tables, errors);
		checkModel(row.scaffold, "scaffold", row.line, tables, errors);
		if (row.door <= 0.f || row.door > HALF)
			errors.add(row.line, std::format("door: over 0, at most {} (the plot's front)", HALF));
		const DecorRow* built = checkModel(row.built, "built", row.line, tables, errors);
		if (built == nullptr)
			continue;
		if (std::ranges::any_of(built->box.boxes, [&row](const CollisionBox& b) {
				return b.height > BodyTuning::STEP && std::abs(b.offX) - b.halfX < WAY_HALF &&
					   b.offZ + b.halfZ > row.door + 0.01f;
			}))
			errors.add(row.line, "built: '" + row.built + "' shuts the way from the plot's front to its door");
	}
}

void checkPlots(const Region& region, const Tables& tables, MapErrors& errors) {
	const RegionText& text = region.text;
	for (const PlacedPlot& p : text.plots) {
		if (!p.fixed.empty() && tables.plotBuilding(p.fixed) == nullptr)
			errors.add(p.line, "plot " + p.id + ": fixed: '" + p.fixed + "' is not in plot_buildings.tsv");
		if (!p.camp.empty()) { // plan fort-steward
			checkModel(p.camp, "a plot's camp", p.line, tables, errors);
			checkModel(CAMP_FIRE, "a camp's fire pit", p.line, tables, errors);
			if (tables.building(p.campScreen) == nullptr)
				errors.add(p.line, "plot " + p.id + ": screen: '" + p.campScreen + "' is not in buildings.tsv");
		}
		const Obstacle block = blockOf(p, 0.f);
		float low = region.heightAt(p.x, p.z), high = low;
		bool inside = true;
		constexpr int STEPS = 26; // half a metre each
		for (int i = 0; i <= STEPS; i++)
			for (int k = 0; k <= STEPS; k++) {
				const auto along = [](int n) { return PLOT_METRES * static_cast<float>(n) / STEPS - HALF; };
				const PlanPoint at = block.world({along(i), along(k)});
				inside = inside && region.contains(at.x, at.z);
				low = std::min(low, region.heightAt(at.x, at.z));
				high = std::max(high, region.heightAt(at.x, at.z));
			}
		if (!inside)
			errors.add(p.line, "plot " + p.id + " is partly off the region");
		if (high - low > LEVEL)
			errors.add(
				p.line,
				std::format(
					"plot {}: its ground rises {:.2f} m, at most {} (terrain.py flatten)",
					p.id,
					high - low,
					LEVEL
				)
			);
		if (text.water && low < *text.water)
			errors.add(p.line, "plot " + p.id + " is partly under water");
		for (const PlacedPlot& other : text.plots)
			if (other.line > p.line && std::hypot(other.x - p.x, other.z - p.z) < PLOT_METRES)
				errors.add(other.line, "plot " + other.id + " lies on plot " + p.id);
		const auto free = [&](const auto& lines, const char* what) {
			for (const auto& l : lines)
				if (block.contains(l.x, l.z))
					errors.add(l.line, std::format("{} on plot {}: a plot holds only its building", what, p.id));
		};
		free(text.decor, "decor");
		free(text.chests, "a chest");
		free(text.doors, "a door");
		free(text.items, "an item");
		free(text.forage, "forage");
	}
}
