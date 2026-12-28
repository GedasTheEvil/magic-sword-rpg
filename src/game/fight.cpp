#include "fight.h"
#include "../rules/bounties.h"
#include "../render/gl/gl_includes.h"
#include "../render/gl/matrix_stack.h"
#include "../core/paths.h"
#include "../render/fire.h"
#include "../render/lighting.h"
#include "../rules/magic.h"
#include "../render/ui_draw.h"
#include "../model/model_info.h"
#include "../world/monster_row.h"
#include "../world/rule_names.h"
#include "../world/spell_row.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <numbers>
#include <utility>

namespace {

constexpr float ARROW_LENGTH = 0.8f; // metres
constexpr float KNIFE_LENGTH = 0.38f; // a monster's thrown weapon
constexpr float HURT_TINT[3] = {1.f, 0.45f, 0.45f};
constexpr float GHOST_GLOW = 1.5f; // a see-through one is paler than the light on it (plan bog-dead)

float degrees(float radians) { return radians * 180.f / std::numbers::pi_v<float>; }

// A bird on the wing shows its fly clip (plan village-animals); a model without one (a bat) its state's.
ModelState clipOf(const Monster& m, const ModelInfo& info) {
	if (m.aloft && m.alive() && info.Clip(ModelState::Fly).present)
		return ModelState::Fly;
	if (helpless(m) && m.alive() && m.state != MonsterState::Lie && m.state != MonsterState::Rise)
		return ModelState::Idle; // stunned or held (plan monster-conditions)
	if (m.halted && m.alive()) // no way on (plan creatures-fences)
		return ModelState::Idle;
	switch (m.state) {
	case MonsterState::Idle:
		return ModelState::Idle;
	case MonsterState::Lie:
	case MonsterState::Rise:
		return ModelState::Rise;
	case MonsterState::Attack:
		return ModelState::Attack;
	case MonsterState::Shoot: // a caster's model without a ranged clip bites (plan monster-spells)
		return info.Clip(ModelState::AttackRanged).present ? ModelState::AttackRanged : ModelState::Attack;
	case MonsterState::Dead:
		return ModelState::Die;
	case MonsterState::Chase:
	case MonsterState::Flee: // at full speed (plan animal-models)
		return info.Clip(ModelState::Run).present ? ModelState::Run : ModelState::Move;
	case MonsterState::Wander:
	case MonsterState::Home:
		return ModelState::Move;
	}
	return ModelState::Idle;
}

} // namespace

// A model's clips (plan fast-loading): shared by the rows that use the same model and clip set, whatever their texture.
struct Fight::Shape {
	ModelInfo info;
	ClipModels clips;
};

struct Fight::Look {
	std::shared_ptr<Shape> shape;
	Texture texture;
	Sound bite, die, notice;
};

Fight::Fight(FightState& state, bool sound) : state_(state), sound_(sound) {
	if (!sound_)
		return;
	swing_.Load(Paths::find(MEDIA_DIR "sounds/items", "sword_swing.wav").c_str());
	hit_.Load(Paths::find(MEDIA_DIR "sounds/items", "sword_hit.wav").c_str());
	release_.Load(Paths::find(MEDIA_DIR "sounds/items", "bow_release.wav").c_str());
	arrowHit_.Load(Paths::find(MEDIA_DIR "sounds/items", "arrow_hit.wav").c_str());
	coins_.Load(Paths::find(MEDIA_DIR "sounds/items", "amulet.wav").c_str());
	cast_.Load(Paths::find(MEDIA_DIR "sounds/items", "spell_cast.wav").c_str()); // plan magic-normal-spells
	spellHit_.Load(Paths::find(MEDIA_DIR "sounds/items", "power_hit.wav").c_str());
}

Fight::~Fight() = default;

FightState::ShapeOf Fight::shapeOf() {
	return [this](const MonsterRow& row, std::vector<std::string>& errors) -> const ModelInfo* {
		const Look* look = lookFor(row, errors);
		return look != nullptr ? &look->shape->info : nullptr;
	};
}

Fight::Look* Fight::lookOf(size_t i) const {
	const auto it = looks_.find(state_.monsters()[i].row->id);
	return it != looks_.end() ? it->second.get() : nullptr;
}

void Fight::enter(
	const MonsterGround& world,
	const Tables& tables,
	const std::vector<Obstacle>& decor,
	const MapState& state,
	std::vector<std::string>& errors
) {
	state_.enter(world, tables, decor, state, shapeOf(), errors);
	if (!world.empty() && !arrow_.model)
		loadThrown(arrow_, "arrow", ARROW_LENGTH);
	play();
}

