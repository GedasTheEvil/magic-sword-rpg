#include "world_scene.h"
#include "gl_window.h"
#include "../core/logger.h"
#include "../core/paths.h"
#include "../core/worker_pool.h"
#include "../render/detail.h"
#include "../render/flame_light.h"
#include "../render/frame_timer.h"
#include "../render/gl/gl_includes.h"
#include "../render/gl/mat4.h"
#include "../render/gl/matrix_stack.h"
#include "../render/lighting.h"
#include "../render/shadow_maps.h"
#include "../render/sky.h"
#include "../render/textures.h"
#include "../rules/quests.h"
#include "../world/borderland.h"
#include "../world/decor_row.h"
#include "../world/item_row.h"
#include "../world/monster_row.h"
#include "../world/night_lights.h"
#include "../world/map_lines.h"
#include "../world/tables.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <format>
#include <functional>
#include <limits>
#include <map>
#include <numbers>
#include <print>
#include <string>
#include <utility>

namespace {

constexpr double Z_NEAR = 0.1;
constexpr float BEHIND_MARGIN = 12.f; // metres: a model this far behind the eye's plane still reaches into the view
constexpr float BESIDE_MARGIN = 0.5f; // metres added to a model's bounding sphere beside the view
// Metres from the party a model or the ground casts the shadows from (plan realistic-shadows): past the sun's last
// cascade (SunShadow::SPLITS) and its reach.
constexpr float CAST_RANGE = 160.f;
// A low model (a fence, a barrel, a flower bed) casts only up to here (plan ritterburg-quarters): farther off its
// shadow is a few pixels, a town's hundreds of fences a third of the shadows' draw calls.
constexpr float LOW_CAST_HEIGHT = 1.5f;
constexpr float LOW_CAST_RANGE = 60.f;
// Metres from the eye a decor's normal map fades out over (plan building-normal-maps): past it a wall's relief is
// smaller than a pixel.
constexpr Lighting::NormalReach DECOR_RELIEF = {25.f, 40.f};
constexpr float MAP_LIGHT_SHADOW = 1.f; // how dark the shadows from an indoor map's own lights are (LightDef::shadow)
constexpr Float3 WINDOW_LIGHT = {1.f, 0.6f, 0.22f}; // fire and candles behind the panes (plan night-lights)
constexpr float VIEW_FOV_DEG = 70.f; // the view's height

// The fire of each flame kind (its light: render/flame_light.h).
const FireStyle& fireOf(FlameKind kind) {
	switch (kind) {
	case FlameKind::Brazier:
		return Fire::BRAZIER;
	case FlameKind::Lamp:
		return Fire::OIL_LAMP;
	case FlameKind::Smoke:
		return Fire::ROOF_SMOKE;
	case FlameKind::Chimney:
		return Fire::CHIMNEY_SMOKE;
	case FlameKind::None:
	case FlameKind::Torch:
		break;
	}
	return Fire::TORCH;
}

// Loads media/models/<dir>/<model>.md3 with media/textures/<dir>/<texture>.png once per pair, and the texture's normal
// map where there is one (<texture>_n.png beside it, else the model's). Null, with the error added, without the model
// file.
Shared* loadShared(
	std::map<std::string, std::unique_ptr<Shared>>& cache,
	const std::string& dir,
	const std::string& model,
	const std::string& texture,
	std::vector<std::string>& errors
) {
	const std::string key = dir + "/" + model + "/" + texture;
	if (auto it = cache.find(key); it != cache.end())
		return it->second.get();
	const std::string path = Paths::find(MEDIA_DIR "models/" + dir, model + ".md3");
	auto shared = std::make_unique<Shared>();
	shared->model = std::make_unique<AnimatedModel>();
	if (!std::filesystem::exists(path) || shared->model->Load(path.c_str()) == 0) {
		errors.push_back("no model " + path);
		cache[key] = nullptr;
		return nullptr;
	}
	shared->texture.LoadPNG(Paths::find(MEDIA_DIR "textures/" + dir, texture + ".png").c_str());
	shared->model->BindTexture(shared->texture.ID());
	// A texture in another colour (decor.tsv's `texture`) without a picture of its own shares the model's.
	const auto beside = [&](const char* suffix) {
		const std::string own = Paths::find(MEDIA_DIR "textures/" + dir, texture + suffix);
		return std::filesystem::exists(own) ? own : Paths::find(MEDIA_DIR "textures/" + dir, model + suffix);
	};
	const std::string relief = beside("_n.png");
	if (std::filesystem::exists(relief)) {
		shared->relief = std::make_unique<Texture>();
		shared->relief->LoadPNG(relief.c_str(), TexFilter::Relief);
	}
	if (const std::string detail = Paths::find(MEDIA_DIR "models/" + dir, model + ".detail");
		std::filesystem::exists(detail)) {
		shared->detail = std::make_unique<DetailMap>();
		if (!shared->detail->Load(detail.c_str()) || !shared->model->SetDetail(*shared->detail)) {
			errors.push_back("not the model's detail map: " + detail);
			shared->detail.reset();
		} else {
			shared->detail->corners = {}; // the model has them
			Detail::load();
		}
		const std::string edge = beside("_e.png");
		if (std::filesystem::exists(edge)) {
			shared->edge = std::make_unique<Texture>();
			shared->edge->LoadPNG(edge.c_str(), TexFilter::Edge);
		}
	}
	const XZBox foot = shared->model->Footprint(0);
	shared->reach = std::hypot(std::max(-foot.minX, foot.maxX), std::max(-foot.minZ, foot.maxZ));
	shared->height = shared->model->YRange(0).second;
	if (dir == "monsters")
		shared->model->Centrify();
	shared->model->Compile();
	cache[key] = std::move(shared);
	return cache[key].get();
}

// A placed thing's boxes (plan object-collision): its row's, else the box round its model's frame 0 at its scale.
std::vector<Obstacle> boxesOf(const BoxColumn& column, const Standing& s) {
	std::vector<Obstacle> boxes;
	boxes.reserve(std::max<size_t>(column.boxes.size(), 1));
	for (const CollisionBox& box : column.boxes)
		boxes.push_back({box, s.x, s.y, s.z, s.yawDeg, true, true});
	if (column.boxes.empty()) {
		const AnimatedModel& model = *s.shared->model;
		const XZBox foot = model.Footprint(0);
		const CollisionBox box =
			boxOfExtents(foot.minX, foot.maxX, foot.minZ, foot.maxZ, model.YRange(0).second, s.scale);
		boxes.push_back({box, s.x, s.y, s.z, s.yawDeg, true, true});
	}
	return boxes;
}

// What a placed decor blocks (none for a row with `box none`; the monsters' are the fight's, fight.h), and its boxes
// with its name for a right-click (plan classic-mouse-mode), blocking or not.
void addObstacle(std::vector<Obstacle>& obstacles, std::vector<Look>& looks, const DecorRow& row, const Standing& s) {
	const std::vector<Obstacle> boxes = boxesOf(row.box, s);
	if (row.box.solid)
		obstacles.insert(obstacles.end(), boxes.begin(), boxes.end());
	if (!row.name.empty())
		for (const Obstacle& b : boxes)
			looks.push_back({b, row.name});
}

// The map's decor as their table rows draw them (plan data-tables), each at the height `heightOf` gives it (a
// region's ground, an indoor line's own), and their flames; a region's monsters are the fight's (plan monster-combat,
// fight.h).
std::vector<Standing> placeDecor(
	const std::vector<PlacedDecor>& decor,
	const std::function<float(const PlacedDecor&)>& heightOf,
	MapCommon& common,
	const Tables& tables,
	std::map<std::string, std::unique_ptr<Shared>>& cache,
	std::vector<Flame>& flames,
	std::vector<std::string>& errors,
	LoadingScreen* loading
) {
	std::vector<Standing> all;
	for (const PlacedDecor& d : decor) {
		const DecorRow& row = *tables.decorRow(d.id); // the loader checked the id
		const float y = heightOf(d);
		if (Shared* s = loadShared(cache, "decor", row.model, row.texture, errors)) {
			if (row.speed > 0.f)
				s->model->setSpeed(SpeedOf(row.speed));
			all.push_back({s, d.x, y, d.z, d.yawDeg});
			if (s->detail != nullptr) // it marks the panes
				all.back().windows = row.windows;
			all.back().seed = houseSeed(d.x, d.z);
			addObstacle(common.obstacles, common.looks, row, all.back());
		}
		if (const std::optional<Flame> f = flameOf(row, d.x, y, d.z, d.yawDeg, d.line))
			flames.push_back(*f);
		if (loading != nullptr)
			loading->step();
	}
	return all;
}

// The flames' lights, a little above and in front of each, stronger in the dark (plan night-lights).
void addFlameLights(const std::vector<Flame>& flames, const FireAtNight& night) {
	for (const Flame& f : flames) {
		if (!givesLight(f.kind))
			continue;
		Lighting::LightDef def = lightOf(f.kind);
		def.r *= night.strength;
		def.g *= night.strength;
		def.b *= night.strength;
		def.radius *= night.reach;
		Lighting::add(f.x, f.y + FLAME_LIGHT_LIFT, f.z, def, f.seed);
	}
}

// The day's light (plan outdoor-lighting): the sun, the sky's ambient, the haze into the horizon; the flames' lights.
// Lighting::commit is the caller's, after the shadows' casters.
void addOwnLights(const std::vector<SceneLight>& lights) {
	for (const SceneLight& l : lights)
		Lighting::add(l.x, l.y, l.z, l.def, l.seed);
}

// water: the region's water height, the foot of the morning mist.
void lightOutdoors(
	const Daylight& day,
	float water,
	const std::vector<Flame>& flames,
	const std::vector<SceneLight>& own
) {
	Lighting::Atmosphere air;
	for (size_t i = 0; i < 3; i++) {
		air.ambient[i] = day.ambient[i];
		air.fog[i] = day.horizon[i];
		air.mistColour[i] = day.mistColour[i];
		air.sunDir[i] = day.sunDir[i];
		air.sun[i] = day.sun[i];
	}
	air.fogDensity = day.fogDensity;
	air.fogStart = day.fogStart;
	air.mist = day.mist;
	air.mistFoot = water;
	Lighting::setAtmosphere(air);
	Lighting::begin();
	addOwnLights(own);
	addFlameLights(flames, fireAtNight(day));
}

// The map's ambient, its lights and its flames', the nearest to the eye first (Lighting keeps MAX_LIGHTS of them).
// Lighting::commit is the caller's, after the shadows' casters.
void lightIndoors(
	const IndoorMap& map,
	const std::vector<Flame>& flames,
	const std::vector<SceneLight>& own,
	const Body& body,
	float eye
) {
	Lighting::Atmosphere air;
	air.ambient[0] = air.ambient[1] = air.ambient[2] = map.ambient;
	Lighting::setAtmosphere(air);
	Lighting::begin();
	addOwnLights(own);
	struct Source {
		float x, y, z;
		Lighting::LightDef def;
		std::uint32_t seed;
	};
	std::vector<Source> near;
	near.reserve(map.lights.size() + flames.size());
	for (const IndoorLight& l : map.lights)
		near.push_back(
			{l.x, l.y, l.z, {l.r, l.g, l.b, l.radius, l.flicker, MAP_LIGHT_SHADOW}, static_cast<std::uint32_t>(l.line)}
		);
	for (const Flame& f : flames)
		if (givesLight(f.kind))
			near.push_back({f.x, f.y + FLAME_LIGHT_LIFT, f.z, lightOf(f.kind), f.seed});
	auto distance2 = [&](const Source& l) {
		const float dx = l.x - body.x, dy = l.y - eye, dz = l.z - body.z;
		return dx * dx + dy * dy + dz * dz;
	};
	std::ranges::sort(near, {}, distance2);
	for (const Source& l : near)
		Lighting::add(l.x, l.y, l.z, l.def, l.seed);
}

// The shadows' casters (plan realistic-shadows): the models and the monsters within CAST_RANGE of the party, behind
// it too (a low sun throws their shadows ahead), and outdoors the ground; recorded, not drawn.
void CaptureCasters(
	const std::vector<Standing>& standing,
	const Fight& fight,
	const Villagers& villagers,
	const TerrainView* ground,
	const Body& body
) {
	const FrameTimer::Scope timed(ground != nullptr ? Perf::Pass::SunShadows : Perf::Pass::LightShadows);
	ShadowMaps::beginCapture();
	for (const Standing& s : standing) {
		const bool low = s.shared->height * s.scale < LOW_CAST_HEIGHT;
		if (s.hidden || std::hypot(s.x - body.x, s.z - body.z) > (low ? LOW_CAST_RANGE : CAST_RANGE))
			continue;
		gMv.push();
		gMv.translate(s.x, s.y, s.z);
		gMv.rotate(s.yawDeg, 0.f, 1.f, 0.f);
		gMv.scale(s.scale, s.scale, s.scale);
		s.shared->model->Show(s.playback);
		gMv.pop();
	}
	fight.castShadows(body.x, body.z, CAST_RANGE);
	villagers.castShadows(body.x, body.z, CAST_RANGE);
	if (ground != nullptr)
		ground->castShadows(body.x, body.z, CAST_RANGE);
	ShadowMaps::endCapture();
}

// The placed models, the way the party looks (aheadX, aheadZ), the nearest first: what they hide is not shaded (plan
// building-normal-maps).
// Behind the eye's plane by more than the largest model's reach: not drawn (plan village-map: the forest's many
// trees); nor beside the view (plan ritterburg-quarters: a town's many fences), by the model's bounding sphere.
// day: null indoors; at night the houses' windows glow (plan night-lights).
void drawStanding(
	const std::vector<Standing>& standing,
	const Camera& cam,
	float aheadX,
	float aheadZ,
	const Daylight* day
) {
	const FrameTimer::Scope timed(Perf::Pass::Decor);
	std::vector<std::pair<float, const Standing*>> order;
	order.reserve(standing.size());
	for (const Standing& s : standing) {
		if (s.hidden)
			continue;
		const float x = s.x - cam.body.x, z = s.z - cam.body.z;
		if (x * aheadX + z * aheadZ >= -BEHIND_MARGIN)
			order.emplace_back(std::hypot(x, z) - s.shared->reach * s.scale, &s);
	}
	std::ranges::stable_sort(order, {}, &std::pair<float, const Standing*>::first);
	for (const auto& [nearest, at] : order) {
		const Standing& s = *at;
		gMv.push();
		gMv.translate(s.x, s.y, s.z);
		gMv.rotate(s.yawDeg, 0.f, 1.f, 0.f);
		gMv.scale(s.scale, s.scale, s.scale);
		const std::array<float, 4>& ball = s.shared->model->Bound();
		if (ball[3] > 0.f && // a skinned model has none
			besideView(
				gProj.top(),
				gMv.top() * Vec4{ball[0], ball[1], ball[2], 1.f},
				ball[3] * s.scale + BESIDE_MARGIN
			)) {
			gMv.pop();
			continue;
		}
		const bool relief = s.shared->relief != nullptr && DECOR_RELIEF.covers(nearest);
		if (relief)
			Lighting::setNormalMap(static_cast<unsigned>(s.shared->relief->ID()), DECOR_RELIEF);
		const bool detail = relief && s.shared->detail != nullptr && nearest < Detail::GONE;
		if (detail)
			Lighting::setDetail(
				s.shared->detail.get(),
				s.shared->edge != nullptr ? static_cast<unsigned>(s.shared->edge->ID()) : 0
			);
		if (s.shared->detail != nullptr && s.shared->detail->closed()) // the backs still seen are fronts of their own
			glEnable(GL_CULL_FACE);
		const float glow = day != nullptr ? windowGlow(s.windows, s.seed, *day) : 0.f;
		if (glow > 0.f)
			Lighting::setWindowGlow(WINDOW_LIGHT[0] * glow, WINDOW_LIGHT[1] * glow, WINDOW_LIGHT[2] * glow);
		s.shared->model->Show(s.playback);
		if (glow > 0.f)
			Lighting::setWindowGlow(0.f, 0.f, 0.f);
		glDisable(GL_CULL_FACE);
		if (detail)
			Lighting::setDetail(nullptr);
		if (relief)
			Lighting::setNormalMap(0);
		gMv.pop();
	}
}

// Both models of each chest, one of them shown (ShowChests), and its box (plan dungeon-chests).
void placeChests(
	World& world,
	const Tables& tables,
	Scene& scene,
	std::map<std::string, std::unique_ptr<Shared>>& models,
	std::vector<std::string>& errors
) {
	for (const PlacedChest& c : ChestsOf(world)) {
		const auto place = [&](const char* id) {
			const DecorRow* row = tables.decorRow(id);
			Shared* s = row != nullptr ? loadShared(models, "decor", row->model, row->texture, errors) : nullptr;
			if (s == nullptr)
				return NO_PLANT;
			scene.standing.push_back({s, c.x, c.y, c.z, c.yawDeg});
			return scene.standing.size() - 1;
		};
		const Scene::ShownChest shown{place(CHEST_SHUT), place(CHEST_OPEN)};
		if (shown.shut != NO_PLANT) {
			MapCommon& map = common(world);
			addObstacle(map.obstacles, map.looks, *tables.decorRow(CHEST_SHUT), scene.standing[shown.shut]);
		}
		scene.chests.push_back(shown);
	}
}

// The plate of each floor trap and the crack round each secret door's face, hidden till ShowTraps (plan
// traps-secret-doors).
void placeTraps(
	const World& world,
	const Tables& tables,
	Scene& scene,
	std::map<std::string, std::unique_ptr<Shared>>& models,
	std::vector<std::string>& errors
) {
	const TrapState traps = TrapsOf(world, tables, {});
	for (const TrapState::Thing& t : traps.all()) {
		const DecorRow* row = t.kind == TrapState::Kind::Chest
								  ? nullptr
								  : tables.decorRow(t.kind == TrapState::Kind::Floor ? "trap_plate" : "secret_line");
		Shared* s = row != nullptr ? loadShared(models, "decor", row->model, row->texture, errors) : nullptr;
		scene.traps.push_back(s != nullptr ? scene.standing.size() : NO_PLANT);
		if (s != nullptr)
			scene.standing.push_back({.shared = s, .x = t.x, .y = t.y, .z = t.z, .yawDeg = t.yawDeg, .hidden = true});
	}
}

// Both decors of each spell mark (plan fire-proving-grounds), after the map's own things.
void placeMarks(
	const Indoors& indoors,
	const Tables& tables,
	Scene& scene,
	std::map<std::string, std::unique_ptr<Shared>>& models,
	std::vector<std::string>& errors
) {
	scene.stillFlames = scene.flames.size();
	scene.stillObstacles = indoors.common.obstacles.size();
	scene.stillLooks = indoors.common.looks.size();
	for (const IndoorMark& m : indoors.map.marks) {
		Scene::ShownMark shown;
		const auto place = [&](const std::string& decor, std::optional<Flame>& flame) {
			const DecorRow* row = tables.decorRow(decor);
			Shared* s = row != nullptr ? loadShared(models, "decor", row->model, row->texture, errors) : nullptr;
			if (s == nullptr)
				return NO_PLANT;
			flame = flameOf(*row, m.x, m.y, m.z, m.yawDeg, m.line);
			scene.standing.push_back({s, m.x, m.y, m.z, m.yawDeg});
			return scene.standing.size() - 1;
		};
		shown.before = place(m.decor, shown.beforeFlame);
		if (!m.becomes.empty())
			shown.after = place(m.becomes, shown.afterFlame);
		scene.marks.push_back(shown);
	}
}

} // namespace

