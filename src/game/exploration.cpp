#include "exploration.h"
#include "gl_window.h"
#include "../core/logger.h"
#include "../core/timer.h"
#include "../render/gl/gl_includes.h"
#include "../render/precipitation.h"
#include "../render/ui_draw.h"
#include "../rules/character_stats.h"
#include "../rules/combat.h"
#include "../rules/inventory.h"
#include "../rules/knowledge.h"
#include "../rules/magic.h"
#include "../rules/monster_info.h"
#include "../rules/portrait.h"
#include "../rules/quests.h"
#include "../rules/turn_mode.h"
#include "../world/calendar.h"
#include "../world/daylight.h"
#include "../world/weather.h"
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_mouse.h>
#include <algorithm>
#include <cmath>
#include <format>
#include <limits>
#include <numbers>
#include <print>
#include <type_traits>
#include <string_view>
#include <utility>
#include <variant>

namespace {

constexpr float MAX_MOVER_SECONDS = 0.1f; // a long frame moves the doors and lifts no farther (as the party)
constexpr float DOWN_FADE_SECONDS = 2.f; // the whole party down: the view fades out this long (plan monster-combat)
constexpr const char* FIRST_VILLAGE = "pagirys"; // where the party wakes: the map's start

} // namespace

void EnterFight(
	GameState& game,
	Fight& fight,
	Villagers& villagers,
	const World& world,
	const Tables& tables,
	std::vector<std::string>& errors
) {
	const std::string& mapDir = game.mapDir;
	game.forage.enter(mapName(mapDir), ForageSpotsOf(world, tables));
	std::visit(
		[&](const auto& w) { // plan map-screen: its explored grid, kept from an earlier visit
			if constexpr (std::is_same_v<std::decay_t<decltype(w)>, Outdoors>)
				game.maps.enter(mapName(mapDir), w.region);
			else
				game.maps.enter(mapName(mapDir), w.map);
		},
		world
	);
	static const std::vector<Obstacle> NO_DECOR;
	const auto* outdoors = std::get_if<Outdoors>(&world);
	const auto* indoors = std::get_if<Indoors>(&world);
	const Region* region = outdoors != nullptr ? &outdoors->region : nullptr;
	const std::vector<Obstacle>& decor = outdoors != nullptr  ? outdoors->obstacles
										 : indoors != nullptr ? indoors->obstacles
															  : NO_DECOR;
	const MonsterGround ground = outdoors != nullptr  ? MonsterGround(outdoors->region)
								 : indoors != nullptr ? MonsterGround(indoors->map)
													  : MonsterGround();
	fight.enter(ground, tables, decor, mapName(mapDir), errors);
	villagers.enter(region, tables, decor, errors);
	if (fight.state().provoked()) // plan village-walkers: attacked once, the villagers stay monsters
		fight.join(tables, villagers.leave(), -1);
}

Exploration::Exploration(const Parts& parts)
	: p_(parts), character_(parts.tables, parts.partyTables, parts.game, [this](int wanted) { select(wanted); }),
	  spellbook_(
		  parts.tables,
		  parts.partyTables,
		  parts.game,
		  [this](int wanted) { select(wanted); },
		  [this](const SpellRow& spell) { pickSpell(spell); }
	  ),
	  map_(parts.tables, parts.game, parts.world), menu_(parts.window, parts.settings) {
	// The screens over the game, the topmost first: the main menu (plan main-menu); a building's screen, a talk or the
	// travel prompt; the rest screen; the map screen (plan map-screen); the character's screen (plan inventory-screen);
	// the spellbook.
	p_.links.setSelect([this](int wanted) { select(wanted); }); // who trades (plan village-shops)
	screens_.add(menu_);
	screens_.add(p_.links);
	screens_.add(p_.rest);
	screens_.add(map_);
	screens_.add(character_);
	screens_.add(spellbook_);
	character_.open(p_.options.character);
	p_.rest.setContext([this] { return restContext(); });
	pointerHeld_ = p_.game.cam.freeLook;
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
	return FightParty{
		&p_.tables,
		&p_.partyTables,
		&p_.game.party,
		&p_.game.cam.body,
		p_.game.cam.yawDeg,
		p_.game.time.minutes
	};
}

PartySpot Exploration::partySpot() const {
	const Camera& cam = p_.game.cam;
	return PartySpot{cam.body.x, cam.body.feet, cam.body.z, cam.eye()};
}

