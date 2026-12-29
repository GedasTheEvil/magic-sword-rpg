#include "exploration.h"
#include "bench.h"
#include "fps_overlay.h"
#include "gl_window.h"
#include "saves.h"
#include "../core/logger.h"
#include "../core/timer.h"
#include "../render/frame_timer.h"
#include "../render/gl/gl_includes.h"
#include "../render/precipitation.h"
#include "../render/ui_draw.h"
#include "../rules/bounties.h"
#include "../rules/builders.h"
#include "../rules/camp.h"
#include "../rules/fort.h"
#include "../rules/character_stats.h"
#include "../rules/combat.h"
#include "../rules/hirelings.h"
#include "../rules/inventory.h"
#include "../rules/knowledge.h"
#include "../rules/magic.h"
#include "../rules/scrolls.h"
#include "../rules/monster_info.h"
#include "../rules/portrait.h"
#include "../rules/quests.h"
#include "../rules/reputation.h"
#include "../rules/save_slots.h"
#include "../rules/travel.h"
#include "../rules/turn_mode.h"
#include "../rules/world_update.h"
#include "../world/bounty_place.h"
#include "../world/calendar.h"
#include "../world/daylight.h"
#include "../world/weather.h"
#include "../world/decor_row.h"
#include "../world/item_row.h"
#include "../world/monster_row.h"
#include "../world/night_lights.h"
#include "../world/people_row.h"
#include "../world/rule_names.h"
#include "../world/spell_row.h"
#include "../rules/party_tables.h"
#include "../rules/quest_row.h"
#include "../world/map_lines.h"
#include "../rules/class_row.h"
#include "../world/tables.h"
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_mouse.h>
#include <algorithm>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <format>
#include <limits>
#include <numbers>
#include <print>
#include <ranges>
#include <type_traits>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>

namespace {

constexpr float MAX_MOVER_SECONDS = 0.1f; // a long frame moves the doors and lifts no farther (as the party)

} // namespace

void EnterMap(
	GameState& game,
	Fight& fight,
	Villagers& villagers,
	const World& world,
	const Tables& tables,
	std::vector<std::string>& errors
) {
	MapState& state = game.maps[common(world).name];
	game.forage.enter(state, ForageSpotsOf(world, tables));
	game.chests.enter(state, ChestsOf(world), tables);
	game.traps = TrapsOf(world, tables, state);
	std::visit(
		[&](const auto& w) { // plan map-screen: its explored grid, kept from an earlier visit
			if constexpr (std::is_same_v<std::decay_t<decltype(w)>, Outdoors>)
				enterExplored(state, w.region);
			else
				enterExplored(state, w.map);
		},
		world
	);
	const auto* outdoors = std::get_if<Outdoors>(&world);
	const auto* indoors = std::get_if<Indoors>(&world);
	const Region* region = outdoors != nullptr ? &outdoors->region : nullptr;
	const std::vector<Obstacle>& decor = common(world).obstacles;
	const MonsterGround ground = outdoors != nullptr  ? MonsterGround(outdoors->region)
								 : indoors != nullptr ? MonsterGround(indoors->map, indoors->marks.get())
													  : MonsterGround();
	clearOldBounties(game.party, common(world).name, state); // plan monthly-bounties
	fight.enter(ground, tables, decor, state, errors);
	if (const Bounty* bounty = region != nullptr ? bountyToPlace(game) : nullptr)
		fight.addBounty(tables, *bounty);
	villagers.enter(region, tables, decor, errors);
	villagers.arrange(game.party, common(world).name, tables); // plan hirelings
	game.faction = common(world).header.faction.value; // plan reputation
	game.tax = taxOf(common(world).header); // plan lesson-prices
	const bool provoked = fight.state().provoked(); // plan village-walkers: attacked once, the villagers stay monsters
	if (provoked || hated(game.party, game.faction))
		fight.join(tables, villagers.leave(), -1, provoked);
	else if (const auto dead = villagers.leaveDead(state.kills); !dead.empty())
		fight.join(tables, dead, -1, false);
}

void StoreMap(GameState& game, const World& world) {
	MapState& state = game.maps[common(world).name];
	game.fight.store(state);
	game.forage.store(state);
	game.chests.store(state);
	game.traps.store(state);
	if (const auto* indoors = std::get_if<Indoors>(&world)) {
		state.movers = indoors->movers->store();
		state.marks = indoors->marks->store();
	}
}

Exploration::Exploration(const Parts& parts)
	: p_(parts), actions_(parts.options.sound),
	  character_(
		  parts.tables,
		  parts.partyTables,
		  parts.game,
		  actions_,
		  [this](int wanted) { select(wanted); },
		  [this](int member, const ItemRow& scroll) { readScroll(member, scroll); }
	  ),
	  spellbook_(
		  parts.tables,
		  parts.partyTables,
		  parts.game,
		  actions_,
		  [this](int wanted) { select(wanted); },
		  [this](const SpellRow& spell) { pickSpell(spell); }
	  ),
	  chest_(
		  parts.tables,
		  parts.partyTables,
		  parts.game,
		  actions_,
		  [this](int wanted) { select(wanted); },
		  [this] { p_.fight.playCoins(); }
	  ),
	  storage_(parts.tables, parts.partyTables, parts.game, actions_, [this](int wanted) { select(wanted); }),
	  map_(parts.tables, parts.game, parts.world), menu_(parts.window, parts.settings),
	  sunOpen_(!Bench::running() && (Scenario::running() || !parts.options.shotPath.empty())),
	  animals_(parts.options.sound, parts.tables, Scenario::running() ? 1U : SDL_GetTicksNS()),
	  soundscape_(parts.music),
	  savedPlay_(parts.game.played) { // a new game: nothing saved; a loaded one: nothing since
	// The screens over the game, the topmost first: the main menu (plan main-menu); a building's screen, a talk or the
	// travel prompt; the rest screen; the map screen (plan map-screen); the character's screen (plan inventory-screen);
	// the spellbook; an open chest (plan chest-screen).
	p_.links.setSelect([this](int wanted) { select(wanted); }); // who trades (plan village-shops)
	p_.links.setPassTime([this](double minutes) { // plans tavern-bed, pirtis
		p_.game.time.minutes += minutes;
		timePassed_ = true;
	});
	p_.links.setBountyPlace([this](Rng& rng) { return bountyPlace(rng); });
	p_.links.setCraftsman([this](const std::string& building) { // plan map-stages
		return craftsmanOf(p_.game.maps[mapName(p_.game.mapDir)].plots, building);
	});
	p_.links.setFort( // plan fort-buildings
		[this] { return fortDesk(); },
		[this](const std::string& plot) { plotChanged(plot); },
		[this] { storage_.open(); }
	);
	screens_.add(menu_);
	screens_.add(p_.links);
	screens_.add(p_.rest);
	screens_.add(map_);
	screens_.add(character_);
	screens_.add(spellbook_);
	screens_.add(chest_);
	screens_.add(storage_);
	character_.open(p_.options.character);
	p_.rest.setContext([this] { return restContext(); });
	// As the window has it, not as the loaded game wants it (plan free-look-load-pointer): the first update then sets
	// it.
	pointerHeld_ = SDL_GetWindowRelativeMouseMode(p_.window.window);
	finishBuildings(); // a script's start; a saved game has said it
	last_ = now_ = GameClock::now();
}

Indoors* Exploration::indoors() const { return std::get_if<Indoors>(p_.world.get()); }

Outdoors* Exploration::outdoors() const { return std::get_if<Outdoors>(p_.world.get()); }

ScreenContext Exploration::screenContext() const {
	ScreenContext c;
	SDL_GetWindowSize(p_.window.window, &c.windowW, &c.windowH);
	p_.window.pixelSize(c.resX, c.resY);
	SDL_GetMouseState(&c.mouse.x, &c.mouse.y);
	c.freeLook = p_.game.cam.freeLook;
	c.pointer = !p_.game.cam.freeLook;
	return c;
}

FightParty Exploration::fightParty() const {
	FightParty
		party{&p_.tables, &p_.partyTables, &p_.game.party, &p_.game.cam.body, p_.game.cam.yawDeg, p_.game.time.minutes};
	for (int i = 0; i < PARTY_SIZE; i++)
		party.done[static_cast<size_t>(i)] = p_.game.turn.done(i);
	return party;
}

PartySpot Exploration::partySpot() const {
	const Camera& cam = p_.game.cam;
	return PartySpot{cam.body.x, cam.body.feet, cam.body.z, cam.eye()};
}

RestContext Exploration::restContext() {
	const RestPlace place = restPlace(
		common(*p_.world).header,
		std::holds_alternative<Indoors>(*p_.world),
		[this](const std::string& quest) { return questDone(p_.game.party, quest); }
	);
	bool enemies = enemiesNear_;
	if (const Outdoors* out = outdoors(); enemies && out != nullptr) { // plan fort-steward
		const Body& body = p_.game.cam.body;
		const StageTime time = stageTimeOf(p_.game.party, p_.game.time);
		enemies = !byCamp(out->region.text, p_.game.maps[mapName(p_.game.mapDir)].plots, time, body.x, body.z);
	}
	return RestContext{&p_.game.party, &p_.game.time, &p_.tables.months, &p_.tables.weekdays, enemies, place};
}