void ShowMarks(World& world, const Tables& tables, Scene& scene) {
	auto* indoors = std::get_if<Indoors>(&world);
	if (indoors == nullptr || scene.marks.empty())
		return;
	MapCommon& common = indoors->common;
	scene.flames.resize(scene.stillFlames);
	common.obstacles.resize(scene.stillObstacles);
	common.looks.resize(scene.stillLooks);
	indoors->marks->addObstacles(common.obstacles);
	for (size_t i = 0; i < scene.marks.size(); i++) {
		const SpellMarks::Mark& m = indoors->marks->all()[i];
		const Scene::ShownMark& shown = scene.marks[i];
		if (shown.before != NO_PLANT)
			scene.standing[shown.before].hidden = m.struck;
		if (shown.after != NO_PLANT)
			scene.standing[shown.after].hidden = !m.struck;
		if (const std::optional<Flame>& flame = m.struck ? shown.afterFlame : shown.beforeFlame)
			scene.flames.push_back(*flame);
		if (const DecorRow* row = tables.decorRow(m.struck ? m.line->becomes : m.line->decor))
			for (const Obstacle& box : m.struck ? m.after : m.before)
				common.looks.push_back({box, row->name});
	}
}

void PoseScene(std::vector<Standing>& standing, Fight& fight, Villagers& villagers) {
	const FrameTimer::Scope timed(Perf::Pass::Creatures);
	for (Standing& s : standing)
		if (!s.hidden)
			s.shared->model->Advance(s.playback);
	fight.pose();
	villagers.pose();
}

