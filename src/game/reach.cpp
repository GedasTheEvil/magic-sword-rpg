#include "exploration.h"
#include "../rules/builders.h"
#include "../rules/camp.h"
#include "../world/people_row.h"
#include "../world/walkers.h"
#include <algorithm>
#include <cmath>
#include <ranges>

// The rows of the list (reach.h), in ReachKind's order. What differs between the kinds on purpose is in their rows.
const std::array<ReachTarget, REACH_TARGETS>& Exploration::reachTargets() {
	static constexpr std::array<ReachTarget, REACH_TARGETS> TARGETS = {{
		{
			.kind = ReachKind::Corpse, // plans monster-combat, monster-loot
			.inReach = [](const Exploration& e) { return e.p_.fight.state().corpseInReach(e.fightParty()); },
			.use = [](Exploration& e, int corpse) { e.p_.fight.loot(e.fightParty(), corpse, e.p_.game.selected); },
			.under =
				[](const Exploration& e, const ViewRay& ray) {
					const int i = e.p_.fight.state().pick(ray);
					return i >= 0 && e.p_.fight.state().isCorpse(i) ? i : -1;
				},
		},
		{
			.kind = ReachKind::Villager, // plan village-walkers
			.inReach = [](const Exploration& e) { return e.p_.villagers.inReach(e.partySpot(), e.p_.game.cam.yawDeg); },
			.use = [](Exploration& e, int walker) { e.talkTo(walker); },
			.under = [](const Exploration& e, const ViewRay& ray) { return e.p_.villagers.pick(ray); },
			.reaches =
				[](const Exploration& e, int walker) {
					const Walker& w = e.p_.villagers.walker(walker);
					const Body& body = e.p_.game.cam.body;
					return std::hypot(w.x - body.x, w.z - body.z) <=
						   WalkerTuning::TALK_REACH + WalkerTuning::RADIUS + BodyTuning::RADIUS;
				},
			.tooFar = [](const Exploration& e,
						 int walker) { return e.p_.villagers.walker(walker).row->name + " is too far to talk to"; },
		},
		{
			.kind = ReachKind::Door, // plan map-links
			.inReach = [](
						   const Exploration& e
					   ) { return doorInReach(e.p_.scene.doors, e.p_.game.cam.body, e.p_.game.cam.yawDeg); },
			.use = [](Exploration& e,
					  int) { e.trip_ = UseDoor(*e.p_.world, e.p_.scene, e.p_.game.cam, e.p_.game.mapDir, e.p_.links); },
			.look = [](const Exploration& e, const ViewRay& ray, float nearest) { return e.lookAtDoor(ray, nearest); },
			.hint = [](const Exploration& e, int door) { return DoorHint(*e.p_.world, e.p_.tables, door); },
		},
		{
			.kind = ReachKind::Chest, // plan dungeon-chests; a look names its decor
			.inReach = [](
						   const Exploration& e
					   ) { return e.p_.game.chests.inReach(e.p_.game.cam.body, e.p_.game.cam.yawDeg, e.sight()); },
			.use = [](Exploration& e, int chest) { e.openChest(chest); },
			.under =
				[](const Exploration& e, const ViewRay& ray) { // not one behind a wall
					const std::optional<ChestState::Hit> hit = e.p_.game.chests.pick(ray);
					const float t = hit ? hit->distance : 0.f;
					return hit && e.sight()(ray.x + ray.dx * t, ray.y + ray.dy * t, ray.z + ray.dz * t) ? hit->chest
																										: -1;
				},
			.reaches =
				[](const Exploration& e, int chest) {
					return e.p_.game.chests.reaches(static_cast<size_t>(chest), e.p_.game.cam.body, e.sight());
				},
			.tooFar = [](const Exploration&, int) { return std::string("The chest is too far"); },
			.refresh = [](Exploration& e) { ShowChests(e.p_.game.chests, e.p_.scene); },
			.hint =
				[](const Exploration& e, int chest) {
					const TrapState& traps = e.p_.game.traps;
					const int trap = traps.ofChest(chest);
					return trap >= 0 && traps.seen(static_cast<size_t>(trap))
							   ? traps.hint(static_cast<size_t>(trap))
							   : e.p_.game.chests.hint(static_cast<size_t>(chest));
				},
		},
		{
			.kind = ReachKind::Trap, // plan traps-secret-doors
			.inReach =
				[](const Exploration& e) { return e.p_.game.traps.inReach(e.p_.game.cam.body, e.p_.game.cam.yawDeg); },
			.use = [](Exploration& e, int trap) { e.disarm(trap); },
			.refresh = [](Exploration& e) { e.updateTraps(); },
			.hint = [](const Exploration& e, int trap) { return e.p_.game.traps.hint(static_cast<size_t>(trap)); },
		},
		{
			.kind = ReachKind::Plant, // plan foraging
			.inReach =
				[](const Exploration& e) {
					const Camera& cam = e.p_.game.cam;
					return e.p_.game.forage.inReach(cam.body.x, cam.body.z, cam.yawDeg);
				},
			.use = [](Exploration& e, int plant) { e.pickPlant(plant); },
			.under = [](const Exploration& e, const ViewRay& ray) { return e.plantAt(ray); },
			.reaches =
				[](const Exploration& e, int plant) {
					const Body& body = e.p_.game.cam.body;
					return e.p_.game.forage.reaches(static_cast<size_t>(plant), body.x, body.z);
				},
			.tooFar =
				[](const Exploration& e, int plant) {
					return "The " + e.p_.game.forage.spots()[static_cast<size_t>(plant)].plant->name + " is too far";
				},
			.look = [](const Exploration& e, const ViewRay& ray, float nearest) { return e.lookAtPlant(ray, nearest); },
			.refresh = [](Exploration& e) { e.hidePicked(); },
			.hint =
				[](const Exploration& e, int plant) {
					return plantHint(e.p_.game.party, e.p_.game.forage.spots()[static_cast<size_t>(plant)]);
				},
		},
		{
			.kind = ReachKind::FruitTree, // plan map-items; a look names its decor
			.inReach =
				[](const Exploration& e) {
					const GameState& g = e.p_.game;
					return g.fruitTrees.inReach(g.cam.body.x, g.cam.body.z, g.cam.yawDeg, g.time.day());
				},
			.use = [](Exploration& e, int tree) { e.pickFruit(tree); },
			.under = [](const Exploration& e,
						const ViewRay& ray) { return e.p_.game.fruitTrees.under(ray, e.p_.game.time.day()); },
			.reaches =
				[](const Exploration& e, int tree) {
					const Body& body = e.p_.game.cam.body;
					return e.p_.game.fruitTrees.reaches(static_cast<size_t>(tree), body.x, body.z);
				},
			.tooFar =
				[](const Exploration& e, int tree) {
					return "The " + e.p_.game.fruitTrees.trees()[static_cast<size_t>(tree)].tree->name + " is too far";
				},
			.refresh = [](Exploration& e) { ShowFruit(e.p_.game.fruitTrees, e.p_.game.time.day(), e.p_.scene); },
			.hint =
				[](const Exploration& e, int tree) {
					const FruitTreeState& trees = e.p_.game.fruitTrees;
					const auto i = static_cast<size_t>(tree);
					return fruitHint(trees.trees()[i], trees.stand(i, e.p_.game.time.day()));
				},
		},
		{
			.kind = ReachKind::Camp, // plan fort-steward
			.inReach = [](const Exploration& e) { return e.plots_.campHere() != nullptr ? 0 : -1; },
			.use = [](Exploration& e, int) { e.plotsDid(e.plots_.putUpCamp()); },
			.hint = [](const Exploration&, int) { return std::string(CAMP_HINT); },
		},
		{
			.kind = ReachKind::Site, // plan fort-church
			.inReach = [](const Exploration& e) { return e.plots_.buildingSite() != nullptr ? 0 : -1; },
			.use = [](Exploration& e, int) { e.plotsDid(e.plots_.beginBuilding()); },
			.hint = [](const Exploration& e,
					   int) { return siteHint(e.p_.tables, e.p_.game.party, *e.plots_.buildingSite()); },
		},
		{
			.kind = ReachKind::Switch, // plan map-movers
			.inReach =
				[](const Exploration& e) {
					const Indoors* in = e.indoors();
					return in != nullptr ? in->movers->switchInReach(e.p_.game.cam.body, e.p_.game.cam.yawDeg) : -1;
				},
			.hint = [](const Exploration&, int) { return std::string("A switch: Space to pull"); },
		},
		{
			.kind = ReachKind::SecretDoor, // plan traps-secret-doors
			.inReach =
				[](const Exploration& e) {
					const Indoors* in = e.indoors();
					return in != nullptr ? in->movers->secretInReach(e.p_.game.cam.body, e.p_.game.cam.yawDeg) : -1;
				},
			.hint = [](const Exploration& e, int door) { // none for one the party has not perceived
				const int seen = e.p_.game.traps.seenDoor(door);
				return seen >= 0 ? e.p_.game.traps.hint(static_cast<size_t>(seen)) : std::string();
			},
		},
	}};
	static_assert(std::ranges::all_of(std::views::iota(size_t{0}, REACH_TARGETS), [](size_t i) {
		return TARGETS[i].kind == static_cast<ReachKind>(i);
	}));
	return TARGETS;
}