RestContext Exploration::restContext() {
	return RestContext{&p_.game.party, &p_.game.time, &p_.tables.months, enemiesNear_};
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
		mapName(p_.game.mapDir),
		fight.alive(),
		fight.corpses(),
		fight.hostile()
	};
	view.walkers = p_.villagers.count();
	view.turn = turn_.on() ? 1 + static_cast<int>(turn_.phase()) : 0;
	if (top == nullptr && (infoMonster_ >= 0 || infoWalker_ >= 0))
		view.screen = "monster"; // the monster info box (plan monster-info)
	else if (top == nullptr && !look_.empty())
		view.screen = "look"; // a door's, a plant's or a decor's name (plan classic-mouse-mode)
	if (const NpcRow* person = p_.links.person()) {
		view.npc = person->id;
		if (const std::string topic = p_.links.topic(); !topic.empty())
			view.topic = topic;
	}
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

void Exploration::use() {
	const Camera& cam = p_.game.cam;
	if (const int corpse = p_.fight.state().corpseInReach(fightParty()); corpse >= 0)
		p_.fight.loot(fightParty(), corpse); // plan monster-combat: a corpse's gold
	else if (const int walker = p_.villagers.inReach(partySpot(), cam.yawDeg); walker >= 0)
		talkTo(walker);
	else if (doorInReach(p_.scene.doors, cam.body, cam.yawDeg) >= 0)
		trip_ = UseDoor(*p_.world, p_.scene, cam, p_.game.mapDir, p_.links);
	else if (const int plant = p_.game.forage.inReach(cam.body.x, cam.body.z, cam.yawDeg); plant >= 0)
		pickPlant(plant);
	else if (Indoors* in = indoors(); in != nullptr)
		UseMover(*in, p_.tables, p_.game.party, cam);
}

// plan foraging
void Exploration::pickPlant(int spot) {
	GameState& g = p_.game;
	const ItemRow& item = *g.forage.spots()[static_cast<size_t>(spot)].item;
	const int who = g.forage
						.pick(static_cast<size_t>(spot), p_.tables, g.party, g.selected, itemCellsOf(item, MEDIA_DIR));
	ui::message(pickText(g.party, item, who));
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
		constexpr float LIFT = 0.25f, R = 0.45f;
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
	if (infoMonster_ >= 0) {
		const auto i = static_cast<size_t>(infoMonster_);
		const Monster& m = fight.monsters()[i];
		// See Life (plan magic-normal-spells): its health left; from expert its states (fleeing, turned).
		const Buff* seeLife = partyBuff(p_.game.party, SpellEffect::SeeLife);
		std::vector<std::string> effects;
		if (!m.alive())
			effects.emplace_back("Dead");
		else if (seeLife != nullptr && seeLife->rank >= Rank::Expert && hasCondition(m, MonsterCondition::Turned))
			effects.emplace_back(MONSTER_CONDITION_NAMES[static_cast<size_t>(MonsterCondition::Turned)]);
		else if (seeLife != nullptr && seeLife->rank >= Rank::Expert && m.state == MonsterState::Flee)
			effects.emplace_back("Afraid");
		MonsterInfo info = monsterInfo(*m.row, m.row->name, m.alive() ? m.health : 0, std::move(effects));
		if (seeLife == nullptr && m.alive())
			hideHealth(info);
		infoView_.draw(info, [&](float yaw) { return p_.fight.showPortrait(i, yaw); }, w, h, now_);
	} else if (infoWalker_ >= 0 && villager != nullptr) {
		const auto i = static_cast<size_t>(infoWalker_);
		infoView_.draw(
			monsterInfo(*villager, p_.villagers.walker(infoWalker_).row->name, villager->hp, {}),
			[&](float yaw) { return p_.villagers.showPortrait(i, yaw); },
			w,
			h,
			now_
		);
	}
}

void Exploration::clickView(float mx, float my) {
	const Camera& cam = p_.game.cam;
	const ViewRay ray = rayAt(mx, my);
	const int i = p_.fight.state().pick(ray);
	if (aim_ && aim_->spell->target == SpellTarget::Monster) { // plan magic-normal-spells: the aimed spell
		if (i >= 0 && !p_.fight.state().isCorpse(i))
			aimAt(i, -1);
		else
			ui::message(aim_->spell->name + ": click a monster (Escape: no spell)");
		return;
	}
	if (const int walker = p_.villagers.pick(ray); walker >= 0 && i < 0) {
		const Walker& w = p_.villagers.walker(walker);
		if (std::hypot(w.x - cam.body.x, w.z - cam.body.z) <=
			WalkerTuning::TALK_REACH + WalkerTuning::RADIUS + BodyTuning::RADIUS)
			talkTo(walker);
		else
			ui::message(w.row->name + " is too far to talk to");
	} else if (i >= 0 && p_.fight.state().isCorpse(i))
		p_.fight.loot(fightParty(), i);
	else if (i >= 0 && p_.game.downFor < 0.f) {
		if (turnAllowsAction())
			p_.fight.attack(fightParty(), p_.game.selected, i, GameClock::now());
	} else if (const int plant = i < 0 ? plantAt(ray) : -1; plant >= 0) { // plan foraging
		if (p_.game.forage.reaches(static_cast<size_t>(plant), cam.body.x, cam.body.z))
			pickPlant(plant);
		else
			ui::message("The " + p_.game.forage.spots()[static_cast<size_t>(plant)].plant->name + " is too far");
	} else
		use();
}