Scenario::View Exploration::scenarioView() const {
	const Screen* top = screens_.top();
	const FightState& fight = p_.fight.state();
	Scenario::View view{
		p_.window.window,
		&p_.game,
		character_.member(),
		spellbook_.isOpen(),
		top != nullptr ? top->name() : "game",
		fight.alive(),
		fight.corpses(),
		fight.hostile()
	};
	view.hunting = static_cast<int>(std::ranges::count_if(fight.monsters(), hunting));
	if (const Monster* m = fight.nearest(partySpot()); m != nullptr) {
		view.monsterX = m->x;
		view.monsterZ = m->z;
	}
	view.music = trackName(p_.music.Wanted());
	view.animalSound = animals_.last();
	view.ambience = loudestLayer(soundscape_.gains());
	view.walkers = p_.villagers.count();
	view.arrows = static_cast<int>(std::ranges::count_if(fight.missiles(), [](const FightState::Missile& m) {
		return !m.glows();
	}));
	view.practiceArrows = static_cast<int>(p_.villagers.arrows().size());
	if (top == nullptr && (infoMonster_ >= 0 || infoWalker_ >= 0))
		view.screen = "monster"; // the monster info box (plan monster-info)
	else if (top == nullptr && !look_.empty())
		view.screen = "look"; // a door's, a plant's or a decor's name (plan classic-mouse-mode)
	if (const NpcRow* person = p_.links.person()) {
		view.npc = person->id;
		if (const std::string topic = p_.links.topic(); !topic.empty())
			view.topic = topic;
	}
	view.talkPage = p_.links.talkPage();
	view.talkPages = p_.links.talkPages();
	view.talkScroll = p_.links.talkScroll();
	if (Scenario::running() && top == &p_.links) {
		const ScreenContext c = screenContext();
		view.tiles = p_.links.tiles(c.windowW, c.windowH);
	}
	view.chestGold = chest_.gold();
	view.chestItems = chest_.items();
	if (Scenario::running() && top == &chest_) {
		const ScreenContext c = screenContext();
		view.tiles = chest_.tiles(c.windowW, c.windowH);
	}
	if (Scenario::running() && top == &storage_) {
		const ScreenContext c = screenContext();
		view.tiles = storage_.tiles(c.windowW, c.windowH);
	}
	if (Scenario::running()) // plan scenario-goto
		view.go = {p_.world.get(), &p_.scene, &p_.villagers, [this] { return useTakes(); }};
	return view;
}

void Exploration::select(int wanted) {
	GameState& g = p_.game;
	const int was = g.selected;
	g.selected = selectMember(p_.partyTables, g.party, g.selected, wanted);
	if (g.selected == was && wanted != was && wanted >= 0 && wanted < PARTY_SIZE) {
		const Character& c = g.party.members[static_cast<size_t>(wanted)];
		const Condition worst = worstCondition(p_.partyTables, c.conditions);
		ui::message(std::format("{} is {}", c.name, p_.partyTables.condition(worst).name));
	}
}

// plan village-walkers
void Exploration::talkTo(int walker) { p_.links.openTalk(p_.villagers.talkTo(walker, partySpot())); }

bool Exploration::use() {
	for (const ReachTarget& target : reachTargets())
		if (const int thing = target.use != nullptr ? target.inReach(*this) : -1; thing >= 0) {
			target.use(*this, thing);
			return true;
		}
	// The switches and what they move, a `use` door, the lift the party stands in: the movers find theirs themselves.
	Indoors* in = indoors();
	return in != nullptr && UseMover(*in, p_.tables, p_.game.party, p_.game.cam);
}

Scenario::GoTaken Exploration::useTakes() const {
	for (const ReachTarget& target : reachTargets())
		if (const int thing = target.use != nullptr ? target.inReach(*this) : -1; thing >= 0)
			return {target.kind, thing};
	return {};
}

const QuestRow* Exploration::campHere() const {
	const Outdoors* out = outdoors();
	if (out == nullptr)
		return nullptr;
	const GameState& g = p_.game;
	const std::string map = mapName(g.mapDir);
	static const PlotWorks NONE;
	const auto state = g.maps.find(map);
	const PlotWorks& works = state != g.maps.end() ? state->second.plots : NONE;
	return campToRaise(p_.partyTables, g.party, out->region.text, works, map, g.cam.body.x, g.cam.body.z);
}

void Exploration::putUpCamp() {
	const QuestRow* quest = campHere();
	if (quest == nullptr)
		return;
	GameState& g = p_.game;
	const auto cells = [](const ItemRow& item) { return itemCellsOf(item, MEDIA_DIR); };
	ui::message(raiseCamp(p_.tables, p_.partyTables, g.party, g.selected, *quest, cells).message);
	raised_ = quest;
	timePassed_ = true; // the tent stands from the next frame on
}

const QuestRow* Exploration::buildingSite() const {
	const Outdoors* out = outdoors();
	if (out == nullptr)
		return nullptr;
	const GameState& g = p_.game;
	static const PlotWorks NONE;
	const auto state = g.maps.find(mapName(g.mapDir));
	const PlotWorks& works = state != g.maps.end() ? state->second.plots : NONE;
	const Body& body = g.cam.body;
	return siteHere(p_.tables, p_.partyTables, g.party, out->region.text, works, body.x, body.z, g.time.day());
}

void Exploration::beginBuilding() {
	const QuestRow* quest = buildingSite();
	if (quest == nullptr)
		return;
	GameState& g = p_.game;
	const Body& body = g.cam.body;
	const RegionText& text = outdoors()->region.text;
	PlotWorks& works = g.maps[mapName(g.mapDir)].plots;
	const SiteWork work = startBuilding(p_.tables, g.party, text, works, *quest, body.x, body.z, g.time.day());
	ui::message(work.message);
	timePassed_ = timePassed_ || work.begun; // the scaffold stands from the next frame on
}

std::vector<std::string> Exploration::finishBuildings() {
	GameState& g = p_.game;
	std::vector<std::string> said = buildingsDone(p_.tables, p_.partyTables, g.party, g.maps, g.time.day());
	for (std::string& fort : settleFort(p_.tables, p_.partyTables, g.party, g.maps, g.time.day()))
		said.push_back(std::move(fort)); // plan fort-buildings
	return said;
}

FortDesk Exploration::fortDesk() {
	const Outdoors* out = outdoors();
	GameState& g = p_.game;
	if (out == nullptr || mapName(g.mapDir) != FORT_MAP)
		return {};
	return {&out->region.text, &g.maps[FORT_MAP].plots, g.time.day(), {}};
}

void Exploration::plotChanged(const std::string& plot) {
	timePassed_ = true;
	const Region& region = outdoors()->region;
	Body& body = p_.game.cam.body;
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

void Exploration::followersSpeak() {
	GameState& g = p_.game;
	if (screens_.top() != nullptr || g.downFor >= 0.f || trip_ || p_.fight.state().hostile() > 0)
		return;
	const QuestRow* quest = std::exchange(raised_, nullptr);
	if (quest == nullptr)
		quest = followerQuest(p_.partyTables, g.party, mapName(g.mapDir));
	if (quest == nullptr)
		return;
	if (const NpcRow* who = p_.tables.npc(quest->giver))
		p_.links.openQuest(*who, quest->id);
}

// plan foraging
// plan monthly-bounties: a place on the region the party is on, as the giver tells it from where they stand.
std::optional<BountyPlace> Exploration::bountyPlace(Rng& rng) const {
	const Outdoors* out = outdoors();
	if (out == nullptr)
		return std::nullopt;
	const Body& body = p_.game.cam.body;
	const PlanPoint party{body.x, body.z};
	const std::optional<PlanPoint> at = BountyGround(out->region, out->common.obstacles).draw(party, rng);
	if (!at)
		return std::nullopt;
	return BountyPlace{
		at->x,
		at->z,
		mapTitle(out->common.header, p_.game.mapDir),
		bountyPlaceText(out->region, *at, party)
	};
}

void Exploration::pickPlant(int spot) {
	GameState& g = p_.game;
	const ItemRow& item = *g.forage.spots()[static_cast<size_t>(spot)].item;
	const int who = g.forage
						.pick(static_cast<size_t>(spot), p_.tables, g.party, g.selected, itemCellsOf(item, MEDIA_DIR));
	ui::message(pickText(g.party, g.forage.spots()[static_cast<size_t>(spot)], who));
}

ChestState::Sees Exploration::sight() const {
	return [this](float x, float y, float z) { return p_.fight.state().sees(fightParty(), x, y, z); };
}

// plan dungeon-chests
void Exploration::openChest(int chest) {
	GameState& g = p_.game;
	if (p_.fight.state().partyDown())
		return;
	bool sprung = false; // plan traps-secret-doors: its message stays on the line
	if (const int trap = g.traps.ofChest(chest); trap >= 0 && g.chests.unlocked(static_cast<size_t>(chest), g.party)) {
		const bool* keys = Scenario::keyboard(SDL_GetKeyboardState(nullptr));
		const bool force = keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT];
		if (g.traps.seen(static_cast<size_t>(trap)) && !force) {
			disarm(trap);
			return;
		}
		spring(trap);
		sprung = true;
		if (p_.fight.state().partyDown())
			return;
	}
	const ChestState::Opened done = g.chests.open(static_cast<size_t>(chest), chest_.opener());
	if (done.opened)
		p_.fight.state().expose(fightParty()); // plan magic-master
	if (!sprung || !done.text.empty())
		ui::message(done.text); // empty: the hint goes
	if (done.inside)
		chest_.open(chest); // plan chest-screen
}

// plan traps-secret-doors: the selected one tries: disarmed for good, or it goes off.
void Exploration::disarm(int trap) {
	GameState& g = p_.game;
	const auto i = static_cast<size_t>(trap);
	const Character& who = g.party.members[static_cast<size_t>(std::max(g.selected, 0))];
	if (canDisarm(who, g.traps.all()[i].difficulty)) {
		g.traps.spend(i);
		ui::message(g.traps.disarmText(i, who));
	} else
		spring(trap);
}

std::string Exploration::spring(int trap) {
	GameState& g = p_.game;
	const TrapState::Thing& t = g.traps.all()[static_cast<size_t>(trap)];
	g.traps.spend(static_cast<size_t>(trap));
	const std::string text = springTrap(
		p_.tables,
		p_.partyTables,
		g.party,
		*t.trap,
		t.difficulty,
		std::max(g.selected, 0),
		g.time.minutes,
		g.fight.rng()
	);
	p_.fight.playHit();
	ui::message(text);
	LOG_INFO("trap", text);
	if (::partyDown(p_.partyTables, g.party))
		p_.fight.state().markDown();
	return text;
}

