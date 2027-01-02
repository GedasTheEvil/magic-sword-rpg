#include "villagers.h"

#include "../render/gl/matrix_stack.h"
#include "../core/logger.h"
#include "../core/paths.h"
#include "../core/rng.h"
#include "../rules/combat.h"
#include "../rules/hirelings.h"
#include "../world/monster_row.h"
#include "../world/people_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace {

constexpr int IDLE_PACE_PERCENT = 12; // one villager's idle clip plays up to so much faster or slower than its speed

} // namespace

Villagers::~Villagers() = default;

void Villagers::enter(
	const Region* region,
	const Tables& tables,
	const std::vector<Obstacle>& decor,
	std::vector<std::string>& errors
) {
	region_ = region;
	walkers_ = Walkers{};
	shown_.clear();
	if (region_ == nullptr)
		return;
	walkers_ = Walkers(*region_, tables, decor, 0x5eedULL);
	dress(errors);
}

void Villagers::dress(std::vector<std::string>& errors) {
	shown_.clear();
	Rng rng; // for the eye alone: the same each time, so that a scenario's picture stays as it was
	const auto show = [&](Shown s) { // each at its own frame and pace: no two breathe and sway in step
		s.playback = s.look->info.SpawnPlayback(rng);
		s.pace = 1.f + static_cast<float>(rng.range(-IDLE_PACE_PERCENT, IDLE_PACE_PERCENT)) / 100.f;
		shown_.push_back(s);
	};
	for (const Walker& w : walkers_.all) {
		const std::string key = w.row->model + "/" + w.row->texture;
		Shown s;
		if (const auto it = looks_.find(key); it != looks_.end()) {
			s.look = it->second.get();
			show(s);
			continue;
		}
		auto look = std::make_unique<Look>();
		const std::string name = "villagers/" + w.row->model;
		ClipMeshes meshes;
		if (!LoadClips(name.c_str(), VILLAGER_CLIPS, look->info, &meshes)) {
			errors.push_back("no model media/models/" + name + ".glb");
			shown_.push_back(s);
			continue;
		}
		MakeClipModels(look->info, std::move(meshes), look->clips);
		look->texture.LoadPNG(Paths::find(MEDIA_DIR "textures/villagers", w.row->texture + ".png").c_str());
		s.look = look.get();
		looks_[key] = std::move(look);
		show(s);
	}
}

void Villagers::arrange(const Party& party, std::string_view map, const Tables& tables) {
	if (region_ == nullptr)
		return;
	std::vector<Walkers::Settled> settled;
	for (const auto& [npc, at] : party.settled)
		if (const NpcRow* row = tables.npc(npc); row != nullptr && at.map == map)
			settled.push_back({row, at.x, at.z});
	const auto gone = [&](const std::string& npc) { return away(party, npc); };
	if (!walkers_.arrange(*region_, gone, settled))
		return;
	std::vector<std::string> errors;
	dress(errors);
	for (const std::string& e : errors)
		LOG_ERROR("villagers", e);
}

void Villagers::update(const Ground& ground, const PartySpot& party, float seconds) {
	if (region_ != nullptr)
		walkers_.update(*region_, ground, party, seconds);
}

int Villagers::pick(const ViewRay& ray) const {
	int best = -1;
	float bestT = std::numeric_limits<float>::max();
	for (size_t i = 0; i < walkers_.all.size(); i++) {
		const Walker& w = walkers_.all[i];
		// A capsule round the body: three spheres up it.
		for (const float up : {0.25f, 0.55f, 0.85f}) {
			const float r = std::max(WalkerTuning::RADIUS, w.row->size * 0.2f);
			const float cx = w.x - ray.x, cy = w.y + w.row->size * up - ray.y, cz = w.z - ray.z;
			const float t = cx * ray.dx + cy * ray.dy + cz * ray.dz;
			if (t <= 0.f || t >= bestT)
				continue;
			const float px = cx - ray.dx * t, py = cy - ray.dy * t, pz = cz - ray.dz * t;
			if (px * px + py * py + pz * pz <= r * r) {
				best = static_cast<int>(i);
				bestT = t;
			}
		}
	}
	return best;
}

int Villagers::inReach(const PartySpot& party, float yawDeg) const { return walkers_.inReach(party, yawDeg); }

int Villagers::inView(const PartySpot& party, float yawDeg, float& distance) const {
	return walkers_.inView(party, yawDeg, CombatTuning::SHOT_RANGE, FightState::VIEW_HALF_DEG, &distance);
}