// plan monster-combat; a villager nearer than any monster in view (plan village-walkers): the villagers all turn
// monster (whatever walks outside can be killed) and it is attacked.
void Exploration::attackKey() {
	if (!turnAllowsAction())
		return;
	int target = -1;
	float distance = 0.f;
	if (const int walker = p_.villagers.inView(partySpot(), p_.game.cam.yawDeg, distance);
		walker >= 0 && distance < p_.fight.state().targetDistance(fightParty()))
		target = p_.fight.join(p_.tables, p_.villagers.leave(), walker);
	p_.fight.attack(fightParty(), p_.game.selected, target, GameClock::now());
}

// --- Magic (plan magic-normal-spells) ---

bool Exploration::castSpell(int member, const SpellRow& spell, int monster, int character) {
	if (p_.game.downFor >= 0.f || !turnAllowsAction())
		return false;
	return p_.fight.cast(fightParty(), member, spell, monster, character, GameClock::now());
}

void Exploration::pickSpell(const SpellRow& spell) {
	GameState& g = p_.game;
	if (g.selected < 0)
		return;
	const Character& c = g.party.members[static_cast<size_t>(g.selected)];
	const CastCheck check = canCast(p_.partyTables, c, spell, p_.fight.state().recovering(g.selected) > 0.f);
	if (check != CastCheck::Ok) {
		ui::message(castRefusal(c, spell, check));
		return;
	}
	const Rank rank = schoolSkill(c, spell.school).rank;
	if (spell.target == SpellTarget::Monster) {
		aim_ = Aim{&spell, g.selected};
		ui::message(spell.name + ": click a monster, Q the closest (Escape: no spell)");
	} else if (spell.target == SpellTarget::Character && !wholeParty(spell, rank)) {
		aim_ = Aim{&spell, g.selected};
		ui::message(spell.name + ": on whom? A portrait or 1 to 4 (Escape: no spell)");
	} else
		castSpell(g.selected, spell, -1, -1);
}