// plan traps-secret-doors: a step onto a floor trap, a secret door opened, what the party perceives.
void Exploration::updateTraps() {
	GameState& g = p_.game;
	TrapState& traps = g.traps;
	const Body& body = g.cam.body;
	if (const int trap = traps.underfoot(body); trap >= 0)
		spring(trap);
	const Indoors* in = indoors();
	for (size_t i = 0; i < traps.all().size() && in != nullptr; i++) {
		const TrapState::Thing& t = traps.all()[i];
		if (t.kind != TrapState::Kind::Door || traps.spent(i) ||
			in->movers->states()[static_cast<size_t>(t.index)].phase == MoverPhase::AtFrom)
			continue;
		if (!traps.seen(i))
			ui::message("The wall gives way: a hidden door");
		traps.openedDoor(t.index);
	}
	for (const size_t i : traps.perceive(g.party, body, sight()))
		ui::message(traps.hint(i));
}

int Exploration::plantAt(const ViewRay& ray) const {
	const ForageState& forage = p_.game.forage;
	int best = -1;
	float bestT = std::numeric_limits<float>::max();
	for (size_t i = 0; i < forage.spots().size(); i++) {
		if (forage.picked(i))
			continue;
		const ForageSpot& f = forage.spots()[i];
		// A ball round the plant: low and wide.
		constexpr float LIFT = 0.25f, R = 0.45f; // (a lying item too)
		const float cx = f.x - ray.x, cy = f.y + LIFT - ray.y, cz = f.z - ray.z;
		const float t = cx * ray.dx + cy * ray.dy + cz * ray.dz;
		if (t <= 0.f || t >= bestT)
			continue;
		const float px = cx - ray.dx * t, py = cy - ray.dy * t, pz = cz - ray.dz * t;
		if (px * px + py * py + pz * pz <= R * R) {
			best = static_cast<int>(i);
			bestT = t;
		}
	}
	return best;
}

ViewRay Exploration::rayAt(float mx, float my) const {
	int ww = 1, wh = 1;
	SDL_GetWindowSize(p_.window.window, &ww, &wh);
	const float aspect = static_cast<float>(ww) / static_cast<float>(std::max(wh, 1));
	return RayThrough(
		p_.game.cam,
		2.f * mx / static_cast<float>(std::max(ww, 1)) - 1.f,
		1.f - 2.f * my / static_cast<float>(std::max(wh, 1)),
		aspect
	);
}

bool Exploration::holdMonsterInfo(float mx, float my) {
	const ViewRay ray = rayAt(mx, my);
	infoMonster_ = p_.fight.state().pick(ray);
	infoWalker_ = infoMonster_ < 0 ? p_.villagers.pick(ray) : -1;
	return infoMonster_ >= 0 || infoWalker_ >= 0;
}

void Exploration::drawMonsterInfo(int w, int h) {
	const FightState& fight = p_.fight.state();
	if (infoMonster_ >= static_cast<int>(fight.monsters().size()) ||
		(infoMonster_ >= 0 && fight.gone(static_cast<size_t>(infoMonster_))))
		infoMonster_ = -1; // looted, or a trip took the party away
	if (infoWalker_ >= p_.villagers.count())
		infoWalker_ = -1; // the walkers joined the fight
	const MonsterRow* villager = p_.tables.monster("villager");
	const MonsterHour hour = fight.hour(fightParty()); // plan monster-time-of-day
	if (infoMonster_ >= 0) {
		const auto i = static_cast<size_t>(infoMonster_);
		const Monster& m = fight.monsters()[i];
		// See Life (plan magic-normal-spells): its health left; from expert its states (fleeing, turned).
		const Buff* seeLife = partyBuff(p_.game.party, SpellEffect::SeeLife);
		const bool statesSeen = seeLife != nullptr && seeLife->rank >= Rank::Expert;
		const std::optional<Rank> identify = identifyMonsterRank(p_.game.party, p_.game.selected);
		const bool states = statesSeen || identify == Rank::Grandmaster; // plan identify-monster
		std::vector<std::string> effects;
		if (!m.alive())
			effects.emplace_back("Dead");
		else if (states) {
			for (size_t k = 0; k < MONSTER_CONDITIONS; k++)
				if (hasCondition(m, static_cast<MonsterCondition>(k)))
					effects.emplace_back(MONSTER_CONDITION_NAMES[k]);
			if (m.state == MonsterState::Flee && !flees(m))
				effects.emplace_back("Afraid");
		}
		MonsterInfo info = monsterInfo(*m.row, m.row->name, m.alive() ? m.health : 0, std::move(effects), hour);
		if (seeLife == nullptr && m.alive())
			hideHealth(info);
		if (m.bounty) // plan monthly-bounties
			info.mark = "Bounty";
		hideUnknown(info, identify, statesSeen);
		infoView_.draw(info, [&](float yaw) { return p_.fight.showPortrait(i, yaw); }, w, h, now_);
	} else if (infoWalker_ >= 0 && villager != nullptr) {
		const auto i = static_cast<size_t>(infoWalker_);
		MonsterInfo info = monsterInfo(*villager, p_.villagers.walker(infoWalker_).row->name, villager->hp, {}, hour);
		hideUnknown(info, identifyMonsterRank(p_.game.party, p_.game.selected), false);
		infoView_.draw(info, [&](float yaw) { return p_.villagers.showPortrait(i, yaw); }, w, h, now_);
	}
}

void Exploration::clickView(float mx, float my) {
	const ViewRay ray = rayAt(mx, my);
	const int i = p_.fight.state().pick(ray);
	if (aim_ && aim_->spell->target == SpellTarget::Monster) { // plan magic-normal-spells: the aimed spell
		if (i >= 0 && !p_.fight.state().isCorpse(i))
			aimAt(i, -1);
		else if (const int mark = p_.fight.state().pickMark(fightParty(), ray); mark >= 0)
			aimAt(-1, -1, mark);
		else
			ui::message(aim_->spell->name + ": click a monster (Escape: no spell)");
		return;
	}
	const bool living = i >= 0 && !p_.fight.state().isCorpse(i);
	if (living && p_.game.downFor < 0.f) {
		clickMonster(i);
		return;
	}
	for (const ReachTarget& target : reachTargets()) {
		const int thing = !living && target.under != nullptr ? target.under(*this, ray) : -1;
		if (thing < 0)
			continue;
		if (target.reaches == nullptr || target.reaches(*this, thing))
			target.use(*this, thing);
		else
			ui::message(target.tooFar(*this, thing));
		return;
	}
	if (!use())
		shootFree(ray);
}

// plan free-shot: a click with nothing to use in reach, shoots an arrow along the ray; in turn mode only
// in the party's attack phase (such a click never ends the walk).
void Exploration::shootFree(const ViewRay& ray) {
	const TurnMode& turn = p_.game.turn;
	if (p_.game.downFor < 0.f && (!turn.on() || turn.phase() == TurnPhase::PartyAttack))
		p_.fight.shootFree(fightParty(), p_.game.selected, ray, GameClock::now());
}

// plan animal-click-no-attack: an animal is not attacked by a click, only by Q.
void Exploration::clickMonster(int monster) {
	const MonsterRow& row = *p_.fight.state().monsters()[static_cast<size_t>(monster)].row;
	if (const std::optional<std::string> refusal = clickRefusal(row))
		ui::message(*refusal);
	else if (turnAllowsAction())
		p_.fight.attack(fightParty(), p_.game.selected, monster, GameClock::now());
}

// plan monster-combat; a villager nearer than any monster in view (plan village-walkers): the villagers all turn
// monster (whatever walks outside can be killed) and it is attacked. Nothing in view: a free shot straight ahead.
void Exploration::attackKey() {
	if (!turnAllowsAction())
		return;
	int target = -1;
	float distance = 0.f;
	std::string worse; // plan reputation: one incident, all of them turn at once
	if (const int walker = p_.villagers.inView(partySpot(), p_.game.cam.yawDeg, distance);
		walker >= 0 && distance < p_.fight.state().targetDistance(fightParty())) {
		if (const MonsterRow* own = p_.tables.monster(p_.villagers.walker(walker).row->fights);
			own != nullptr && own->temper == Temper::Hostile) { // an outlaw (plan bandit-lair): nobody stands by him
			target = p_.fight.join(p_.tables, p_.villagers.leaveAlone(walker), walker, false);
		} else {
			target = p_.fight.join(p_.tables, p_.villagers.leave(), walker);
			worse = changeReputation(p_.tables, p_.game.party, p_.game.faction, REPUTATION_ATTACK);
		}
	} else if (std::isinf(p_.fight.state().targetDistance(fightParty()))) { // plan free-shot: ahead, as the view looks
		p_.fight.shootFree(fightParty(), p_.game.selected, RayThrough(p_.game.cam, 0.f, 0.f, 1.f), GameClock::now());
		return;
	}
	p_.fight.attack(fightParty(), p_.game.selected, target, GameClock::now());
	if (!worse.empty())
		ui::message(worse);
}

void Exploration::turnHated() {
	if (p_.villagers.count() == 0 || !hated(p_.game.party, p_.game.faction))
		return;
	p_.fight.join(p_.tables, p_.villagers.leave(), -1, false);
	ui::message("The people here hate the party: they attack");
}

// --- Magic (plan magic-normal-spells) ---

bool Exploration::castSpell(
	int member,
	const SpellRow& spell,
	int monster,
	int character,
	const ItemRow* scroll,
	int mark
) {
	if (p_.game.downFor >= 0.f || !turnAllowsAction())
		return false;
	const bool cast = p_.fight.cast(fightParty(), member, spell, monster, character, GameClock::now(), scroll, mark);
	if (!cast)
		actions_.play({ActionEvent::Kind::CastRefused}); // the fight's message says why
	return cast;
}

void Exploration::pickSpell(const SpellRow& spell) {
	GameState& g = p_.game;
	if (g.selected < 0)
		return;
	const Character& c = g.party.members[static_cast<size_t>(g.selected)];
	const CastCheck check = canCast(p_.partyTables, c, spell, p_.fight.state().recovering(g.selected) > 0.f);
	if (check != CastCheck::Ok) {
		ui::message(castRefusal(c, spell, check));
		actions_.play({ActionEvent::Kind::CastRefused});
		return;
	}
	startSpell(g.selected, spell, schoolSkill(c, spell.school).rank, nullptr);
}