void Fight::loadThrown(Thrown& thrown, const std::string& name, float length) {
	auto model = std::make_unique<AnimatedModel>();
	if (model->Load(Paths::find(MEDIA_DIR "models/items", name + ".md3").c_str()) == 0)
		return;
	thrown.texture.LoadPNG(Paths::find(MEDIA_DIR "textures/items", name + ".png").c_str());
	model->BindTexture(thrown.texture.ID());
	model->Centrify();
	model->Compile();
	thrown.model = std::move(model);
	thrown.length = length;
}

int Fight::join(const Tables& tables, const std::vector<Joiner>& walkers, int first, bool attacked) {
	const int i = state_.join(tables, walkers, first, shapeOf(), attacked);
	play();
	return i;
}

void Fight::addBounty(const Tables& tables, const Bounty& bounty) {
	state_.addBounty(tables, bounty.monster, bountyKey(bounty), bounty.x, bounty.z, shapeOf());
	play();
}

void Fight::respawn(const Tables& tables, const std::vector<Obstacle>& decor) {
	state_.respawn(tables, decor);
	play();
}

void Fight::update(const Ground& ground, const FightParty& p, float seconds, bool bites) {
	state_.update(ground, p, seconds, bites);
	play();
}

void Fight::flyMissiles(const FightParty& p, float seconds) {
	state_.flyMissiles(p, seconds);
	play();
}

void Fight::strike(const FightParty& p, int i) {
	state_.strike(p, i);
	play();
}

bool Fight::attack(const FightParty& p, int& selected, int target, int now) {
	const bool acted = state_.attack(p, selected, target, now);
	play();
	return acted;
}

bool Fight::shootFree(const FightParty& p, int selected, const ViewRay& ray, int now) {
	const bool shot = state_.shootFree(p, selected, ray, now);
	play();
	return shot;
}

bool Fight::cast(
	const FightParty& p,
	int member,
	const SpellRow& spell,
	int monster,
	int character,
	int now,
	const ItemRow* scroll,
	int mark
) {
	const bool cast = state_.cast(p, member, spell, monster, character, now, scroll, mark);
	play();
	return cast;
}

void Fight::loot(const FightParty& p, int i, int selected) {
	state_.loot(p, i, selected, [](const ItemRow& item) { return itemCellsOf(item, MEDIA_DIR); });
	play();
}

void Fight::playHit() { hit_.Play(0.7f); }

void Fight::playCoins() { coins_.Play(0.6f); }

void Fight::killNearest(const FightParty& p) {
	state_.killNearest(p);
	play();
}

void Fight::play() {
	for (const FightEvent& e : state_.takeEvents()) {
		Look* look = e.monster >= 0 ? lookOf(static_cast<size_t>(e.monster)) : nullptr;
		switch (e.kind) {
		case FightEvent::Kind::Message:
			ui::message(e.text);
			break;
		case FightEvent::Kind::Swing:
			swing_.Play(0.7f);
			break;
		case FightEvent::Kind::Hit:
			hit_.Play(0.7f);
			break;
		case FightEvent::Kind::Release: // a thrown knife leaves no bow (plan bandits-thieves)
			if (e.monster >= 0 && !state_.monsters()[static_cast<size_t>(e.monster)].row->missile.empty())
				swing_.Play(0.7f);
			else
				release_.Play(0.7f);
			break;
		case FightEvent::Kind::ArrowHit:
			arrowHit_.Play(0.7f);
			break;
		case FightEvent::Kind::Coins:
			coins_.Play(0.6f);
			break;
		case FightEvent::Kind::Cast:
			cast_.Play(0.7f);
			break;
		case FightEvent::Kind::SpellHit:
			spellHit_.Play(0.7f);
			break;
		case FightEvent::Kind::Bite:
			if (look != nullptr)
				look->bite.Play(0.7f);
			break;
		case FightEvent::Kind::Die:
			if (look != nullptr)
				look->die.Play(0.8f);
			break;
		case FightEvent::Kind::Notice:
			if (look != nullptr)
				look->notice.Play(0.7f);
			break;
		}
	}
}

