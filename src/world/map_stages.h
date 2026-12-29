#ifndef MAP_STAGES_H
#define MAP_STAGES_H

#include "collision.h"
#include "region.h"
#include "tables_fwd.h"
#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

// Map content that follows the story (plan map-stages, design.md Maps), GL-free. A region's plots stand in one of four
// states, and its `from QUEST` / `until QUEST` lines are there or not. stageRegion turns that into plain decor and
// doors as the map is loaded, so that what blocks, the walk grid, the monsters and the villagers know nothing of it.
// What stands is made anew when the party arrives or has let time pass (StagesStale, exploration.cpp), never before its
// eyes.

enum class PlotState : std::uint8_t { Ruin, Scaffold, Built, Burnt };
constexpr std::array<const char*, 4> PLOT_STATE_NAMES = {"ruin", "scaffold", "built", "burnt"};

// What was done on a plot (MapState::plots, by the plot's id; saved). None: a ruin.
struct PlotWork {
	std::string building; // a plot_buildings.tsv row; empty: a ruin
	std::string craftsman; // the npcs.tsv id who keeps it; empty: everyone npcs.tsv puts in the building
	int readyDay = 0; // the clock's day its door opens
	bool burnt = false;
	[[nodiscard]] bool operator==(const PlotWork&) const = default;
};
using PlotWorks = std::map<std::string, PlotWork>;

[[nodiscard]] PlotState plotState(const PlotWork& work, int day);

// When: the clock's day, the quests done. The default: a new game's first day.
struct StageTime {
	int day = 1;
	std::function<bool(const std::string& quest)> done; // null: none is
};

// Whether a building may be ordered on a plot: Taken (something stands there or is being built), Fixed (the plot takes
// only its own building, or the building has its own plot), Elsewhere (it stands on another plot, is being built there
// or burnt there).
enum class PlotCheck : std::uint8_t { Ok, NoPlot, NoBuilding, Taken, Fixed, Elsewhere };
[[nodiscard]] PlotCheck canOrder(
	const RegionText& text,
	const Tables& tables,
	const PlotWorks& works,
	const std::string& plot,
	const std::string& building,
	int day
);
// Orders it if canOrder allows it: a scaffold from now on, ready after the building's days. A burnt one is built again
// the same way.
PlotCheck orderBuilding(
	const RegionText& text,
	const Tables& tables,
	PlotWorks& works,
	const std::string& plot,
	const std::string& building,
	const std::string& craftsman,
	int day
);
// Pulls down what stands on the plot, burnt or not (plan fort-buildings): a ruin again. False for a ruin, for what is
// going up, and on a plot with a building of its own (`fixed`).
bool pullDown(const RegionText& text, PlotWorks& works, const std::string& plot, int day);
// A built one burns down; false for anything else, and for one of stone (plan fort-church: a row's `burnt` never).
bool burnPlot(const Tables& tables, PlotWorks& works, const std::string& plot, int day);
// Who keeps the building, wherever its plot is; empty: nobody set.
[[nodiscard]] std::string craftsmanOf(const PlotWorks& works, const std::string& building);

// The region as it stands: the lines of quests to come and of quests past taken out, each plot's model and, built, its
// door put in. The monsters and walkers left keep the keys they had with every line there (saves name them).
void stageRegion(RegionText& text, const Tables& tables, const PlotWorks& works, const StageTime& time);
struct IndoorMap; // indoor.h
// An indoor map as it stands (plan bandit-lair): the chests of quests to come taken out.
void stageIndoor(IndoorMap& map, const StageTime& time);
// Whether the plot's camp stands (plan fort-steward): its quest done, nothing built or being built there, nor burnt.
[[nodiscard]] bool campStands(const PlacedPlot& plot, const PlotWorks& works, const StageTime& time);
// Whether it stands aside meanwhile (plan fort-buildings; PlacedPlot::aside): the plot's building goes up or lies
// burnt.
[[nodiscard]] bool campAside(const PlacedPlot& plot, const PlotWorks& works, const StageTime& time);
// The old fire pit before a plot with a camp, where the tent is put up from (plan fort-steward).
constexpr const char* CAMP_FIRE = "camp_fire_old";
[[nodiscard]] PlanPoint campFire(const PlacedPlot& plot);
// A point `off` the plot's middle: x to its side, z towards its front; `forward` metres to the front.
[[nodiscard]] PlanPoint plotPoint(const PlacedPlot& plot, PlanPoint off);
[[nodiscard]] PlanPoint plotFront(const PlacedPlot& plot, float forward);
// The plot (x, z) lies on, or within `margin` metres of; null: none.
[[nodiscard]] const PlacedPlot* plotAt(const RegionText& text, float x, float z, float margin = 0.f);
// What stageRegion would make of it, in a word to compare: another one, and the map must be loaded anew. The same
// before and after stageRegion.
[[nodiscard]] std::string stageMark(const RegionText& text, const PlotWorks& works, const StageTime& time);

// For the checker (bin/mapcheck): every plot taken by a building as large as may be, its door at the front's middle. A
// map playable so and with its ruins is playable with any building in any state.
void fillPlots(RegionText& text, const Tables& tables);
[[nodiscard]] std::vector<Obstacle> plotBlocks(const Region& region);

// The table's rows: a building of buildings.tsv each, every state's model in decor.tsv with its boxes within the
// footprint, the way from the front to the door free.
void checkPlotBuildings(const std::vector<PlotBuildingRow>& rows, const Tables& tables, MapErrors& errors);
// The region's plots: their fixed buildings, the ground under them level and dry, nothing else on them.
void checkPlots(const Region& region, const Tables& tables, MapErrors& errors);

#endif