void Exploration::readScroll(int member, const ItemRow& scroll) {
	const SpellRow* spell = p_.tables.spell(scroll.casts);
	if (spell == nullptr)
		return;
	const Character& c = p_.game.party.members[static_cast<size_t>(member)];
	const CastCheck check = canCastScroll(p_.partyTables, c, scroll, p_.fight.state().recovering(member) > 0.f);
	if (check != CastCheck::Ok) {
		ui::message(scrollRefusal(p_.partyTables, c, scroll, *spell, check));
		actions_.play({ActionEvent::Kind::CastRefused});
		return;
	}
	startSpell(member, *spell, scroll.castRank, &scroll);
}

void Exploration::startSpell(int member, const SpellRow& spell, Rank rank, const ItemRow* scroll) {
	aim_.reset();
	if (spell.effect == SpellEffect::WayHome)
		askHome(member, spell, scroll);
	else if (spell.target == SpellTarget::Monster) {
		aim_ = Aim{&spell, member, scroll};
		ui::message(spell.name + ": click a monster, Q the closest (Escape: no spell)");
	} else if (spell.target == SpellTarget::Character && !wholeParty(spell, rank)) {
		aim_ = Aim{&spell, member, scroll};
		ui::message(spell.name + ": on whom? A portrait or 1 to 4 (Escape: no spell)");
	} else
		castSpell(member, spell, -1, -1, scroll);
}

void Exploration::askHome(int member, const SpellRow& spell, const ItemRow* scroll) {
	GameState& g = p_.game;
	std::string why = p_.fight.state().placeRefusal(fightParty(), spell);
	std::vector<HomeTown> towns = homeTowns(p_.tables, g.maps, g.mapDir, [&g](const std::string& quest) {
		return questDone(g.party, quest);
	});
	if (why.empty() && towns.empty())
		why = spell.name + ": the party has been to no town yet";
	if (!why.empty()) {
		ui::message(why);
		actions_.play({ActionEvent::Kind::CastRefused});
		return;
	}
	std::vector<std::string> places;
	places.reserve(towns.size());
	for (const HomeTown& t : towns)
		places.push_back(t.place);
	p_.links.askWhich(
		spell.name,
		"To the coach stop of which town?",
		std::move(places),
		"Stay",
		[this, member, &spell, scroll, towns = std::move(towns)](int town) {
			if (castSpell(member, spell, -1, -1, scroll) && p_.fight.state().takeHomeward()) // not a cursed one's
				trip_ = towns[static_cast<size_t>(town)].trip;
		}
	);
}

void Exploration::aimAt(int monster, int character, int mark) {
	if (!aim_)
		return;
	const Aim aim = *aim_;
	aim_.reset();
	castSpell(aim.caster, *aim.spell, monster, character, aim.scroll, mark);
}

void Exploration::quickSpell() {
	GameState& g = p_.game;
	const FightState& fight = p_.fight.state();
	// The selected one if it is ready, else the next ready one in party order (as Q): its quick spell.
	const auto ready = [&](int i) {
		return i >= 0 && fight.recovering(i) <= 0.f &&
			   ableToFight(p_.partyTables, g.party.members[static_cast<size_t>(i)]);
	};
	int actor = ready(g.selected) ? g.selected : -1;
	for (int i = 0; i < PARTY_SIZE && actor < 0; i++)
		if (ready(i))
			actor = i;
	if (actor < 0)
		return;
	const Character& c = g.party.members[static_cast<size_t>(actor)];
	const SpellRow* spell = p_.tables.spell(c.quickSpell);
	if (spell == nullptr) {
		ui::message(c.name + " has no quick spell: set one in the spellbook (C)");
		return;
	}
	// It asks first: where to (plan magic-master), whom (magic-master-self: never the caster).
	if (spell->effect == SpellEffect::WayHome || spell->effect == SpellEffect::Raise) {
		g.selected = actor;
		pickSpell(*spell);
		return;
	}
	// A character spell on the caster itself; a monster spell at the closest in view.
	castSpell(actor, *spell, -1, actor);
}

// The fixed camera mode's click: a portrait selects (the selected one's opens its screen), the bar's buttons, else the
// view.
void Exploration::leftClick(const SDL_Event& event) {
	const auto [x, y] = context_.barPoint(event.button.x, event.button.y);
	const ui::PartyBarLayout layout = context_.barLayout();
	ui::releaseInfo();
	const int portrait = ui::portraitAt(layout, x, y);
	if (const int slot = hirelingAt(x, y); slot >= 0) { // plan hirelings
		GameState& g = p_.game;
		if (g.downFor >= 0.f)
			return;
		if (const NpcRow* who = followerAt(slot); who != nullptr) // plan fort-steward: a quest's person: they talk
			p_.fight.state().hostile() > 0 ? ui::message(who->name + " will not talk with enemies near")
										   : p_.links.openTalk(*who);
		else
			ui::message(askHireling(p_.tables, p_.partyTables, g.party, slot, g.time.day(), g.time.minutes, g.brewRng));
	} else if (aim_ && aim_->spell->target == SpellTarget::Character && portrait >= 0)
		aimAt(-1, portrait); // plan magic-normal-spells
	else if (const int slot = portrait; slot >= 0 && slot == p_.game.selected)
		character_.open(slot); // the selected one's portrait: its screen
	else if (slot >= 0)
		select(slot);
	else if (layout.spellbook.contains(x, y)) {
		aim_.reset();
		spellbook_.open();
	} else if (layout.dial.contains(x, y) && p_.game.downFor < 0.f)
		p_.rest.open(); // the sundial (plan calendar)
	else if (y > layout.bar.y + layout.bar.h) // the view: a monster, a corpse, else use what is there
		clickView(event.button.x, event.button.y);
}

int Exploration::hirelingAt(float x, float y) const {
	const int slot = ui::hirelingAt(context_.barLayout(), x, y);
	return slot < static_cast<int>(company(p_.game.party).size()) ? slot : -1;
}

const NpcRow* Exploration::followerAt(int slot) const {
	const Party& party = p_.game.party;
	const std::vector<std::string> all = company(party);
	const bool follower = slot >= static_cast<int>(party.hirelings.size()) && slot < static_cast<int>(all.size());
	return follower ? p_.tables.npc(all[static_cast<size_t>(slot)]) : nullptr;
}

// The right button on a hired helper asks whether to send them home (plan hirelings); on a portrait or the spellbook
// button: its info box (plan right-click-info); on the view what is under the pointer (plan classic-mouse-mode): a
// monster's or a villager's box, else the name of a door, a plant or a decor; nothing there, no box. It never turns the
// view: the fixed mode's view turns by the keys only.
void Exploration::rightClick(const SDL_Event& event) {
	const auto [x, y] = context_.barPoint(event.button.x, event.button.y);
	const ui::PartyBarLayout layout = context_.barLayout();
	if (const int slot = screens_.top() == nullptr ? hirelingAt(x, y) : -1; slot >= 0) {
		if (const NpcRow* who = followerAt(slot); who != nullptr) { // plan fort-steward
			ui::message(std::format("{}, {}: with the party for a quest", who->name, who->role));
			return;
		}
		const Hireling& h = p_.game.party.hirelings[static_cast<size_t>(slot)]; // plan hirelings
		p_.links.ask("Hired help", dismissQuestion(p_.tables, p_.partyTables, h), [this, slot] {
			const std::string who = p_.tables.npc(p_.game.party.hirelings[static_cast<size_t>(slot)].npc)->name;
			if (dismiss(p_.partyTables, p_.game.party, slot))
				ui::message(who + " goes home");
		});
	} else if (screens_.top() != nullptr || ui::portraitAt(layout, x, y) >= 0 || layout.spellbook.contains(x, y) ||
			   layout.dial.contains(x, y) || layout.food.contains(x, y) || layout.gold.contains(x, y))
		ui::holdInfo();
	else if (y > layout.bar.y + layout.bar.h && holdMonsterInfo(event.button.x, event.button.y))
		return; // the monster's info box while the button is held (plan monster-info)
	else if (y > layout.bar.y + layout.bar.h) {
		look_ = lookAt(rayAt(event.button.x, event.button.y));
		if (!look_.empty())
			ui::holdInfo();
	}
}

// plan classic-mouse-mode: the nearest door, plant or decor along the ray, as its info box's text; empty for none. The
// list backwards: the use key's first has the last word, as a door's slack needs.
std::string Exploration::lookAt(const ViewRay& ray) const {
	ReachLook found{std::numeric_limits<float>::max(), {}};
	for (const Look& l : looksHere())
		if (const std::optional<float> t = l.box.rayHit(ray.x, ray.y, ray.z, ray.dx, ray.dy, ray.dz);
			t && *t < found.distance)
			found = {*t, l.name};
	for (const ReachTarget& target : std::views::reverse(reachTargets()))
		if (target.look != nullptr)
			if (std::optional<ReachLook> look = target.look(*this, ray, found.distance))
				found = std::move(*look);
	return found.name;
}

std::optional<ReachLook> Exploration::lookAtPlant(const ViewRay& ray, float nearest) const {
	const int plant = plantAt(ray);
	if (plant < 0)
		return std::nullopt;
	const ForageSpot& f = p_.game.forage.spots()[static_cast<size_t>(plant)];
	const float t = (f.x - ray.x) * ray.dx + (f.y - ray.y) * ray.dy + (f.z - ray.z) * ray.dz;
	return t < nearest ? std::optional(ReachLook{t, f.plant->name}) : std::nullopt;
}

// A region's door stands in its building's wall: it wins over a decor up to a metre behind it.
std::optional<ReachLook> Exploration::lookAtDoor(const ViewRay& ray, float nearest) const {
	constexpr float DOOR_SLACK = 1.f;
	std::optional<ReachLook> found;
	const std::vector<DoorSpot>& doors = p_.scene.doors;
	for (size_t i = 0; i < doors.size(); i++)
		if (const std::optional<float> t = rayHitsDoor(doors[i], ray.x, ray.y, ray.z, ray.dx, ray.dy, ray.dz);
			t && *t < nearest + DOOR_SLACK) {
			nearest = *t;
			const DoorWay way = DoorWayOf(*p_.world, p_.tables, static_cast<int>(i));
			const std::string to = way.to.starts_with("The ") ? "the " + way.to.substr(4) : way.to; // mid-sentence
			found = {*t, (way.exit ? "Exit to " : "Door to ") + to};
		}
	return found;
}