void DrawScene(
	World& world,
	const Camera& cam,
	std::vector<Standing>& standing,
	const std::vector<Flame>& flames,
	Fight& fight,
	Villagers& villagers,
	const Daylight& day,
	const Clouds& clouds,
	const std::vector<SceneLight>& lights,
	int width,
	int height
) {
	glViewport(0, 0, width, height);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	gProj.load(
		Mat4::perspective(
			static_cast<double>(VIEW_FOV_DEG),
			static_cast<double>(width) / static_cast<double>(height),
			Z_NEAR,
			Z_FAR
		)
	);
	gMv.loadIdentity();
	gMv.rotate(-cam.pitchDeg, 1.f, 0.f, 0.f);
	gMv.rotate(-cam.yawDeg, 0.f, 1.f, 0.f);
	const float eye = cam.eye();
	gMv.translate(-cam.body.x, -eye, -cam.body.z);

	auto* outdoors = std::get_if<Outdoors>(&world);
	if (auto* indoors = std::get_if<Indoors>(&world)) {
		lightIndoors(indoors->map, flames, lights, cam.body, eye);
		CaptureCasters(standing, fight, villagers, nullptr, cam.body);
		Lighting::commit();
		const FrameTimer::Scope timed(Perf::Pass::Ground);
		indoors->view->draw();
	} else if (outdoors != nullptr) {
		const float water = outdoors->region.text.water.value_or(0.f);
		{
			const FrameTimer::Scope timed(Perf::Pass::Sky);
			Sky::draw(day, clouds, cam.body.x, eye, cam.body.z, eye - water);
		}
		lightOutdoors(day, water, flames, lights);
		CaptureCasters(standing, fight, villagers, outdoors->view.get(), cam.body);
		Lighting::commit();
		const FrameTimer::Scope timed(Perf::Pass::Ground);
		outdoors->view->draw();
	}
	Lighting::batch().colour(1.f, 1.f, 1.f, 1.f);
	const float yaw = cam.yawDeg * std::numbers::pi_v<float> / 180.f;
	const float aheadX = -std::sin(yaw), aheadZ = -std::cos(yaw);
	PoseScene(standing, fight, villagers); // after the shadows: they are the last frame's
	drawStanding(standing, cam, aheadX, aheadZ, outdoors != nullptr ? &day : nullptr);
	{
		const FrameTimer::Scope timed(Perf::Pass::Creatures);
		fight.draw(cam.body.x, cam.body.z, aheadX, aheadZ);
		villagers.draw(cam.body.x, cam.body.z, aheadX, aheadZ);
		for (const PracticeArrow& arrow : villagers.arrows()) // plan archer-practice
			fight.drawArrow(arrow.at, arrow.way);
	}
	{
		const FrameTimer::Scope timed(Perf::Pass::Water);
		if (outdoors != nullptr)
			outdoors->view->drawWater();
		else if (const auto* indoors = std::get_if<Indoors>(&world))
			indoors->view->drawWater(); // plan bog-cave
	}
	fight.drawGhosts(cam.body.x, cam.body.z); // plan bog-dead
	const FrameTimer::Scope timed(Perf::Pass::Effects);
	const float daylight = std::min(1.f, day.ambient[1] + 0.6f * day.sun[1]); // on smoke (plan pirtis)
	for (const Flame& f : flames) // after everything opaque: the sprites do not write depth
		Fire::draw(fireOf(f.kind), f.x, f.y, f.z, f.seed, 1.f, daylight);
	fight.drawSpells(); // plan magic-normal-spells
	Lighting::end();
}