void Exploration::aimAt(int monster, int character) {
	if (!aim_)
		return;
	const Aim aim = *aim_;
	aim_.reset();
	castSpell(aim.caster, *aim.spell, monster, character);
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
	if (aim_ && aim_->spell->target == SpellTarget::Character && portrait >= 0)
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

// The right button on a portrait or the spellbook button: its info box (plan right-click-info); on the view what is
// under the pointer (plan classic-mouse-mode): a monster's or a villager's box, else the name of a door, a plant or a
// decor; nothing there, no box. It never turns the view: the fixed mode's view turns by the keys only.
void Exploration::rightClick(const SDL_Event& event) {
	const auto [x, y] = context_.barPoint(event.button.x, event.button.y);
	const ui::PartyBarLayout layout = context_.barLayout();
	if (character_.isOpen() || spellbook_.isOpen() || ui::portraitAt(layout, x, y) >= 0 ||
		layout.spellbook.contains(x, y) || layout.dial.contains(x, y) || layout.food.contains(x, y) ||
		layout.gold.contains(x, y))
		ui::holdInfo();
	else if (y > layout.bar.y + layout.bar.h && holdMonsterInfo(event.button.x, event.button.y))
		return; // the monster's info box while the button is held (plan monster-info)
	else if (y > layout.bar.y + layout.bar.h) {
		look_ = lookAt(rayAt(event.button.x, event.button.y));
		if (!look_.empty())
			ui::holdInfo();
	}
}

// plan classic-mouse-mode: the nearest door, plant or decor along the ray, as its info box's text; empty for none. A
// region's door stands in its building's wall: it wins over a decor up to a metre behind it.
std::string Exploration::lookAt(const ViewRay& ray) const {
	constexpr float DOOR_SLACK = 1.f;
	std::string text;
	float best = std::numeric_limits<float>::max();
	for (const Look& l : looksHere())
		if (const std::optional<float> t = l.box.rayHit(ray.x, ray.y, ray.z, ray.dx, ray.dy, ray.dz); t && *t < best) {
			best = *t;
			text = l.name;
		}
	if (const int plant = plantAt(ray); plant >= 0) {
		const ForageSpot& f = p_.game.forage.spots()[static_cast<size_t>(plant)];
		if (const float t = (f.x - ray.x) * ray.dx + (f.y - ray.y) * ray.dy + (f.z - ray.z) * ray.dz; t < best) {
			best = t;
			text = f.plant->name;
		}
	}
	const std::vector<DoorSpot>& doors = p_.scene.doors;
	for (size_t i = 0; i < doors.size(); i++)
		if (const std::optional<float> t = rayHitsDoor(doors[i], ray.x, ray.y, ray.z, ray.dx, ray.dy, ray.dz);
			t && *t < best + DOOR_SLACK) {
			best = *t;
			const DoorWay way = DoorWayOf(*p_.world, static_cast<int>(i));
			text = (way.exit ? "Exit to " : "Door to ") + way.to;
		}
	return text;
}

const std::vector<Look>& Exploration::looksHere() const {
	if (const Outdoors* out = outdoors())
		return out->looks;
	return indoors()->looks;
}

void Exploration::toggleFreeLook() {
	Camera& cam = p_.game.cam;
	cam.freeLook = !cam.freeLook;
	look_.clear();
	character_.close(); // Tab closes the open character screen: the view turns again, the pointer is held
	SDL_SetWindowRelativeMouseMode(p_.window.window, cam.freeLook);
}

void Exploration::beginEvents() { context_ = screenContext(); }

bool Exploration::handle(const SDL_Event& event) {
	GameState& g = p_.game;
	const bool keyDown = event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat;
	const SDL_Scancode key = keyDown ? event.key.scancode : SDL_SCANCODE_UNKNOWN;
	const bool down = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN, up = event.type == SDL_EVENT_MOUSE_BUTTON_UP;
	const bool left = (down || up) && event.button.button == SDL_BUTTON_LEFT;
	const bool right = (down || up) && event.button.button == SDL_BUTTON_RIGHT;
	context_.freeLook = g.cam.freeLook; // an earlier event of the frame may have changed them
	context_.pointer = !g.cam.freeLook;
	if (keyDown) // a key may change the screen: the info box goes (plan right-click-info)
		ui::releaseInfo();
	// The top screen takes what it wants: a building's or the rest screen all, the character's its keys and clicks.
	if (Screen* top = screens_.top(); event.type != SDL_EVENT_QUIT && top != nullptr && top->handle(event, context_)) {
		if (context_.trip) // a building's screen or the travel prompt (plan map-links)
			trip_ = std::exchange(context_.trip, std::nullopt);
		return true;
	}
	const bool exploring = !spellbook_.isOpen() && !character_.isOpen(); // no screen open
	if (key == SDL_SCANCODE_ESCAPE && aim_) { // plan magic-normal-spells: the aimed spell dropped
		ui::message(aim_->spell->name + ": not cast");
		aim_.reset();
		return true;
	}
	if (event.type == SDL_EVENT_QUIT)
		return false;
	if (key == SDL_SCANCODE_ESCAPE) { // no screen open: the main menu over the paused game (plan main-menu)
		ui::releaseInfo();
		infoMonster_ = infoWalker_ = -1;
		look_.clear();
		menu_.open();
		return true;
	}
	const bool aimCharacter = aim_ && aim_->spell->target == SpellTarget::Character;
	if (aimCharacter && key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_4)
		aimAt(-1, static_cast<int>(key - SDL_SCANCODE_1));
	else if (exploring && aim_ && !aimCharacter && key == SDL_SCANCODE_Q)
		aimAt(-1, -1); // the closest in view
	else if (exploring && g.downFor < 0.f && key == SDL_SCANCODE_Z)
		quickSpell(); // plan magic-normal-spells
	else if (exploring && g.downFor < 0.f && key == SDL_SCANCODE_R)
		p_.rest.open(); // plan calendar
	else if (exploring && g.downFor < 0.f && key == SDL_SCANCODE_M)
		map_.open(); // plans map-screen, cartography: or the refusal
	else if (exploring && (key == SDL_SCANCODE_SPACE || key == SDL_SCANCODE_F))
		use(); // F talks too (plans village-npcs, village-walkers)
	else if (exploring && g.downFor < 0.f && key == SDL_SCANCODE_Q)
		attackKey();
	else if (exploring && (key == SDL_SCANCODE_RETURN || key == SDL_SCANCODE_KP_ENTER)) // plan turn-mode
		ui::message(turn_.toggle());
	else if (exploring && key == SDL_SCANCODE_B && turnActor_ >= 0) { // plan turn-mode: the turn passes
		ui::message(g.party.members[static_cast<size_t>(turnActor_)].name + " waits");
		turn_.acted(turnActor_);
	} else if (exploring && key == SDL_SCANCODE_B && turn_.on() && turn_.phase() == TurnPhase::PartyWalk) {
		turn_.endWalk();
		ui::message("The walk ends: the monsters' turn");
	} else if (exploring && key == SDL_SCANCODE_K)
		p_.fight.killNearest(fightParty()); // debug keys (plan monster-combat): kill the nearest...
	else if (exploring && key == SDL_SCANCODE_F5) {
		const Outdoors* out = outdoors();
		const Indoors* in = indoors();
		p_.fight.respawn(
			p_.tables,
			out != nullptr	? out->obstacles
			: in != nullptr ? in->obstacles
							: std::vector<Obstacle>{}
		); // ...respawn
	} else if (key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_4)
		select(static_cast<int>(key - SDL_SCANCODE_1));
	else if (key == SDL_SCANCODE_H && g.selected >= 0)
		loseHealth(g.party.members[static_cast<size_t>(g.selected)], 3); // a debug key (plan portraits)
	else if (key == SDL_SCANCODE_C) {
		const bool wasOpen = spellbook_.isOpen();
		character_.close();
		spellbook_.close();
		aim_.reset();
		if (!wasOpen)
			spellbook_.open();
	} else if (key == SDL_SCANCODE_I) {
		spellbook_.close();
		character_.open(std::max(g.selected, 0));
	} else if (!g.cam.freeLook && !spellbook_.isOpen() && down && left)
		leftClick(event);
	else if (g.cam.freeLook && exploring && down && left) {
		int ww = 1, wh = 1; // free look: under the crosshair, the view's middle
		SDL_GetWindowSize(p_.window.window, &ww, &wh);
		clickView(static_cast<float>(ww) / 2.f, static_cast<float>(wh) / 2.f);
	} else if (key == SDL_SCANCODE_TAB)
		toggleFreeLook();
	else if (!g.cam.freeLook && down && right)
		rightClick(event);
	else if (!g.cam.freeLook && up && right) {
		ui::releaseInfo();
		infoMonster_ = infoWalker_ = -1;
		look_.clear();
	} else if (event.type == SDL_EVENT_MOUSE_MOTION && g.cam.freeLook) {
		const MouseTurn turn = mouseTurnPerPixel(p_.settings.mouse); // plan main-menu: Options' sensitivity, invert
		g.cam.yawDeg -= event.motion.xrel * turn.x;
		g.cam.pitchDeg = std::clamp(
			g.cam.pitchDeg - event.motion.yrel * turn.y,
			-BodyTuning::MAX_PITCH_DEG,
			BodyTuning::MAX_PITCH_DEG
		);
	}
	return true;
}

bool Exploration::takeTrip(const Trip& trip) {
	GameState& g = p_.game;
	bool quit = false; // the window closed while the loading screen was up (plan loading-screen)
	const bool took =
		TakeTrip(p_.window, quit, trip, p_.tables, g.mapDir, p_.world, p_.scene, g.cam, p_.models, p_.errors);
	if (took) {
		g.time.passDays(trip.days); // the days on the road (plan time-of-day)
		EnterFight(g, p_.fight, p_.villagers, *p_.world, p_.tables, p_.errors);
		for (const std::string& e : p_.errors)
			LOG_ERROR("fight", e);
		edgeWatch_ = EdgeWatch{};
		doorNear_ = -1;
		switchNear_ = -1;
		plantNear_ = -1;
		ui::message(
			trip.days > 0
				? std::format("{}: {} day{} on the road", displayName(trip.map), trip.days, trip.days == 1 ? "" : "s")
				: displayName(trip.map)
		);
		if (g.waking)
			ui::message("The party wakes in " + displayName(trip.map) + ", half its gold gone");
	} else {
		for (const std::string& e : p_.errors)
			std::println(stderr, "{}", e);
		ui::message("The way to " + displayName(trip.map) + " is blocked (see game.log)");
		for (const std::string& e : p_.errors)
			LOG_ERROR("links", e);
	}
	p_.errors.clear();
	g.waking = false;
	return !quit;
}

bool Exploration::update(int frame) {
	if (menu_.ending()) // the main menu's New game or Exit (plan main-menu)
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
	if (!turn_.on()) {
		roundSeen_ = false;
		p_.fight.freeze(false);
		return seconds;
	}
	if (turn_.phase() != TurnPhase::PartyAttack)
		roundSeen_ = false;
	else if (!roundSeen_) { // a new round: every character may act
		roundSeen_ = true;
		fight.readyAll();
	}
	if (turn_.phase() == TurnPhase::PartyAttack) {
		std::array<bool, TurnMode::MEMBERS> able{};
		for (int i = 0; i < PARTY_SIZE; i++)
			able[static_cast<size_t>(i)] = g.downFor < 0.f &&
										   ableToFight(p_.partyTables, g.party.members[static_cast<size_t>(i)]);
		int actor = turn_.actor(able);
		while (actor >= 0 && fight.recovering(actor) > 0.f) { // it attacked or cast
			turn_.acted(actor);
			actor = turn_.actor(able);
		}
		if (actor >= 0) {
			g.selected = actor;
			turnActor_ = actor;
		}
	}
	if (turn_.phase() == TurnPhase::MonsterAttack && !turn_.strikersSet())
		turn_.monstersStrike(fight.strikers());
	const float world = turn_.worldSeconds(seconds);
	if (const int striker = turn_.pass(seconds); striker >= 0)
		p_.fight.strike(fightParty(), striker);
	if (world <= 0.f)
		p_.fight.flyMissiles(fightParty(), seconds); // the arrows and spells land
	p_.fight.freeze(turn_.phase() == TurnPhase::PartyAttack || turn_.phase() == TurnPhase::PartyWalk);
	return world;
}

// plan turn-mode: an attack or a spell now? In the party's attack phase yes; in its walk phase it ends the walk; in the
// monsters' phases no.
bool Exploration::turnAllowsAction() {
	if (!turn_.on() || turn_.phase() == TurnPhase::PartyAttack)
		return true;
	if (turn_.phase() == TurnPhase::PartyWalk) {
		turn_.endWalk();
		ui::message("The walk ends: the monsters' turn");
	}
	return false;
}

// plan turn-mode: the banner's text: the phase, who acts, the walk's steps left.
std::string Exploration::turnBanner() const {
	switch (turn_.phase()) {
	case TurnPhase::PartyAttack:
		return turnActor_ >= 0
				   ? "Turn mode: " + p_.game.party.members[static_cast<size_t>(turnActor_)].name + " acts (B: pass)"
				   : std::string("Turn mode: the party acts");
	case TurnPhase::PartyWalk:
		return std::format(
			"Turn mode: the party walks, {} step{} left (B: end)",
			turn_.stepsLeft(),
			turn_.stepsLeft() == 1 ? "" : "s"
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
	const bool walking = !turn_.on() || turn_.phase() == TurnPhase::PartyWalk;
	std::array<bool, SDL_SCANCODE_COUNT> held{};
	std::copy_n(keys, SDL_SCANCODE_COUNT, held.begin());
	if (!walking)
		for (const SDL_Scancode k : WALK_KEYS)
			held[static_cast<size_t>(k)] = false;
	const float x0 = g.cam.body.x, z0 = g.cam.body.z;
	Move(
		*p_.world,
		p_.tables,
		g.cam,
		p_.sounds,
		held.data(),
		seconds, // turning and looking round are free in the turn mode
		partyBuff(g.party, SpellEffect::FeatherFall) != nullptr,
		p_.settings.controls.alwaysRun // plan always-run
	);
	if (!turn_.on())
		return;
	const float dx = g.cam.body.x - x0, dz = g.cam.body.z - z0, d = std::hypot(dx, dz);
	if (d <= 0.f)
		return;
	const float allowed = turn_.walk(d);
	if (allowed < d) {
		g.cam.body.x = x0 + dx * allowed / d;
		g.cam.body.z = z0 + dz * allowed / d;
	}
}

void Exploration::updateWorld(float seconds, int now) {
	GameState& g = p_.game;
	Indoors* in = indoors();
	Outdoors* out = outdoors();
	// A screen holds the party and the world still; the rest screen runs the clock itself (plan calendar).
	const bool still = screens_.holdsWorld();
	if (out != nullptr) { // the living monsters block the party (plan monster-combat)
		out->withMonsters = out->obstacles;
		p_.fight.state().addObstacles(out->withMonsters);
		p_.villagers.addObstacles(out->withMonsters); // plan village-walkers: they block the party too
	}
	enemiesNear_ = p_.fight.state().enemyNear(g.cam.body.x, g.cam.body.z, SAFE_DISTANCE);
	screens_.update(seconds); // the rest screen's fast clock (plan calendar)
	const float world = still ? 0.f : turnSeconds(seconds);
	if (!still && g.downFor < 0.f)
		moveParty(Scenario::keyboard(SDL_GetKeyboardState(nullptr)), seconds);
	g.maps.see(mapName(g.mapDir), g.cam.body.x, g.cam.body.z); // plan map-screen
	if (world > 0.f) { // a screen holds the world and the clock (plan time-of-day), a turn's wait too (plan turn-mode)
		g.time.pass(world);
		const Ground& base = in != nullptr ? static_cast<const Ground&>(*in->ground) : *out->ground;
		const ObstacleGround ground(base, in != nullptr ? in->obstacles : out->obstacles);
		p_.fight.update(ground, fightParty(), world, !turn_.on()); // the monsters' walk phase: no blows
		p_.villagers.update(ground, partySpot(), world);
	}
	{ // plan rain: its loop outdoors while rain falls (not snow), its level by how much
		const Weather weather = weatherAt(g.time, g.sky);
		const bool rains = out != nullptr && weather.falling > 0.f && !weather.snow;
		weatherSound_.Play(rains ? MEDIA_DIR "sounds/weather/rain.wav" : "", weather.falling);
	}
	// The whole party down (plan monster-combat): the view fades out, then it wakes at the first village.
	if (p_.fight.state().partyDown() && g.downFor < 0.f) {
		g.downFor = 0.f;
		ui::message("The whole party is down");
	}
	if (g.downFor >= 0.f) {
		g.downFor += seconds;
		if (g.downFor >= DOWN_FADE_SECONDS) {
			wakeParty(g.party);
			p_.fight.state().clearDown();
			g.downFor = -1.f;
			g.waking = true;
			trip_ = Trip{.map = FIRST_VILLAGE};
		}
	}
	// plan village-quests: a kill goal met on this map; a given quest's says so
	for (const QuestRow* q : markKills(p_.partyTables, g.party, mapName(g.mapDir), [&](const auto& ids) {
			 return p_.fight.state().cleared(ids);
		 }))
		if (questStep(g.party, *q) == QuestStep::Ready)
			if (const NpcRow* giver = p_.tables.npc(q->giver))
				ui::message(std::format("Quest goal met: back to {}", giver->name));
	last_ = now;
	updateMovers(seconds);
	updateHints();
	g.hurtFaces.update(g.party, now);
	for (const Options::MemberValue& h : p_.options.hurts) // --hurt: after the first frame's look, so the next sees it
		loseHealth(g.party.members[static_cast<size_t>(h.member)], h.value);
	p_.options.hurts.clear();
	g.selected = keepSelection(p_.partyTables, g.party, g.selected);
	for (const std::string& id : expireBuffs(g.party, g.time.minutes)) // plan magic-normal-spells
		if (const SpellRow* spell = p_.tables.spell(id))
			ui::message(spell->name + " ends");
	// The worn gear's hit_points and spell_points and attributes: the maxima follow at once (plan
	// character-stats-page).
	for (Character& c : g.party.members)
		updateMaxima(p_.tables, p_.partyTables, c);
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
	if (moved.stepped.result == Triggered::Result::Locked)
		if (const ItemRow* key = p_.tables.item(moved.stepped.key))
			ui::message(std::format("Locked: it takes the {}", key->name));
	if (const int near = in->movers->switchInReach(cam.body, cam.yawDeg); near != switchNear_) {
		switchNear_ = near;
		if (near >= 0)
			ui::message("A switch: Space to pull");
	}
}

// The region's edge asks to travel on (plan map-links); a door coming in reach says what it is.
void Exploration::updateHints() {
	const Camera& cam = p_.game.cam;
	if (const Outdoors* out = outdoors(); out != nullptr && !p_.links.open())
		if (const std::optional<Side> side = edgeWatch_.update(out->region, cam.body.x, cam.body.z))
			if (const std::optional<Trip> over = tripOver(out->region, *side, cam.body.x, cam.body.z, cam.yawDeg))
				p_.links.askTravel(*over);
	if (const int near = doorInReach(p_.scene.doors, cam.body, cam.yawDeg); near != doorNear_) {
		doorNear_ = near;
		if (near >= 0)
			ui::message(DoorHint(*p_.world, near));
	}
	// plan foraging: the picked plants hidden; one coming in reach says what it is
	ForageState& forage = p_.game.forage;
	for (size_t i = 0; i < forage.spots().size() && i < p_.scene.plants.size(); i++)
		if (p_.scene.plants[i] != NO_PLANT)
			p_.scene.standing[p_.scene.plants[i]].hidden = forage.picked(i);
	const int plant = forage.inReach(cam.body.x, cam.body.z, cam.yawDeg);
	if (plant >= 0 && plantNear_ < 0)
		ui::message(plantHint(p_.game.party, *forage.spots()[static_cast<size_t>(plant)].plant));
	plantNear_ = plant;
}

// The party's own lights (plan magic-normal-spells): Torchlight's a little above and ahead of the eye, brighter by
// its rank, its radius the spell's; a glow round each spell's missile in its school's colour.
std::vector<SceneLight> Exploration::ownLights() const {
	const GameState& g = p_.game;
	std::vector<SceneLight> lights;
	if (const Buff* torch = partyBuff(g.party, SpellEffect::Light)) {
		constexpr float STRENGTH[RANKS] = {1.6f, 1.9f, 2.2f, 2.5f};
		const float k = STRENGTH[static_cast<size_t>(torch->rank)];
		const float yaw = g.cam.yawDeg * std::numbers::pi_v<float> / 180.f;
		SceneLight l;
		l.x = g.cam.body.x - std::sin(yaw) * 0.5f;
		l.y = g.cam.eye() + 0.3f;
		l.z = g.cam.body.z - std::cos(yaw) * 0.5f;
		l.def = {1.f * k, 0.72f * k, 0.42f * k, static_cast<float>(torch->amount), 0.25f, 0.5f};
		l.seed = 7;
		lights.push_back(l);
	}
	std::uint32_t seed = 11;
	for (const FightState::Missile& m : p_.fight.state().missiles())
		if (m.spell != nullptr) {
			const Rgb c = spellColour(m.spell->school);
			lights.push_back({m.x, m.y, m.z, {c.r, c.g, c.b, 4.f, 0.4f, 0.f}, seed++});
		}
	return lights;
}

void Exploration::draw(int w, int h) {
	const GameState& g = p_.game;
	// The weather (plan weather-sunlight): the clouds over the clear day, the day as they leave it.
	Daylight day = dayAt(dayOfYear(g.time.day()), g.time.minuteOfDay(), static_cast<float>(Z_FAR));
	const Clouds clouds = cloudsOver(weatherAt(g.time, g.sky), day);
	const Float3 sunColour = day.sun;
	dimDay(day, clouds);
	float glare = 0.f;
	// A screen takes the window above the party bar: no 3D view behind it (plan full-screen-screens).
	if (screens_.fullScreen()) {
		glViewport(0, 0, w, h);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		ui::screenGround(w, h);
	} else {
		DrawScene(
			*p_.world,
			g.cam,
			p_.scene.standing,
			p_.scene.flames,
			p_.fight,
			p_.villagers,
			day,
			clouds,
			ownLights(),
			w,
			h
		);
		if (indoors() == nullptr) // plan rain
			Precipitation::draw(clouds, g.cam.body.x, g.cam.eye(), g.cam.body.z, static_cast<float>(now_) / 1000.f);
		// The glare: the view turned to a sun in the open, what the clouds leave of it; none indoors or at night.
		const ViewRay ahead = RayThrough(g.cam, 0.f, 0.f, static_cast<float>(w) / static_cast<float>(h));
		const float cosine = ahead.dx * day.sunAt[0] + ahead.dy * day.sunAt[1] + ahead.dz * day.sunAt[2];
		const float off = std::acos(std::clamp(cosine, -1.f, 1.f)) * 180.f / std::numbers::pi_v<float>;
		glare = glareOf(off, day.sunAt[1]) * glareLeft(clouds);
		if (indoors() != nullptr)
			glare = 0.f;
		else if (glare > 0.f)
			glare *= SunOpen(g.cam, day.sunAt, w, h);
	}
	// Eased in and out over ~0.3 s, the eye adapting.
	constexpr float GLARE_EASE_SECONDS = 0.1f;
	const float since = static_cast<float>(std::max(now_ - glareAt_, 0)) / 1000.f;
	glare_ += (glare - glare_) * (1.f - std::exp(-since / GLARE_EASE_SECONDS));
	glareAt_ = now_;
	MinimapView& minimap = p_.scene.minimap;
	if (const Indoors* in = indoors(); in != nullptr)
		minimap.follow(in->map, p_.tables, g.cam.body.x, g.cam.body.z, g.cam.body.feet);
	else
		minimap.follow(outdoors()->region, g.cam.body.x, g.cam.body.z);
	minimap.monsters.clear();
	minimap.corpses.clear();
	minimap.peaceful.clear();
	if (const Buff* sight = partyBuff(g.party, SpellEffect::FarSight)) // plan magic-normal-spells
		p_.fight.minimapDots(sight->rank, minimap.monsters, minimap.peaceful, minimap.corpses);
	const FightState& fight = p_.fight.state();
	PartyHudFrame hud{&p_.partyTables, &g, &minimap};
	hud.spellbook = spellbook_.isOpen();
	hud.data = &p_.tables; // the buffs' icons (plan magic-normal-spells)
	hud.characterScreen = character_.isOpen() || p_.rest.isOpen(); // a screen with its own info boxes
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
	hud.fade = g.downFor >= 0.f ? std::min(1.f, g.downFor / DOWN_FADE_SECONDS) : 0.f;
	hud.crosshair = g.cam.freeLook && !character_.isOpen() && !spellbook_.isOpen();
	hud.look = look_; // plan classic-mouse-mode
	if (turn_.on()) { // plan turn-mode
		hud.banner = turnBanner();
		hud.turn = turnActor_;
		if (turn_.phase() == TurnPhase::PartyWalk)
			hud.steps = turn_.stepsLeft();
	}
	hud.months = &p_.tables.months; // plan calendar
	hud.calendar = knows(g.party, "calendar");
	const ScreenContext shown = screenContext();
	if (shown.pointer) {
		hud.pointer = true;
		const ui::Point bar = shown.barPoint(shown.mouse.x, shown.mouse.y);
		hud.pointerX = bar.x;
		hud.pointerY = bar.y;
	}
	if (!menu_.isOpen()) { // the main menu hides the bar (plan main-menu)
		p_.hud.draw(hud, w, h, now_);
		if (!screens_.fullScreen())
			drawMonsterInfo(w, h); // over the view, never over the bar (plan monster-info)
	}
	screens_.draw(shown); // over the party bar: the character's screen, the rest screen, a building's or a talk
}