const std::vector<Look>& Exploration::looksHere() const { return common(*p_.world).looks; }

void Exploration::toggleFreeLook() {
	Camera& cam = p_.game.cam;
	cam.freeLook = !cam.freeLook;
	look_.clear();
	character_.close(); // Tab closes the open character screen: the view turns again (update holds the pointer)
}

void Exploration::beginEvents() { context_ = screenContext(); }

bool Exploration::handle(const SDL_Event& event) {
	GameState& g = p_.game;
	const bool keyDown = event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat;
	context_.freeLook = g.cam.freeLook; // an earlier event of the frame may have changed them
	context_.pointer = !g.cam.freeLook;
	if (keyDown) // a key may change the screen: the info box goes (plan right-click-info)
		ui::releaseInfo();
	// The FPS overlay's key (plan perf-tools) on every screen but the main menu: Options' row does it there.
	if (keyDown && !menu_.isOpen() && actionOf(event.key.scancode) == Action::FpsOverlay) {
		p_.settings.graphics.showFps = FpsOverlay::step();
		SettingsFile::save(p_.settings);
		return true;
	}
	// The top screen takes what it wants: a building's or the rest screen all, the character's its keys and clicks.
	if (Screen* top = screens_.top(); event.type != SDL_EVENT_QUIT && top != nullptr && top->handle(event, context_)) {
		if (context_.trip) // a building's screen or the travel prompt (plan map-links)
			trip_ = std::exchange(context_.trip, std::nullopt);
		return true;
	}
	if (event.type == SDL_EVENT_QUIT)
		return false;
	if (keyDown)
		act(actionOf(event.key.scancode));
	else
		mouse(event);
	return true;
}

// A key's action (key_actions.h). Only the character's screen or the spellbook can be open here (the others take
// every event): most actions wait until they close.
void Exploration::act(Action action) {
	GameState& g = p_.game;
	const bool exploring = screens_.top() == nullptr; // no screen open
	const bool up = g.downFor < 0.f; // the party is not down
	const bool aimCharacter = aim_ && aim_->spell->target == SpellTarget::Character;
	if (const int member = memberOf(action); member >= 0) {
		if (aimCharacter)
			aimAt(-1, member); // plan magic-normal-spells: the aimed spell's target
		else
			select(member);
		return;
	}
	switch (action) {
	case Action::Menu:
		if (aim_) { // plan magic-normal-spells: the aimed spell dropped
			ui::message(aim_->spell->name + ": not cast");
			aim_.reset();
		} else { // no screen open: the main menu over the paused game (plan main-menu)
			ui::releaseInfo();
			infoMonster_ = infoWalker_ = -1;
			look_.clear();
			openMenu();
		}
		break;
	case Action::Attack:
		if (exploring && aim_ && !aimCharacter)
			aimAt(-1, -1); // the closest in view
		else if (exploring && up)
			attackKey();
		break;
	case Action::QuickSpell:
		if (exploring && up)
			quickSpell(); // plan magic-normal-spells
		break;
	case Action::Rest:
		if (exploring && up)
			p_.rest.open(); // plan calendar
		break;
	case Action::Map:
		if (exploring && up)
			map_.open(); // plans map-screen, cartography, world-map
		break;
	case Action::Use:
		if (exploring)
			use();
		break;
	default:
		actMore(action, exploring);
	}
}

void Exploration::actMore(Action action, bool exploring) {
	GameState& g = p_.game;
	switch (action) {
	case Action::TurnMode:
		if (exploring) // plan turn-mode
			ui::message(p_.game.turn.toggle());
		break;
	case Action::TurnPass:
		if (exploring && turnActor_ >= 0) { // plan turn-mode: the turn passes
			ui::message(g.party.members[static_cast<size_t>(turnActor_)].name + " waits");
			p_.game.turn.acted(turnActor_);
		} else if (exploring && p_.game.turn.on() && p_.game.turn.phase() == TurnPhase::PartyWalk) {
			p_.game.turn.endWalk();
			ui::message("The walk ends: the monsters' turn");
		}
		break;
	case Action::Spellbook: {
		const bool wasOpen = spellbook_.isOpen();
		character_.close();
		spellbook_.close();
		aim_.reset();
		if (!wasOpen)
			spellbook_.open();
		break;
	}
	case Action::Character:
		spellbook_.close();
		character_.open(std::max(g.selected, 0));
		break;
	case Action::FreeLook:
		toggleFreeLook();
		break;
	case Action::DebugKill:
		if (exploring)
			p_.fight.killNearest(fightParty());
		break;
	case Action::DebugRespawn:
		if (exploring)
			p_.fight.respawn(p_.tables, obstaclesHere());
		break;
	case Action::DebugHurt:
		if (g.selected >= 0)
			loseHealth(g.party.members[static_cast<size_t>(g.selected)], 3); // plan portraits
		break;
	case Action::QuickSave: // plan save-load: written once this frame's view is drawn (its picture)
		if (exploring && g.downFor < 0.f)
			quickSave_ = true;
		else if (exploring)
			ui::message("Can't save now");
		break;
	case Action::QuickLoad:
		if (exploring)
			quickLoad();
		break;
	default:
		break;
	}
}

// Plan save-load: the menu over the paused game, told whether there is progress to lose and whether the party may
// save; the view drawn next is the picture a save there gets.
void Exploration::openMenu() {
	const GameState& g = p_.game;
	menu_.open(
		unsavedProgress(g.played, savedPlay_),
		g.downFor < 0.f,
		defaultSaveName(common(*p_.world).header.name.value, std::time(nullptr))
	);
	grabPicture_ = true;
}

bool Exploration::saveInto(int slot, const std::string& name) {
	GameState& g = p_.game;
	StoreMap(g, *p_.world); // what the party leaves on this map is in the save (plan game-state-complete)
	if (!WriteSaveGame(g, *p_.world, slot, name, picture_)) {
		ui::message("Could not save (see game.log)");
		return false;
	}
	savedPlay_ = g.played;
	ui::message(slot == QUICK_SLOT ? "Quick saved" : "Saved: " + name);
	return true;
}

bool Exploration::loadFrom(const std::string& path, std::string& error) {
	std::unique_ptr<GameState> state = ReadSaveGame({p_.tables, p_.partyTables, MEDIA_DIR}, path, error);
	if (!state)
		return false;
	load(std::move(state));
	return true;
}

void Exploration::quickLoad() {
	const std::string path = slotFile(SavesDir(), QUICK_SLOT);
	std::error_code ec;
	std::string error;
	if (!std::filesystem::exists(path, ec))
		ui::message("No quick save");
	else if (!loadFrom(path, error))
		ui::message("Can't load the quick save: " + error);
}

// The main menu's Load or Save taken (plan save-load).
void Exploration::takeMenuRequest() {
	const std::optional<MainMenuScreen::Request> r = menu_.takeRequest();
	if (!r)
		return;
	if (r->action == MenuAction::Save) {
		if (saveInto(r->slot.slot, r->name))
			menu_.saved();
		return;
	}
	std::string error;
	if (!loadFrom(r->slot.path, error))
		menu_.notice("Can't load: " + error);
}

// The mouse on the view and the party bar: the clicks, free look's turn.
void Exploration::mouse(const SDL_Event& event) {
	GameState& g = p_.game;
	const bool down = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN, up = event.type == SDL_EVENT_MOUSE_BUTTON_UP;
	const bool left = (down || up) && event.button.button == SDL_BUTTON_LEFT;
	const bool right = (down || up) && event.button.button == SDL_BUTTON_RIGHT;
	if (!g.cam.freeLook && down && left)
		leftClick(event);
	else if (g.cam.freeLook && screens_.top() == nullptr && down && left) {
		int ww = 1, wh = 1; // free look: under the crosshair, the view's middle
		SDL_GetWindowSize(p_.window.window, &ww, &wh);
		clickView(static_cast<float>(ww) / 2.f, static_cast<float>(wh) / 2.f);
	} else if (!g.cam.freeLook && down && right)
		rightClick(event);
	else if (up && right) { // in free look too: a screen opened from it leaves the release to this (item-info-box)
		ui::releaseInfo();
		infoMonster_ = infoWalker_ = -1;
		look_.clear();
	} else if (event.type == SDL_EVENT_MOUSE_MOTION && g.cam.freeLook && screens_.top() == nullptr) {
		// Under a screen the mouse is only its pointer (plan free-look-screen-turn).
		const MouseTurn turn = mouseTurnPerPixel(p_.settings.mouse); // plan main-menu: Options' sensitivity, invert
		g.cam.yawDeg -= event.motion.xrel * turn.x;
		g.cam.pitchDeg = std::clamp(
			g.cam.pitchDeg - event.motion.yrel * turn.y,
			-BodyTuning::MAX_PITCH_DEG,
			BodyTuning::MAX_PITCH_DEG
		);
	}
}

// The world just loaded entered: its state, its monsters and people; nothing near yet.
void Exploration::enterWorld() {
	EnterMap(p_.game, p_.fight, p_.villagers, *p_.world, p_.tables, p_.errors);
	for (const std::string& e : p_.errors)
		LOG_ERROR("fight", e);
	animals_.enter();
	edgeWatch_ = EdgeWatch{};
	near_.enter();
	sacredNear_ = nullptr;
	timePassed_ = false;
}

// Plan map-stages: time has passed out of the party's sight (a rest, a wait, a night at the inn). What was built or
// burnt meanwhile, or a quest changed, stands there now.
bool Exploration::restage() {
	GameState& g = p_.game;
	timePassed_ = false;
	const StageTime time = stageTimeOf(g.party, g.time);
	if (!StagesStale(*p_.world, g.maps, time)) {
		say(finishBuildings()); // one on another map
		return true;
	}
	bool quit = false;
	StoreMap(g, *p_.world);
	if (Restage(p_.window, quit, p_.tables, g.maps, time, g.mapDir, p_.world, p_.scene, g.cam, p_.models, p_.errors))
		enterWorld();
	for (const std::string& e : p_.errors)
		LOG_ERROR("stages", e);
	p_.errors.clear();
	say(finishBuildings());
	return !quit;
}