std::optional<SunOpen::Rect> SunRect(const Camera& cam, const Float3& sunAt, int width, int height) {
	constexpr float AWAY = 100.f; // the sun's point inside the far clip
	constexpr int SPREAD = 6; // pixels each way
	const Vec4 clip = gProj.top() * (gMv.top() * Vec4{
													 cam.body.x + sunAt[0] * AWAY,
													 cam.eye() + sunAt[1] * AWAY,
													 cam.body.z + sunAt[2] * AWAY,
													 1.f
												 });
	if (clip.w <= 0.f || std::abs(clip.x) > clip.w || std::abs(clip.y) > clip.w)
		return std::nullopt;
	const int cx = static_cast<int>((clip.x / clip.w * 0.5f + 0.5f) * static_cast<float>(width));
	const int cy = static_cast<int>((clip.y / clip.w * 0.5f + 0.5f) * static_cast<float>(height));
	const int x0 = std::clamp(cx - SPREAD, 0, width - 1), y0 = std::clamp(cy - SPREAD, 0, height - 1);
	const int x1 = std::clamp(cx + SPREAD, 0, width - 1), y1 = std::clamp(cy + SPREAD, 0, height - 1);
	return SunOpen::Rect{x0, y0, x1 - x0 + 1, y1 - y0 + 1};
}