std::vector<FightState::Joiner> Villagers::leave() {
	std::vector<FightState::Joiner> out;
	for (size_t i = 0; i < walkers_.all.size(); i++) {
		const Walker& w = walkers_.all[i];
		out.push_back({w.row, static_cast<int>(i), w.x, w.y, w.z, w.yawDeg, w.key});
	}
	walkers_.clear();
	shown_.clear();
	return out;
}

std::vector<FightState::Joiner> Villagers::leaveAlone(int i) {
	const Walker& w = walkers_.all[static_cast<size_t>(i)];
	std::vector<FightState::Joiner> out{{w.row, i, w.x, w.y, w.z, w.yawDeg, w.key}};
	walkers_.all.erase(walkers_.all.begin() + i);
	shown_.erase(shown_.begin() + i);
	return out;
}

std::vector<FightState::Joiner> Villagers::leaveDead(const std::map<std::string, DeadMonster>& kills) {
	std::vector<FightState::Joiner> out;
	for (size_t i = walkers_.all.size(); i-- > 0;) {
		const Walker& w = walkers_.all[i];
		if (!kills.contains(std::string(FightState::VILLAGER_KEY) + w.key))
			continue;
		out.push_back({w.row, static_cast<int>(i), w.x, w.y, w.z, w.yawDeg, w.key});
		walkers_.all.erase(walkers_.all.begin() + static_cast<std::ptrdiff_t>(i));
		shown_.erase(shown_.begin() + static_cast<std::ptrdiff_t>(i));
	}
	return out;
}

const NpcRow& Villagers::talkTo(int i, const PartySpot& party) {
	walkers_.talkTo(i, party);
	return *walkers_.all[static_cast<size_t>(i)].row;
}

void Villagers::addObstacles(std::vector<Obstacle>& out) const { walkers_.addObstacles(out); }

void Villagers::show(size_t i) const {
	const Walker& w = walkers_.all[i];
	const Shown& s = shown_[i];
	const ModelState state = s.look->info.Shown(s.state);
	const AnimatedModel* clip = s.look->clips[static_cast<size_t>(state)].get();
	if (clip == nullptr)
		return;
	gMv.push();
	gMv.translate(w.x, w.y, w.z);
	gMv.rotate(w.yawDeg + w.row->facingDeg, 0.f, 1.f, 0.f);
	gMv.scale(w.row->size, w.row->size, w.row->size);
	clip->Show(s.playback[static_cast<size_t>(state)], s.look->texture.ID());
	gMv.pop();
}

bool Villagers::showPortrait(size_t i, float yawDeg) const {
	if (i >= shown_.size() || shown_[i].look == nullptr)
		return false;
	const Shown& s = shown_[i];
	const ModelState state = s.look->info.Shown(s.state);
	const AnimatedModel* clip = s.look->clips[static_cast<size_t>(state)].get();
	if (clip == nullptr)
		return false;
	gMv.push();
	gMv.rotate(yawDeg + walkers_.all[i].row->facingDeg, 0.f, 1.f, 0.f);
	clip->Show(s.playback[static_cast<size_t>(state)], s.look->texture.ID());
	gMv.pop();
	return true;
}

void Villagers::castShadows(float eyeX, float eyeZ, float range) const {
	for (size_t i = 0; i < walkers_.all.size(); i++) {
		const Walker& w = walkers_.all[i];
		if (shown_[i].look != nullptr && std::hypot(w.x - eyeX, w.z - eyeZ) < range)
			show(i);
	}
}

void Villagers::pose() {
	for (size_t i = 0; i < walkers_.all.size(); i++) {
		Shown& s = shown_[i];
		if (s.look == nullptr)
			continue;
		const Walker& w = walkers_.all[i];
		const ModelState stands = w.shot > 0.f ? ModelState::AttackRanged : ModelState::Idle;
		s.look->info.Enter(s.state, w.state == WalkerState::Walk ? ModelState::Move : stands, s.playback);
		s.look->info.Advance(s.state, s.playback, s.state == ModelState::Idle ? s.pace : 1.f);
	}
}

void Villagers::draw(float eyeX, float eyeZ, float aheadX, float aheadZ) const {
	constexpr float BEHIND = 12.f;
	for (size_t i = 0; i < walkers_.all.size(); i++) {
		const Walker& w = walkers_.all[i];
		if (shown_[i].look != nullptr && (w.x - eyeX) * aheadX + (w.z - eyeZ) * aheadZ >= -BEHIND)
			show(i);
	}
}