bool Exploration::takeTrip(const Trip& trip) {
	GameState& g = p_.game;
	bool quit = false; // the window closed while the loading screen was up (plan loading-screen)
	StoreMap(g, *p_.world); // plan game-state-complete: what the party leaves here kept
	const bool took = TakeTrip(
		p_.window,
		quit,
		trip,
		p_.tables,
		g.maps,
		stageTimeOf(g.party, g.time, journeyDays(g.party, trip)),
		g.mapDir,
		p_.world,
		p_.scene,
		g.cam,
		p_.models,
		p_.errors
	);
	if (took) {
		const std::string way = makeJourney(g.party, g.time, trip); // the days, the food or the fare (plan coach)
		const Outdoors* region = outdoors(); // plan region-monster-reset
		lapseBounties(g.party, g.time.day()); // plan monthly-bounties: gone while the party was away
		arrive(g.maps[common(*p_.world).name], region != nullptr ? &region->region.text : nullptr, g.time.day());
		enterWorld();
		const std::string place = mapTitle(g.mapDir);
		const std::string hate = hated(g.party, g.faction) ? ". The people here hate the party" : "";
		std::string message = (way.empty() ? place : place + ": " + way) + hate;
		for (const std::string& built : finishBuildings()) // plan fort-church
			message += ". " + built;
		ui::message(message);
		if (g.waking)
			ui::message("The party wakes in " + place + ", half its gold gone");
	} else {
		for (const std::string& e : p_.errors)
			std::println(stderr, "{}", e);
		ui::message("The way to " + mapTitle(siblingMap(g.mapDir, trip.map)) + " is blocked (see game.log)");
		for (const std::string& e : p_.errors)
			LOG_ERROR("links", e);
	}
	p_.errors.clear();
	g.waking = false;
	return !quit;
}

bool Exploration::update(int frame) {
	const FrameTimer::Scope timed(Perf::Pass::Update);
	takeMenuRequest();
	if (menu_.ending() || loaded_) // the main menu's New game or Exit (plan main-menu), a saved game loaded
		return false;
	// A building's screen or a talk box needs the pointer (plans village-npcs, village-walkers): free look lets it go
	// while one is open.
	if (const bool relative = p_.game.cam.freeLook && !screens_.needsPointer(); relative != pointerHeld_) {
		SDL_SetWindowRelativeMouseMode(p_.window.window, relative);
		pointerHeld_ = relative;
	}
	if (p_.options.use && frame == 1) { // --use: after the first frame
		if (p_.links.open())
			trip_ = p_.links.choose(0);
		else
			use();
		p_.options.use = false;
	}
	bool running = true;
	if (trip_) {
		const Trip trip = *trip_;
		trip_.reset();
		running = takeTrip(trip);
	}
	timePassed_ = timePassed_ || p_.rest.running();
	if (timePassed_ && !p_.rest.running() && (screens_.top() == nullptr || screens_.top() == &p_.rest))
		running = restage() && running;
	followersSpeak();
	now_ = GameClock::now();
	updateWorld(static_cast<float>(now_ - last_) / 1000.f, now_);
	return running;
}

// plan turn-mode (MM7's phases): the world's seconds of the frame, and the phases run on. The party's attack phase:
// the next character to act is the selected one (one that attacked or cast has acted); the monsters' attack phase:
// the blows, one by one; the monsters' walk phase: the world runs, no blows. Between them only the missiles fly.
float Exploration::turnSeconds(float seconds) {
	GameState& g = p_.game;
	FightState& fight = p_.fight.state();
	turnActor_ = -1;
	if (!p_.game.turn.on()) {
		roundSeen_ = false;
		p_.fight.freeze(false);
		return seconds;
	}
	if (p_.game.turn.phase() != TurnPhase::PartyAttack)
		roundSeen_ = false;
	else if (!roundSeen_) { // a new round: every character may act
		roundSeen_ = true;
		fight.readyAll();
		fight.burnNear(fightParty()); // plan magic-master
	}
	if (p_.game.turn.phase() == TurnPhase::PartyAttack) {
		std::array<bool, TurnMode::MEMBERS> able{};
		for (int i = 0; i < PARTY_SIZE; i++)
			able[static_cast<size_t>(i)] = g.downFor < 0.f &&
										   ableToFight(p_.partyTables, g.party.members[static_cast<size_t>(i)]);
		int actor = p_.game.turn.actor(able);
		while (actor >= 0 && fight.recovering(actor) > 0.f) { // it attacked or cast
			p_.game.turn.acted(actor);
			actor = p_.game.turn.actor(able);
		}
		if (actor >= 0) {
			g.selected = actor;
			turnActor_ = actor;
		}
	}
	if (p_.game.turn.phase() == TurnPhase::MonsterAttack && !p_.game.turn.strikersSet())
		p_.game.turn.monstersStrike(fight.strikers(fightParty()));
	const float world = p_.game.turn.worldSeconds(seconds);
	if (const int striker = p_.game.turn.pass(seconds); striker >= 0)
		p_.fight.strike(fightParty(), striker);
	if (world <= 0.f)
		p_.fight.flyMissiles(fightParty(), seconds); // the arrows and spells land
	p_.fight.freeze(p_.game.turn.phase() == TurnPhase::PartyAttack || p_.game.turn.phase() == TurnPhase::PartyWalk);
	return world;
}

// plan turn-mode: an attack or a spell now? In the party's attack phase yes; in its walk phase it ends the walk; in the
// monsters' phases no.
bool Exploration::turnAllowsAction() {
	if (!p_.game.turn.on() || p_.game.turn.phase() == TurnPhase::PartyAttack)
		return true;
	if (p_.game.turn.phase() == TurnPhase::PartyWalk) {
		p_.game.turn.endWalk();
		ui::message("The walk ends: the monsters' turn");
	}
	return false;
}

// plan turn-mode: the banner's text: the phase, who acts, the walk's steps left.
std::string Exploration::turnBanner() const {
	switch (p_.game.turn.phase()) {
	case TurnPhase::PartyAttack:
		return turnActor_ >= 0
				   ? "Turn mode: " + p_.game.party.members[static_cast<size_t>(turnActor_)].name + " acts (B: pass)"
				   : std::string("Turn mode: the party acts");
	case TurnPhase::PartyWalk:
		return std::format(
			"Turn mode: the party walks, {} step{} left (B: end)",
			p_.game.turn.stepsLeft(),
			p_.game.turn.stepsLeft() == 1 ? "" : "s"
		);
	case TurnPhase::MonsterAttack:
		return "Turn mode: the monsters attack";
	case TurnPhase::MonsterWalk:
		return "Turn mode: the monsters move";
	}
	return "Turn mode";
}

// plan turn-mode: the party walks only in its walk phase, no farther than its steps left (the rest taken back).
void Exploration::moveParty(const bool* keys, float seconds) {
	GameState& g = p_.game;
	const bool walking = !p_.game.turn.on() || p_.game.turn.phase() == TurnPhase::PartyWalk;
	std::array<bool, SDL_SCANCODE_COUNT> held{};
	std::copy_n(keys, SDL_SCANCODE_COUNT, held.begin());
	if (!walking)
		for (const SDL_Scancode k : WALK_KEYS)
			held[static_cast<size_t>(k)] = false;
	const float x0 = g.cam.body.x, z0 = g.cam.body.z;
	const std::optional<HardLanding> hard = Move(
		*p_.world,
		p_.tables,
		g.cam,
		p_.sounds,
		held.data(),
		seconds, // turning and looking round are free in the turn mode
		partyBuff(g.party, SpellEffect::FeatherFall) != nullptr,
		partyBuff(g.party, SpellEffect::WaterWalk) != nullptr,
		p_.settings.controls.alwaysRun // plan always-run
	);
	if (hard)
		landHard(*hard);
	if (!p_.game.turn.on())
		return;
	const float dx = g.cam.body.x - x0, dz = g.cam.body.z - z0, d = std::hypot(dx, dz);
	if (d <= 0.f)
		return;
	const float allowed = p_.game.turn.walk(d);
	if (allowed < d) {
		g.cam.body.x = x0 + dx * allowed / d;
		g.cam.body.z = z0 + dz * allowed / d;
	}
}

// plan fall-damage: the landing's damage; the whole party down fades and wakes as after a fight.
void Exploration::landHard(const HardLanding& landing) {
	say({hurtByFall(p_.game.party, landing.metres, landing.water)});
	LOG_INFO("move", std::format("The party fell {:.1f} m", landing.metres));
	if (::partyDown(p_.partyTables, p_.game.party))
		p_.fight.state().markDown();
}

// The frame's update: the party, the world's seconds, then each system in turn. A new per-frame rule is a small
// function (GL-free ones on the GameState: src/rules/world_update.h) called here.
void Exploration::updateWorld(float seconds, int now) {
	GameState& g = p_.game;
	// A screen holds the party and the world still; the rest screen runs the clock itself (plan calendar).
	const bool still = screens_.holdsWorld();
	updateObstacles();
	enemiesNear_ = p_.fight.state().enemyNear(g.cam.body.x, g.cam.body.z, SAFE_DISTANCE);
	screens_.update(seconds); // the rest screen's fast clock (plan calendar)
	const float world = still ? 0.f : turnSeconds(seconds);
	if (!menu_.isOpen()) // plan save-load: the play time a slot shows
		g.played += std::min(seconds, MAX_FRAME_SECONDS);
	if (!still && g.downFor < 0.f)
		moveParty(Scenario::keyboard(SDL_GetKeyboardState(nullptr)), seconds);
	if (std::optional<ExploredGrid>& grid = g.maps[mapName(g.mapDir)].explored) // plan map-screen
		grid->see(g.cam.body.x, g.cam.body.z);
	if (world > 0.f) // a screen holds the world and the clock (plan time-of-day), a turn's wait too (plan turn-mode)
		runWorld(world);
	if (const Outdoors* out = outdoors()) // plan reputation
		say(sacredHunt(p_.tables, g, out->region.text));
	if (!still)
		turnHated();
	updateSoundscape(seconds);
	animals_.update(p_.fight.state().monsters(), partySpot(), g.time, world, soundscape_);
	fallAndWake(seconds);
	say(questGoalsMet(p_.tables, p_.partyTables, g, [&](const auto& ids, const std::string& keys) {
		return p_.fight.state().cleared(ids, keys);
	}));
	say(followBounties(p_.tables, g));
	if (const Bounty* bounty = outdoors() != nullptr ? bountyToPlace(g) : nullptr) // plan monthly-bounties: just taken
		p_.fight.addBounty(p_.tables, *bounty);
	last_ = now;
	updateMarks();
	updateMovers(seconds);
	updateHints();
	g.hurtFaces.update(g.party, now);
	for (const Options::MemberValue& h : p_.options.hurts) // --hurt: after the first frame's look, so the next sees it
		loseHealth(g.party.members[static_cast<size_t>(h.member)], h.value);
	p_.options.hurts.clear();
	g.selected = keepSelection(p_.partyTables, g.party, g.selected);
	drainParty(p_.partyTables, g);
	say(endBuffs(p_.tables, g));
	washAshore(seconds);
	followMaxima(p_.tables, p_.partyTables, g);
	p_.villagers.arrange(g.party, common(*p_.world).name, p_.tables); // plan hirelings: hired or dismissed just now
}