Fight::Look* Fight::lookFor(const MonsterRow& row, std::vector<std::string>& errors) {
	if (const auto it = looks_.find(row.id); it != looks_.end())
		return it->second.get();
	auto look = std::make_unique<Look>();
	const std::string folder = modelFolder(row.clips);
	const std::string name = folder + "/" + row.model;
	const std::string shapeKey = name + "#" + std::to_string(static_cast<int>(row.clips));
	std::shared_ptr<Shape>& shape = shapes_[shapeKey];
	if (!shape) {
		shape = std::make_shared<Shape>();
		ClipMeshes meshes;
		if (!LoadClips(name.c_str(), clipFiles(row.clips), shape->info, &meshes)) {
			shapes_.erase(shapeKey);
			errors.push_back("no model media/models/" + name);
			return nullptr;
		}
		MakeClipModels(shape->info, std::move(meshes), shape->clips);
	}
	look->shape = shape;
	if (!row.missile.empty() && !knives_.contains(row.missile))
		loadThrown(knives_[row.missile], row.missile, KNIFE_LENGTH);
	look->texture.LoadPNG(Paths::find(MEDIA_DIR "textures/" + folder, row.texture + ".png").c_str());
	if (sound_) {
		const std::string bite = Paths::find(MEDIA_DIR "sounds/monsters", row.model + "_att.wav");
		if (std::filesystem::exists(bite))
			look->bite.Load(bite.c_str());
		const std::string die = Paths::find(MEDIA_DIR "sounds/monsters", row.model + "_die.wav");
		if (std::filesystem::exists(die))
			look->die.Load(die.c_str());
		const std::string notice = Paths::find(MEDIA_DIR "sounds/monsters", row.model + "_wake.wav"); // plan wolves
		if (std::filesystem::exists(notice))
			look->notice.Load(notice.c_str());
	}
	return (looks_[row.id] = std::move(look)).get();
}

void Fight::show(size_t i) const {
	const Monster& m = state_.monsters()[i];
	const FightState::Shown& s = state_.shown()[i];
	const Look* look = lookOf(i);
	const ModelState shown = s.info->Shown(s.state);
	const AnimatedModel* clip = look->shape->clips[static_cast<size_t>(shown)].get();
	if (clip == nullptr)
		return;
	gMv.push();
	gMv.translate(m.x, m.y, m.z);
	gMv.rotate(m.yawDeg + m.row->facingDeg, 0.f, 1.f, 0.f);
	gMv.scale(m.row->size, m.row->size, m.row->size);
	const float alpha = m.row->opacity;
	if (m.hurt > 0.f)
		Lighting::batch().colour(HURT_TINT[0], HURT_TINT[1], HURT_TINT[2], alpha);
	else if (alpha < 1.f)
		Lighting::batch().colour(GHOST_GLOW, GHOST_GLOW, GHOST_GLOW, alpha);
	clip->Show(s.playback[static_cast<size_t>(shown)], look->texture.ID());
	if (m.hurt > 0.f || alpha < 1.f)
		Lighting::batch().colour(1.f, 1.f, 1.f, 1.f);
	gMv.pop();
}

bool Fight::showPortrait(size_t i, float yawDeg) const {
	const Look* look = i < state_.monsters().size() ? lookOf(i) : nullptr;
	if (look == nullptr || state_.shown()[i].info == nullptr)
		return false;
	const FightState::Shown& s = state_.shown()[i];
	const ModelState shown = s.info->Shown(s.state);
	const AnimatedModel* clip = look->shape->clips[static_cast<size_t>(shown)].get();
	if (clip == nullptr)
		return false;
	gMv.push();
	gMv.rotate(yawDeg + state_.monsters()[i].row->facingDeg, 0.f, 1.f, 0.f);
	clip->Show(s.playback[static_cast<size_t>(shown)], look->texture.ID());
	gMv.pop();
	return true;
}

void Fight::castShadows(float eyeX, float eyeZ, float range) const {
	for (size_t i = 0; i < state_.monsters().size(); i++) {
		const Monster& m = state_.monsters()[i];
		if (m.row->opacity < 1.f)
			continue; // a ghost casts none (plan bog-dead)
		if (!state_.gone(i) && state_.shown()[i].info != nullptr && std::hypot(m.x - eyeX, m.z - eyeZ) < range)
			show(i);
	}
}

void Fight::pose() {
	for (size_t i = 0; i < state_.monsters().size(); i++) {
		const Monster& m = state_.monsters()[i];
		FightState::Shown& s = state_.shown()[i];
		if (state_.gone(i) || s.info == nullptr)
			continue;
		const ModelInfo& info = *s.info;
		info.Enter(s.state, clipOf(m, info), s.playback);
		if (s.state == ModelState::Rise) { // plan bog-dead: its frame is how far it has risen
			AnimPlayback& rise = s.playback[static_cast<size_t>(info.Shown(ModelState::Rise))];
			rise.frame = m.risen * static_cast<float>(info.Clip(info.Shown(ModelState::Rise)).frames - 1);
			rise.step = 0.f;
		} else if (!frozen_)
			info.Advance(s.state, s.playback, m.alive() && !helpless(m) ? speedFactor(m) : 1.f); // slowed: slow legs
	}
}