// The ray from the eye through the view's point (ndcX, ndcY), each -1 to 1 (plan monster-combat: a click on a monster).
ViewRay RayThrough(const Camera& cam, float ndcX, float ndcY, float aspect) {
	const float half = std::tan(VIEW_FOV_DEG / 2.f * std::numbers::pi_v<float> / 180.f);
	const float cx = ndcX * half * aspect, cy = ndcY * half, cz = -1.f;
	const float p = cam.pitchDeg * std::numbers::pi_v<float> / 180.f;
	const float y = cam.yawDeg * std::numbers::pi_v<float> / 180.f;
	const float py = cy * std::cos(p) - cz * std::sin(p), pz = cy * std::sin(p) + cz * std::cos(p); // the pitch
	const float dx = cx * std::cos(y) + pz * std::sin(y), dz = -cx * std::sin(y) + pz * std::cos(y); // the yaw
	const float len = std::sqrt(dx * dx + py * py + dz * dz);
	return {cam.body.x, cam.eye(), cam.body.z, dx / len, py / len, dz / len};
}

// Where the party starts outdoors: --at and --yaw, else the region's start line, else its middle; on the ground (in
// deep water too: it walks out).
Camera StartOutdoors(const Outdoors& outdoors, const Options& o) {
	const Region& region = outdoors.region;
	Camera cam;
	const std::optional<RegionStart>& start = region.text.start;
	float x = o.atX.value_or(start ? start->x : region.sizeX() / 2.f);
	float z = o.atZ.value_or(start ? start->z : region.sizeZ() / 2.f);
	outdoors.ground->pushOut(x, z, 0.f, 0.f);
	cam.body.x = x;
	cam.body.z = z;
	cam.body.feet = region.heightAt(x, z);
	cam.yawDeg = o.yawDeg.value_or(start ? start->yawDeg : 0.f);
	return cam;
}