// Water Walk's lift, its warning and its end over deep water (plan water-walk): the view black, clear again in a
// second.
void Exploration::washAshore(float seconds) {
	washFade_ = std::max(0.f, washFade_ - seconds);
	const Outdoors* out = outdoors();
	if (out == nullptr || p_.game.downFor >= 0.f)
		return;
	const WaterStep step = updateWater(p_.game, out->region, out->common.obstacles);
	if (step.washed)
		washFade_ = 1.f;
	if (!step.text.empty())
		ui::message(step.text);
}

void Exploration::say(const std::vector<std::string>& messages) {
	for (const std::string& m : messages)
		ui::message(m);
}

// The living monsters block the party outdoors (plan monster-combat), the villagers too (plan village-walkers).
void Exploration::updateObstacles() {
	if (Outdoors* out = outdoors(); out != nullptr) {
		out->withMonsters = out->common.obstacles;
		p_.fight.state().addObstacles(out->withMonsters);
		p_.villagers.addObstacles(out->withMonsters);
	}
}

// The world's seconds: the clock, the monsters, the villagers.
void Exploration::runWorld(float world) {
	GameState& g = p_.game;
	g.time.pass(world);
	const ObstacleGround ground(groundOf(*p_.world), obstaclesHere());
	p_.fight.update(ground, fightParty(), world, !p_.game.turn.on()); // the monsters' walk phase: no blows
	p_.villagers.update(ground, partySpot(), world);
	constexpr float HEARD = 40.f; // metres: an archer's practice (plan archer-practice)
	for (const PracticeSound& s : p_.villagers.takeSounds())
		soundscape_.playAt(p_.fight.shotSound(s.struck), s.x, s.z, 0.7f, HEARD);
}

// plan soundscape: the map's music, the ambience layers' gains (nature outdoors by the place, the date and the hour,
// silent in a house: plan nature-ambience; the rain's loop outdoors while rain falls, not snow, its level by how much:
// plan rain; an indoor map's bed), the party as the listener of the placed one-shots.
void Exploration::updateSoundscape(float seconds) {
	const GameState& g = p_.game;
	const Weather weather = weatherAt(g.time, g.sky);
	const Outdoors* out = outdoors();
	const MapHeader& header = common(*p_.world).header;
	const Screen* top = screens_.top();
	const AmbienceScene scene{
		.outdoors = out != nullptr,
		.house = top == &p_.links && std::string_view(top->name()) == "building",
		.nature = header.ambience.value == NATURE_AMBIENCE,
		.place = out != nullptr ? naturePlace(out->region, g.cam.body.x, g.cam.body.z) : NaturePlace{},
		.dayOfYear = dayOfYear(g.time.day()),
		.minuteOfDay = g.time.minuteOfDay(),
		.falling = weather.falling,
		.snow = weather.snow,
	};
	soundscape_.update(
		{
			.music = musicTrack(header, out == nullptr),
			.bed = out == nullptr ? ambienceBed(header) : "",
			.gains = layerGains(scene),
			.listener = {.x = g.cam.body.x, .z = g.cam.body.z, .yawDeg = g.cam.yawDeg},
		},
		seconds
	);
}

// The whole party down (plan monster-combat): the view fades out, then it wakes where the map's `wake` line says (plan
// map-common).
void Exploration::fallAndWake(float seconds) {
	const DownStep step = updateDown(p_.game, p_.fight.state().partyDown(), seconds);
	if (step.fell)
		ui::message("The whole party is down");
	if (step.woke) {
		p_.fight.state().clearDown();
		trip_ = wakeTrip(common(*p_.world).header, p_.game.mapDir);
	}
}

const std::vector<Obstacle>& Exploration::obstaclesHere() const { return common(*p_.world).obstacles; }

// The spell marks a spell struck since the last frame (plan fire-proving-grounds): shown so, their doors opened; one
// coming near says its hint.
void Exploration::updateMarks() {
	Indoors* in = indoors();
	if (in == nullptr || in->marks->all().empty())
		return;
	if (!in->marks->takeStruck().empty()) {
		ShowMarks(*p_.world, p_.tables, p_.scene);
		p_.fight.state().changeGround(obstaclesHere());
		in->movers->open(in->marks->open());
	}
	// The hint of the one the party looks at from near, once until it walks away.
	constexpr float HINT_REACH = 5.f;
	const std::vector<SpellMarks::Mark>& marks = in->marks->all();
	if (const int near = near_.of(ReachKind::SpellMark); near >= 0) {
		const SpellMarks::Mark& m = marks[static_cast<size_t>(near)];
		const Body& body = p_.game.cam.body;
		if (m.struck || std::hypot(m.x - body.x, m.z - body.z) > HINT_REACH)
			near_.set(ReachKind::SpellMark, -1);
	}
	const int seen = p_.fight.state().markInView(fightParty(), nullptr, HINT_REACH);
	if (seen < 0 || !near_.comes(ReachKind::SpellMark, seen))
		return;
	if (const std::string& hint = marks[static_cast<size_t>(seen)].line->hint; !hint.empty())
		ui::message(hint);
}

// The doors and lifts (plan map-movers), the party on them.
void Exploration::updateMovers(float seconds) {
	Indoors* in = indoors();
	if (in == nullptr)
		return;
	Camera& cam = p_.game.cam; // a lift carries the party
	const MapMovers::Update moved = in->movers->update(
		cam.body,
		std::min(seconds, MAX_MOVER_SECONDS),
		[&](std::string_view item) { return carries(p_.game.party, item); }
	);
	if (moved.moved)
		in->view->rebuildMoving(in->map, p_.tables);
	if (moved.arrived)
		p_.fight.state().changeGround(obstaclesHere()); // the monsters come through an open door
	if (moved.stepped.result == Triggered::Result::Locked)
		if (const ItemRow* key = p_.tables.item(moved.stepped.key))
			ui::message(std::format("Locked: it takes the {}", key->name));
}

// The region's edge asks to travel on (plan map-links), or the follower it wants says what is missing (plan
// fort-steward).
void Exploration::watchEdges() {
	const Outdoors* out = outdoors();
	if (out == nullptr || p_.links.open())
		return;
	const Camera& cam = p_.game.cam;
	const QuestDone done = [this](const std::string& quest) { return questDone(p_.game.party, quest); };
	const std::optional<EdgeMet> met = edgeWatch_.update(out->region, cam.body.x, cam.body.z, done);
	if (!met)
		return;
	const RegionEdge& edge = out->region.text.edges[static_cast<size_t>(met->side)];
	if (!met->open) // plan region-borders: no neighbour, or a locked one, the same words
		ui::message("We don't want to go there.");
	else if (const std::string missing = escortMissing(edge, p_.tables, p_.game.party); !missing.empty())
		ui::message(missing);
	else if (const std::optional<Trip> over =
				 tripOver(out->region, met->side, cam.body.x, cam.body.z, cam.yawDeg, done))
		p_.links.askTravel(*over, mapTitle(siblingMap(p_.game.mapDir, over->map)));
}

// The edges; a thing coming in reach says what it is (reach.h).
void Exploration::updateHints() {
	const Camera& cam = p_.game.cam;
	watchEdges();
	if (const Outdoors* out = outdoors()) { // plan reputation
		const SacredForest* sacred = sacredForestAt(out->region.text, cam.body.x, cam.body.z);
		if (sacred != nullptr && sacred != sacredNear_)
			ui::message(sacred->name + ": a sacred forest, no hunting here");
		sacredNear_ = sacred;
	}
	for (const ReachKind kind : HINT_ORDER) {
		const ReachTarget& target = reachTargets()[static_cast<size_t>(kind)];
		if (target.refresh != nullptr)
			target.refresh(*this);
		const int thing = target.inReach(*this);
		if (!near_.comes(kind, thing))
			continue;
		if (const std::string hint = target.hint(*this, thing); !hint.empty())
			ui::message(hint);
	}
	ShowTraps(p_.game.traps, p_.scene);
}

// plan foraging: the picked plants are not drawn.
void Exploration::hidePicked() {
	const ForageState& forage = p_.game.forage;
	for (size_t i = 0; i < forage.spots().size() && i < p_.scene.plants.size(); i++)
		if (p_.scene.plants[i] != NO_PLANT)
			p_.scene.standing[p_.scene.plants[i]].hidden = forage.picked(i);
}