void Fight::draw(float eyeX, float eyeZ, float aheadX, float aheadZ) const {
	constexpr float BEHIND = 12.f;
	for (size_t i = 0; i < state_.monsters().size(); i++) {
		const Monster& m = state_.monsters()[i];
		if (state_.gone(i) || state_.shown()[i].info == nullptr || m.row->opacity < 1.f) // drawGhosts
			continue;
		if ((m.x - eyeX) * aheadX + (m.z - eyeZ) * aheadZ < -BEHIND)
			continue;
		show(i);
	}
	for (const FightState::Missile& m : state_.missiles()) {
		if (m.glows()) // drawSpells
			continue;
		const auto knife = m.from.monster()
							   ? knives_.find(state_.monsters()[static_cast<size_t>(m.from.index)].row->missile)
							   : knives_.end();
		drawThrown(knife != knives_.end() ? knife->second : arrow_, {m.x, m.y, m.z}, {m.dx, m.dy, m.dz});
	}
}

void Fight::drawArrow(const std::array<float, 3>& at, const std::array<float, 3>& way) const {
	drawThrown(arrow_, at, way);
}

void Fight::drawThrown(const Thrown& thrown, const std::array<float, 3>& at, const std::array<float, 3>& way) {
	if (!thrown.model)
		return;
	gMv.push();
	gMv.translate(at[0], at[1], at[2]);
	gMv.rotate(degrees(std::atan2(way[0], way[2])), 0.f, 1.f, 0.f);
	// The model lies along its y: turned onto the flight, up or down by its slope.
	gMv.rotate(90.f - degrees(std::asin(std::clamp(way[1], -1.f, 1.f))), 1.f, 0.f, 0.f);
	gMv.scale(thrown.length, thrown.length, thrown.length);
	thrown.model->Show(AnimPlayback{}, thrown.texture.ID());
	gMv.pop();
}

void Fight::drawGhosts(float eyeX, float eyeZ) const {
	std::vector<std::pair<float, size_t>> order; // the farthest first
	for (size_t i = 0; i < state_.monsters().size(); i++) {
		const Monster& m = state_.monsters()[i];
		if (m.row->opacity < 1.f && !state_.gone(i) && state_.shown()[i].info != nullptr)
			order.emplace_back(-std::hypot(m.x - eyeX, m.z - eyeZ), i);
	}
	if (order.empty())
		return;
	std::ranges::sort(order);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	for (const auto& [away, i] : order) {
		// Its nearest surface into the depth first (GL_LEQUAL): only that one shows, not the limbs behind it.
		glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
		show(i);
		glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
		show(i);
	}
	glDisable(GL_BLEND);
}

void Fight::drawSpells() const {
	std::uint32_t seed = 1;
	for (const FightState::Missile& m : state_.missiles()) {
		if (!m.glows())
			continue;
		const Rgb c = damageColour(m.type);
		if (m.spell != nullptr &&
			m.spell->effect == SpellEffect::Rain) { // plan magic-master: a big one, a tail behind it
			for (int k = 3; k >= 0; k--) {
				const float back = 0.45f * static_cast<float>(k), size = 1.3f - 0.3f * static_cast<float>(k);
				Fire::glow(m.x - m.dx * back, m.y - m.dy * back, m.z - m.dz * back, size, c.r, c.g, c.b, seed++, 0.5f);
			}
			continue;
		}
		Fire::glow(m.x, m.y, m.z, 0.6f, c.r, c.g, c.b, seed++);
	}
	for (const FightState::Flare& f : state_.flares()) { // plan magic-expert-effects
		const Rgb c = spellColour(f.school);
		Fire::glow(f.x, f.y, f.z, 0.9f, c.r, c.g, c.b, seed++);
	}
}

void Fight::minimapDots(
	Rank rank,
	std::vector<ui::Point>& monsters,
	std::vector<ui::Point>& peaceful,
	std::vector<ui::Point>& corpses
) const {
	for (size_t i = 0; i < state_.monsters().size(); i++) {
		const Monster& m = state_.monsters()[i];
		if (m.alive())
			(rank >= Rank::Master && !m.hostile ? peaceful : monsters).push_back({m.x, m.z});
		else if (rank >= Rank::Expert && !state_.gone(i) && m.corpse())
			corpses.push_back({m.x, m.z});
	}
}