// Indoors: --at on the highest floor there, else the entrance (--entrance or the first) on the floor under it. None
// (with the error printed) for an unknown entrance or a point in no sector.
std::optional<Camera> StartIndoors(const Indoors& indoors, const Options& o) {
	const IndoorMap& map = indoors.map;
	const Entrance* entrance = o.entrance.empty() ? &map.entrances.front() : map.entrance(o.entrance);
	if (entrance == nullptr) {
		std::println(stderr, "No entrance '{}' in {}", o.entrance, o.map);
		return std::nullopt;
	}
	const float x = o.atX.value_or(entrance->x), z = o.atZ.value_or(entrance->z);
	float feet = entrance->y;
	if (o.atX) { // the highest floor there (a huge `feet` would leave no headroom over any)
		feet = std::numeric_limits<float>::lowest();
		for (const Sector& s : map.sectors)
			if (s.contains(x, z))
				feet = std::max(feet, s.floorAt(x, z));
	}
	const std::optional<Body> body = placeBody(*indoors.ground, x, z, feet);
	if (!body) {
		std::println(stderr, "--at {} {}: no floor with room for the party there", x, z);
		return std::nullopt;
	}
	Camera cam;
	cam.body = *body;
	cam.yawDeg = o.yawDeg.value_or(entrance->yawDeg);
	return cam;
}

// What was done on the map's plots (plan map-stages).
PlotWorks plotWorksOf(const MapStates* maps, const std::string& map) {
	if (maps == nullptr)
		return {};
	const auto it = maps->find(map);
	return it == maps->end() ? PlotWorks{} : it->second.plots;
}

StageTime stageTimeOf(const Party& party, GameTime time, int days) {
	time.passDays(days);
	return {time.day(), [&party](const std::string& quest) { return questDone(party, quest); }};
}

bool StagesStale(const World& world, const MapStates& maps, const StageTime& time) {
	const auto* out = std::get_if<Outdoors>(&world);
	return out != nullptr && stageMark(out->region.text, plotWorksOf(&maps, out->common.name), time) != out->staged;
}

// Loads the map in `dir`: an indoor map or a region, with its ground (made where the world stays: it holds the map by
// reference). Null, with the errors, on any.
std::unique_ptr<World> LoadWorld(
	const Tables& tables,
	const std::string& dir,
	std::vector<std::string>& errors,
	const MapStates* maps,
	const StageTime& time
) {
	if (std::filesystem::exists(dir + "/indoor.map")) {
		std::optional<IndoorMap> map = loadIndoor(dir, tables, errors);
		if (!map)
			return nullptr;
		stageIndoor(*map, time);
		auto world = std::make_unique<World>(Indoors{{mapName(dir), map->header, {}, {}}, std::move(*map)});
		auto* indoors = std::get_if<Indoors>(world.get());
		indoors->ground = std::make_unique<IndoorGround>(indoors->map);
		indoors->movers = std::make_unique<MapMovers>(indoors->map);
		indoors->marks = std::make_unique<SpellMarks>(indoors->map, tables);
		if (maps != nullptr)
			if (const auto it = maps->find(indoors->common.name); it != maps->end()) {
				indoors->movers->restore(it->second.movers);
				indoors->marks->restore(it->second.marks);
				indoors->movers->open(indoors->marks->open());
			}
		return world;
	}
	std::optional<Region> region = loadRegion(dir, tables, errors);
	if (!region)
		return nullptr;
	const PlotWorks works = plotWorksOf(maps, mapName(dir));
	stageRegion(region->text, tables, works, time);
	auto world = std::make_unique<World>(Outdoors{{mapName(dir), region->text.header, {}, {}}, std::move(*region)});
	auto* outdoors = std::get_if<Outdoors>(world.get());
	outdoors->staged = stageMark(outdoors->region.text, works, time);
	outdoors->ground = std::make_unique<OutdoorGround>(outdoors->region);
	return world;
}

const MapCommon& common(const World& world) {
	return std::visit([](const auto& w) -> const MapCommon& { return w.common; }, world);
}

MapCommon& common(World& world) {
	return std::visit([](auto& w) -> MapCommon& { return w.common; }, world);
}

const Ground& groundOf(const World& world) {
	return std::visit([](const auto& w) -> const Ground& { return *w.ground; }, world);
}

const std::vector<PlacedDecor>& decorOf(const World& world) {
	if (const auto* indoors = std::get_if<Indoors>(&world))
		return indoors->map.decor;
	return std::get<Outdoors>(world).region.text.decor;
}

std::vector<ForageSpot> ForageSpotsOf(const World& world, const Tables& tables) {
	if (const auto* indoors = std::get_if<Indoors>(&world))
		return lyingSpots(indoors->map.items, tables);
	const auto* outdoors = std::get_if<Outdoors>(&world);
	if (outdoors == nullptr)
		return {};
	std::vector<ForageSpot> spots = forageSpots(outdoors->region.text, tables);
	const std::vector<ForageSpot> items = lyingSpots(outdoors->region.text.items, tables); // plan promotion-quests
	spots.insert(spots.end(), items.begin(), items.end());
	for (ForageSpot& f : spots)
		f.y = outdoors->region.heightAt(f.x, f.z);
	return spots;
}

std::vector<FruitTree> FruitTreesOf(const World& world, const Tables& tables) {
	const auto* outdoors = std::get_if<Outdoors>(&world);
	if (outdoors == nullptr)
		return {};
	std::vector<FruitTree> trees = fruitTrees(outdoors->region.text, tables);
	for (FruitTree& t : trees)
		t.y = outdoors->region.heightAt(t.x, t.z);
	return trees;
}

void ShowFruit(const FruitTreeState& trees, int gameDay, Scene& scene) {
	for (size_t i = 0; i < trees.trees().size() && i < scene.fruit.size(); i++)
		if (scene.fruit[i] != NO_PLANT)
			scene.standing[scene.fruit[i]].hidden = !trees.shows(i, gameDay);
}

std::vector<PlacedChest> ChestsOf(const World& world) {
	if (const auto* indoors = std::get_if<Indoors>(&world))
		return indoors->map.chests;
	const Region& region = std::get<Outdoors>(world).region;
	std::vector<PlacedChest> chests = region.text.chests;
	for (PlacedChest& c : chests)
		c.y = region.heightAt(c.x, c.z);
	return chests;
}