// The party's own lights (plan magic-normal-spells): Torchlight's a little above and ahead of the eye, brighter by
// its rank, its radius the spell's; a glow round each spell's missile in its school's colour.
// Without it, outdoors at night, the lantern every party carries (plan night-lights): small and weak, no shadows.
std::vector<SceneLight> Exploration::ownLights(const Daylight& day) const {
	const GameState& g = p_.game;
	std::vector<SceneLight> lights;
	const auto carried = [&](float strength, float radius, float shadow) {
		const float yaw = g.cam.yawDeg * std::numbers::pi_v<float> / 180.f;
		SceneLight l;
		l.x = g.cam.body.x - std::sin(yaw) * 0.5f;
		l.y = g.cam.eye() + 0.3f;
		l.z = g.cam.body.z - std::cos(yaw) * 0.5f;
		l.def = {1.f * strength, 0.72f * strength, 0.42f * strength, radius, 0.25f, shadow};
		l.seed = 7;
		lights.push_back(l);
	};
	const Buff* torch = partyBuff(g.party, SpellEffect::Light);
	if (torch != nullptr) {
		constexpr float STRENGTH[RANKS] = {1.6f, 1.9f, 2.2f, 2.5f};
		carried(STRENGTH[static_cast<size_t>(torch->rank)], static_cast<float>(torch->amount), 0.5f);
	}
	constexpr float LANTERN = 1.2f;
	if (const float k = indoors() == nullptr ? lanternOf(day, torch != nullptr) : 0.f; k > 0.f)
		carried(LANTERN * k, LANTERN_RADIUS, 0.f);
	std::uint32_t seed = 11;
	for (const FightState::Missile& m : p_.fight.state().missiles())
		if (m.glows()) {
			const Rgb c = damageColour(m.type);
			lights.push_back({m.x, m.y, m.z, {c.r, c.g, c.b, 4.f, 0.4f, 0.f}, seed++});
		}
	const std::vector<FightState::Flare>& flares = p_.fight.state().flares();
	for (size_t i = 0; i < flares.size(); i += 8) { // plan magic-expert-effects: a few lights for the whole ring
		const Rgb c = spellColour(flares[i].school);
		lights.push_back({flares[i].x, flares[i].y, flares[i].z, {c.r, c.g, c.b, 6.f, 0.4f, 0.f}, seed++});
	}
	// A ghost's pale light (plan bog-dead): the lights over the bog at night.
	constexpr float GHOST_LIGHT_RANGE = 60.f;
	for (const Monster& m : p_.fight.state().monsters())
		if (m.row->opacity < 1.f && m.alive() && std::hypot(m.x - g.cam.body.x, m.z - g.cam.body.z) < GHOST_LIGHT_RANGE)
			lights.push_back({m.x, m.y + m.row->size * 0.6f, m.z, {0.6f, 0.85f, 0.8f, 6.f, 0.3f, 0.f}, seed++});
	return lights;
}

void Exploration::draw(int w, int h) {
	const GameState& g = p_.game;
	// The weather (plan weather-sunlight): the clouds over the clear day, the day as they leave it.
	Daylight day = dayAt(dayOfYear(g.time.day()), g.time.minuteOfDay(), static_cast<float>(Z_FAR));
	const Clouds clouds = cloudsOver(weatherAt(g.time, g.sky), day);
	const Float3 sunColour = day.sun;
	dimDay(day, clouds);
	easeGlare(drawView(w, h, day, clouds));
	if (grabPicture_ || quickSave_) { // plan save-load: the view, before the bar and the screens over it
		picture_ = GrabSavePicture(w, h);
		grabPicture_ = false;
	}
	if (quickSave_) {
		quickSave_ = false;
		saveInto(QUICK_SLOT, "Quick save");
	}
	const FrameTimer::Scope timed(Perf::Pass::Ui);
	followMinimap();
	const ScreenContext shown = screenContext();
	if (!menu_.isOpen()) { // the main menu hides the bar (plan main-menu)
		p_.hud.draw(hudFrame(sunColour, shown), w, h, now_);
		if (!screens_.fullScreen())
			drawMonsterInfo(w, h); // over the view, never over the bar (plan monster-info)
	}
	screens_.draw(shown); // over the party bar: the character's screen, the rest screen, a building's or a talk
}

// The 3D view, or the screens' ground under a full screen; the glare the view gets.
float Exploration::drawView(int w, int h, const Daylight& day, const Clouds& clouds) {
	const GameState& g = p_.game;
	// A screen takes the window above the party bar: no 3D view behind it (plan full-screen-screens).
	if (screens_.fullScreen()) {
		glViewport(0, 0, w, h);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		screens_.drawGround(screenContext());
		sunOpen_.drop();
		return 0.f;
	}
	// The glare: the view turned to a sun in the open, what the clouds leave of it; none at night, none indoors.
	const ViewRay ahead = RayThrough(g.cam, 0.f, 0.f, static_cast<float>(w) / static_cast<float>(h));
	const float cosine = ahead.dx * day.sunAt[0] + ahead.dy * day.sunAt[1] + ahead.dz * day.sunAt[2];
	const float off = std::acos(std::clamp(cosine, -1.f, 1.f)) * 180.f / std::numbers::pi_v<float>;
	const float glare = indoors() != nullptr ? 0.f : glareOf(off, day.sunAt[1]) * glareLeft(clouds);
	if (glare <= 0.f)
		sunOpen_.drop();
	if (viewMap_ != g.mapDir) {
		viewMap_ = g.mapDir;
		viewsHere_ = 0;
	}
	if (!Bench::running() && !Scenario::wantsView(viewsHere_, grabPicture_ || quickSave_, glare > 0.f)) {
		glViewport(0, 0, w, h); // a script's frame nobody looks at (plan scenario-skip-view)
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		PoseScene(p_.scene.standing, p_.fight, p_.villagers);
		return glare;
	}
	viewsHere_++;
	DrawScene(
		*p_.world,
		g.cam,
		p_.scene.standing,
		p_.scene.flames,
		p_.fight,
		p_.villagers,
		day,
		clouds,
		ownLights(day),
		w,
		h
	);
	if (indoors() != nullptr) // no rain
		return glare;
	// plan rain
	{
		const FrameTimer::Scope timed(Perf::Pass::Effects);
		Precipitation::draw(clouds, g.cam.body.x, g.cam.eye(), g.cam.body.z, static_cast<float>(now_) / 1000.f);
	}
	if (glare <= 0.f)
		return glare;
	const LateReads::View from{g.mapDir, g.cam.body.x, g.cam.eye(), g.cam.body.z, g.cam.yawDeg, g.cam.pitchDeg};
	return glare * sunOpen_.share(SunRect(g.cam, day.sunAt, w, h), from);
}

// The glare shown eased in and out over ~0.3 s, the eye adapting.
void Exploration::easeGlare(float glare) {
	constexpr float GLARE_EASE_SECONDS = 0.1f;
	const float since = static_cast<float>(std::max(now_ - glareAt_, 0)) / 1000.f;
	glare_ += (glare - glare_) * (1.f - std::exp(-since / GLARE_EASE_SECONDS));
	glareAt_ = now_;
}

// The minimap on the party's spot; the monsters' dots under Far Sight (plan magic-normal-spells).
void Exploration::followMinimap() {
	const GameState& g = p_.game;
	MinimapView& minimap = p_.scene.minimap;
	if (const Indoors* in = indoors(); in != nullptr)
		minimap.follow(in->map, p_.tables, g.cam.body.x, g.cam.body.z, g.cam.body.feet);
	else
		minimap.follow(outdoors()->region, g.cam.body.x, g.cam.body.z);
	minimap.monsters.clear();
	minimap.corpses.clear();
	minimap.peaceful.clear();
	if (const Buff* sight = partyBuff(g.party, SpellEffect::FarSight))
		p_.fight.minimapDots(sight->rank, minimap.monsters, minimap.peaceful, minimap.corpses);
	minimap.traps.clear();
	minimap.secrets.clear();
	if (const Buff* sight = partyBuff(g.party, SpellEffect::FarSight); sight && sight->rank == Rank::Grandmaster)
		for (size_t i = 0; i < g.traps.all().size(); i++) // plan traps-secret-doors
			if (const TrapState::Thing& t = g.traps.all()[i]; !g.traps.spent(i))
				(t.kind == TrapState::Kind::Door ? minimap.secrets : minimap.traps).push_back({t.x, t.z});
}

// What the party bar shows this frame (`sunColour`: the day's, for the glare; `shown`: the window and the pointer).
PartyHudFrame Exploration::hudFrame(const Float3& sunColour, const ScreenContext& shown) const {
	const GameState& g = p_.game;
	const FightState& fight = p_.fight.state();
	PartyHudFrame hud{&p_.partyTables, &g, &p_.scene.minimap};
	hud.spellbook = spellbook_.isOpen();
	hud.data = &p_.tables; // the buffs' icons (plan magic-normal-spells)
	hud.screenInfo = screens_.ownsInfo();
	for (int i = 0; i < PARTY_SIZE; i++) // plan monster-combat: recovering portraits grey, the acting one flashes
		hud.recovering[static_cast<size_t>(i)] = fight.recovering(i);
	hud.acted = fight.acted();
	hud.actedAt = fight.actedAt();
	hud.glare = screens_.fullScreen() ? 0.f : glare_;
	{ // the sun's colour, lightened towards white
		const float top = std::max({sunColour[0], sunColour[1], sunColour[2], 0.01f});
		hud.glareColour =
			{0.5f + 0.5f * sunColour[0] / top, 0.5f + 0.5f * sunColour[1] / top, 0.5f + 0.5f * sunColour[2] / top};
	}
	hud.fade = g.downFor >= 0.f ? std::min(1.f, g.downFor / DOWN_FADE_SECONDS) : washFade_;
	hud.crosshair = g.cam.freeLook && !character_.isOpen() && !spellbook_.isOpen() && !chest_.isOpen() &&
					!storage_.isOpen();
	hud.look = look_; // plan classic-mouse-mode
	if (p_.game.turn.on()) { // plan turn-mode
		hud.banner = turnBanner();
		hud.turn = turnActor_;
		if (p_.game.turn.phase() == TurnPhase::PartyWalk)
			hud.steps = p_.game.turn.stepsLeft();
	}
	hud.months = &p_.tables.months; // plan calendar
	hud.weekdays = &p_.tables.weekdays; // plan weekdays
	hud.calendar = knows(g.party, "calendar");
	if (shown.pointer) {
		hud.pointer = true;
		const ui::Point bar = shown.barPoint(shown.mouse.x, shown.mouse.y);
		hud.pointerX = bar.x;
		hud.pointerY = bar.y;
	}
	return hud;
}
