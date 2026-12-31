#include "fort_plots.h"
#include "../core/paths.h"
#include "../rules/builders.h"
#include "../rules/camp.h"
#include "../rules/fort.h"
#include "../rules/inventory.h"
#include "../world/map_stages.h"
#include "../world/map_state.h"
#include <tuple>
#include <utility>

FortPlots::FortPlots(
	const Tables& tables,
	const PartyTables& partyTables,
	GameState& game,
	const std::unique_ptr<World>& world
)
	: tables_(tables), partyTables_(partyTables), game_(game), world_(world) {}

const Outdoors* FortPlots::outdoors() const { return std::get_if<Outdoors>(world_.get()); }

const QuestRow* FortPlots::campHere() const {
	const Outdoors* out = outdoors();
	if (out == nullptr)
		return nullptr;
	const std::string map = mapName(game_.mapDir);
	const Body& body = game_.cam.body;
	return campToRaise(partyTables_, game_.party, out->region.text, plotWorks(game_.maps, map), map, body.x, body.z);
}

FortPlots::Done FortPlots::putUpCamp() {
	const QuestRow* quest = campHere();
	if (quest == nullptr)
		return {};
	const auto cells = [](const ItemRow& item) { return itemCellsOf(item, MEDIA_DIR); };
	raised_ = quest;
	// The tent stands from the next frame on.
	return {raiseCamp(tables_, partyTables_, game_.party, game_.selected, *quest, cells).message, true};
}

const QuestRow* FortPlots::takeRaised() { return std::exchange(raised_, nullptr); }

const QuestRow* FortPlots::buildingSite() const {
	const Outdoors* out = outdoors();
	if (out == nullptr)
		return nullptr;
	const GameState& g = game_;
	const std::string map = mapName(g.mapDir);
	const Body& body = g.cam.body;
	return siteHere(
		tables_,
		partyTables_,
		g.party,
		out->region.text,
		plotWorks(g.maps, map),
		body.x,
		body.z,
		g.time.day()
	);
}

FortPlots::Done FortPlots::beginBuilding() {
	const QuestRow* quest = buildingSite();
	if (quest == nullptr)
		return {};
	GameState& g = game_;
	const Body& body = g.cam.body;
	const RegionText& text = outdoors()->region.text;
	PlotWorks& works = g.maps[mapName(g.mapDir)].plots;
	const SiteWork work = startBuilding(tables_, g.party, text, works, *quest, body.x, body.z, g.time.day());
	return {work.message, work.begun}; // the scaffold stands from the next frame on
}

std::vector<std::string> FortPlots::finishBuildings() {
	GameState& g = game_;
	std::vector<std::string> said = buildingsDone(tables_, partyTables_, g.party, g.maps, g.time.day());
	for (std::string& fort : settleFort(tables_, partyTables_, g.party, g.maps, g.time.day()))
		said.push_back(std::move(fort)); // plan fort-buildings
	return said;
}

FortDesk FortPlots::fortDesk() {
	const Outdoors* out = outdoors();
	if (out == nullptr || mapName(game_.mapDir) != FORT_MAP)
		return {};
	return {&out->region.text, &game_.maps[FORT_MAP].plots, game_.time.day(), {}};
}

void FortPlots::plotChanged(const std::string& plot) {
	const Region& region = outdoors()->region;
	Body& body = game_.cam.body;
	const PlacedPlot* under = plotAt(region.text, body.x, body.z, BodyTuning::RADIUS * 2.f);
	if (under == nullptr || under->id != plot || !under->aside)
		return;
	// The tent the party was in goes beside its plot: out before it, not under the scaffold.
	constexpr float BEFORE_TENT = 4.f; // metres from the tent's middle
	PlacedPlot beside = *under;
	std::tie(beside.x, beside.z) = *under->aside;
	const PlanPoint at = plotFront(beside, BEFORE_TENT);
	body.x = at.x;
	body.z = at.z;
	body.feet = region.heightAt(at.x, at.z);
}

std::string FortPlots::craftsman(const std::string& building) {
	return craftsmanOf(game_.maps[mapName(game_.mapDir)].plots, building);
}