void ShowChests(const ChestState& chests, Scene& scene) {
	for (size_t i = 0; i < scene.chests.size() && i < chests.chests().size(); i++) {
		const Scene::ShownChest& shown = scene.chests[i];
		const bool opened = chests.opened(i);
		if (shown.shut != NO_PLANT)
			scene.standing[shown.shut].hidden = opened;
		if (shown.open != NO_PLANT)
			scene.standing[shown.open].hidden = !opened;
	}
}

TrapState TrapsOf(const World& world, const Tables& tables, const MapState& state) {
	const auto* indoors = std::get_if<Indoors>(&world);
	TrapState traps;
	traps.enter(state, ChestsOf(world), indoors != nullptr ? &indoors->map : nullptr, tables);
	return traps;
}

void ShowTraps(const TrapState& traps, Scene& scene) {
	for (size_t i = 0; i < scene.traps.size() && i < traps.all().size(); i++)
		if (scene.traps[i] != NO_PLANT) {
			const bool door = traps.all()[i].kind == TrapState::Kind::Door;
			scene.standing[scene.traps[i]].hidden = !traps.seen(i) || (door && traps.spent(i));
		}
}

// The steps ShowWorld reports to the loading screen (plan loading-screen): its view, then each placed decor.
int ShowWorldSteps(const World& world) { return 1 + static_cast<int>(decorOf(world).size()); }

// `loading` (plan loading-screen, may be null) steps once per ShowWorldSteps.
Scene ShowWorld(
	World& world,
	const Tables& tables,
	std::map<std::string, std::unique_ptr<Shared>>& models,
	std::vector<std::string>& errors,
	LoadingScreen* loading
) {
	Scene scene;
	{
		const LoadPhase phase("build the view");
		if (auto* indoors = std::get_if<Indoors>(&world)) {
			indoors->view = std::make_unique<IndoorView>();
			indoors->view->build(indoors->map, tables);
		} else if (auto* outdoors = std::get_if<Outdoors>(&world)) {
			outdoors->view = std::make_unique<TerrainView>();
			outdoors->view->build(outdoors->region);
		}
	}
	if (loading != nullptr)
		loading->step();
	const auto* outdoors = std::get_if<Outdoors>(&world);
	{
		const LoadPhase phase("place decor");
		WorkerPool pool; // the models' pictures decoded side by side, the normal maps compressed there too
		TextureBatch batch(pool);
		const auto heightOf = [&](const PlacedDecor& d) {
			return outdoors != nullptr ? decorHeight(outdoors->region, *tables.decorRow(d.id), d.x, d.z) : d.y;
		};
		scene.standing =
			placeDecor(decorOf(world), heightOf, common(world), tables, models, scene.flames, errors, loading);
	}
	for (const PlacedDecor& d : decorOf(world))
		scene.minimap.decor.push_back({d.x, d.z});
	placeTraps(world, tables, scene, models, errors);
	placeChests(world, tables, scene, models, errors); // before the marks: theirs come and go after the map's own
	if (const auto* indoors = std::get_if<Indoors>(&world)) {
		scene.doors = doorSpots(indoors->map);
		placeMarks(*indoors, tables, scene, models, errors);
		ShowMarks(world, tables, scene);
	} else if (outdoors != nullptr)
		scene.doors = doorSpots(outdoors->region);
	for (const ForageSpot& f : ForageSpotsOf(world, tables)) { // plan foraging: drawn until picked
		Shared* s = loadShared(models, "decor", f.plant->model, f.plant->texture, errors);
		scene.plants.push_back(s != nullptr ? scene.standing.size() : NO_PLANT);
		if (s != nullptr)
			scene.standing.push_back({s, f.x, f.y, f.z, f.yawDeg});
	}
	for (const FruitTree& t : FruitTreesOf(world, tables)) { // plan map-items: the tree itself is a decor
		Shared* s = loadShared(models, "decor", t.fruit->model, t.fruit->texture, errors);
		scene.fruit.push_back(s != nullptr ? scene.standing.size() : NO_PLANT);
		if (s != nullptr)
			scene.standing.push_back({s, t.x, t.y, t.z, t.yawDeg});
	}
	if (outdoors != nullptr) { // plan region-borders: only drawn, no boxes and no names
		const BorderGround ground(outdoors->region);
		for (const PlacedDecor& d : borderTrees(outdoors->region)) {
			const DecorRow& row = *tables.decorRow(d.id); // the loader checked the id
			if (Shared* s = loadShared(models, "decor", row.model, row.texture, errors))
				scene.standing.push_back({s, d.x, ground.heightAt(d.x, d.z), d.z, d.yawDeg});
		}
	}
	return scene;
}

// The door in reach used (plan map-links): its building's screen opens, or the trip to its map comes back.
std::optional<Trip>
UseDoor(const World& world, const Scene& scene, const Camera& cam, const std::string& mapDir, LinkScreens& screens) {
	const int i = doorInReach(scene.doors, cam.body, cam.yawDeg);
	if (i < 0)
		return std::nullopt;
	const auto at = static_cast<size_t>(i);
	if (const auto* indoors = std::get_if<Indoors>(&world)) {
		const IndoorDoor& door = indoors->map.doors[at];
		if (!door.screen.empty())
			screens.openBuilding(door.screen);
		return tripThrough(door, mapName(mapDir));
	}
	const auto* outdoors = std::get_if<Outdoors>(&world);
	if (outdoors == nullptr)
		return std::nullopt;
	const RegionDoor& door = outdoors->region.text.doors[at];
	if (!door.screen.empty())
		screens.openBuilding(door.screen);
	return tripThrough(door);
}

// The use key where no door to a map or building is in reach (plan map-movers): a switch or a mover, the locked one's
// message.
bool UseMover(Indoors& indoors, const Tables& tables, const Party& party, const Camera& cam) {
	const Triggered t = indoors.movers->use(cam.body, cam.yawDeg, [&](std::string_view item) {
		return carries(party, item);
	});
	const ItemRow* key = t.key.empty() ? nullptr : tables.item(t.key);
	if (key != nullptr && t.result == Triggered::Result::Locked)
		ui::message(std::format("Locked: it takes the {}", key->name));
	else if (key != nullptr && t.result == Triggered::Result::Moved && t.opening)
		ui::message(std::format("The {} opens it", key->name));
	return t.result != Triggered::Result::None;
}

// A map's shown name by its directory's name (plan village-horde: its title, "The old mine"). Read once: a door in
// reach asks every frame.
const std::string& TitleOfMap(const std::string& map) {
	static std::map<std::string, std::string> titles;
	const auto [it, added] = titles.try_emplace(map);
	if (added)
		it->second = mapTitle(Paths::findDir(CONTENT_DIR "maps", map));
	return it->second;
}

// Where a door leads, and whether it is an exit (plan classic-mouse-mode's info box, DoorHint).
DoorWay DoorWayOf(const World& world, const Tables& tables, int door) {
	const auto at = static_cast<size_t>(door);
	std::string screen, map;
	bool exit = false;
	if (const auto* indoors = std::get_if<Indoors>(&world)) {
		const IndoorDoor& d = indoors->map.doors[at];
		screen = d.screen;
		map = d.map;
		exit = d.exit;
	} else if (const auto* outdoors = std::get_if<Outdoors>(&world)) {
		const RegionDoor& d = outdoors->region.text.doors[at];
		screen = d.screen;
		map = d.map;
	}
	return {screen.empty() ? TitleOfMap(map) : buildingName(tables, screen), exit};
}

// What a door in reach says on the message line.
std::string DoorHint(const World& world, const Tables& tables, int door) {
	const DoorWay way = DoorWayOf(world, tables, door);
	return doorPrompt(way.to, way.exit);
}

// The trip taken (plan map-links): its map loaded beside `mapDir` and shown, the party at its arrival on the walkable
// ground nearest it. False, with the errors, when the map does not load or has no such arrival: the party stays.
bool TakeTrip(
	const GlWindow& window,
	bool& quit,
	const Trip& trip,
	const Tables& tables,
	const MapStates& maps,
	const StageTime& time,
	std::string& mapDir,
	std::unique_ptr<World>& world,
	Scene& scene,
	Camera& cam,
	std::map<std::string, std::unique_ptr<Shared>>& models,
	std::vector<std::string>& errors
) {
	const std::string dir = siblingMap(mapDir, trip.map);
	// The loading screen (plan loading-screen) from the trip's start; a quit request ends the game after it.
	LoadingScreen loading(window, mapTitle(dir), 0);
	loading.draw();
	const LoadPhase tripTotal("trip total");
	std::unique_ptr<World> next;
	{
		const LoadPhase phase("LoadWorld");
		next = LoadWorld(tables, dir, errors, &maps, time);
	}
	if (!next)
		return false;
	loading.setTotal(ShowWorldSteps(*next));
	Scene shown = ShowWorld(*next, tables, models, errors, &loading);
	quit = loading.quit();
	std::string error;
	std::optional<ArrivalSpot> spot;
	std::optional<Body> body;
	const auto* outdoors = std::get_if<Outdoors>(next.get());
	if (const auto* indoors = std::get_if<Indoors>(next.get()))
		spot = arrivalIn(indoors->map, trip, error);
	else if (outdoors != nullptr)
		spot = arrivalIn(outdoors->region, trip, error);
	const ObstacleGround ground(groundOf(*next), common(*next).obstacles);
	if (spot)
		body = standNear(ground, outdoors != nullptr ? &outdoors->region : nullptr, spot->x, spot->z, spot->feet);
	if (spot && !body)
		error = std::format("{}: no walkable ground near {:.1f} {:.1f}", dir, spot->x, spot->z);
	if (!spot || !body || !errors.empty()) {
		if (!error.empty())
			errors.push_back(error);
		return false;
	}
	scene = std::move(shown);
	world = std::move(next);
	mapDir = dir;
	cam.body = *body;
	cam.yawDeg = spot->yawDeg;
	cam.eyeLag = 0.f;
	return true;
}

bool Restage(
	const GlWindow& window,
	bool& quit,
	const Tables& tables,
	const MapStates& maps,
	const StageTime& time,
	const std::string& mapDir,
	std::unique_ptr<World>& world,
	Scene& scene,
	Camera& cam,
	std::map<std::string, std::unique_ptr<Shared>>& models,
	std::vector<std::string>& errors
) {
	LoadingScreen loading(window, mapTitle(mapDir), 0);
	loading.draw();
	std::unique_ptr<World> next = LoadWorld(tables, mapDir, errors, &maps, time);
	if (!next)
		return false;
	loading.setTotal(ShowWorldSteps(*next));
	Scene shown = ShowWorld(*next, tables, models, errors, &loading);
	quit = loading.quit();
	const auto* outdoors = std::get_if<Outdoors>(next.get());
	const ObstacleGround ground(groundOf(*next), common(*next).obstacles);
	const std::optional<Body> body =
		standNear(ground, outdoors != nullptr ? &outdoors->region : nullptr, cam.body.x, cam.body.z, cam.body.feet);
	if (!body) {
		errors.push_back(std::format("{}: no walkable ground near {:.1f} {:.1f}", mapDir, cam.body.x, cam.body.z));
		return false;
	}
	if (!errors.empty())
		return false;
	scene = std::move(shown);
	world = std::move(next);
	cam.body = *body;
	cam.eyeLag = 0.f;
	return true;
}
