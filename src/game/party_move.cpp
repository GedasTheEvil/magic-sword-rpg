#include "party_move.h"
#include "../core/logger.h"
#include "../core/paths.h"
#include "../core/settings_ini.h"
#include "../render/ui_draw.h"
#include "../world/monster_row.h"
#include <SDL3/SDL_scancode.h>
#include <algorithm>
#include <format>
#include <string>

namespace {

constexpr float EYE_CATCH_UP = 3.f; // metres a second: the eye after a step up
constexpr float SOFT_LANDING = 0.4f; // a fall this high sounds as a landing

// The step file of a surface kind: lakebed is under water (dry, it sounds as dirt).
const char* stepFile(size_t kind) {
	if (kind == SURFACE_KINDS)
		return "water";
	return static_cast<SurfaceKind>(kind) == SurfaceKind::Lakebed ? "dirt" : SURFACE_NAMES[kind];
}

// The keys held as the body's move; the turn and look keys turn the camera.
// A D strafe in both camera modes, X jumps (plan key-rebind); Q (attack) and E do nothing yet.
MoveInput ReadKeys(Camera& cam, const bool* keys, float seconds, bool alwaysRun) {
	const float turn = BodyTuning::TURN_SPEED * seconds;
	MoveInput in;
	auto held = [&](SDL_Scancode a, SDL_Scancode b = SDL_SCANCODE_UNKNOWN) {
		return keys[a] || (b != SDL_SCANCODE_UNKNOWN && keys[b]);
	};
	if (held(SDL_SCANCODE_LEFT))
		cam.yawDeg += turn;
	if (held(SDL_SCANCODE_RIGHT))
		cam.yawDeg -= turn;
	in.strafe = (held(SDL_SCANCODE_D) ? 1.f : 0.f) - (held(SDL_SCANCODE_A) ? 1.f : 0.f);
	const float look = BodyTuning::LOOK_SPEED * seconds;
	if (held(SDL_SCANCODE_PAGEUP))
		cam.pitchDeg += look;
	if (held(SDL_SCANCODE_PAGEDOWN))
		cam.pitchDeg -= look;
	if (held(SDL_SCANCODE_END))
		cam.pitchDeg = 0.f;
	cam.pitchDeg = std::clamp(cam.pitchDeg, -BodyTuning::MAX_PITCH_DEG, BodyTuning::MAX_PITCH_DEG);
	in.forward = (held(SDL_SCANCODE_W, SDL_SCANCODE_UP) ? 1.f : 0.f) -
				 (held(SDL_SCANCODE_S, SDL_SCANCODE_DOWN) ? 1.f : 0.f);
	in.yawDeg = cam.yawDeg;
	in.run = runs(held(SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RSHIFT), alwaysRun); // plan always-run
	in.jump = held(SDL_SCANCODE_X);
	return in;
}

} // namespace

void LoadMoveSounds(MoveSounds& sounds) {
	for (size_t k = 0; k < sounds.steps.size(); k++)
		for (size_t foot = 0; foot < 2; foot++)
			sounds.steps[k][foot].Load(
				(MEDIA_DIR "sounds/steps/" + std::string(stepFile(k)) + "_" + std::to_string(foot + 1) + ".wav").c_str()
			);
	sounds.jump.Load(Paths::find(MEDIA_DIR "sounds/characters", "party_jump.wav").c_str());
	sounds.landSoft.Load(Paths::find(MEDIA_DIR "sounds/characters", "party_land_soft.wav").c_str());
	sounds.landHard.Load(Paths::find(MEDIA_DIR "sounds/characters", "party_land_hard.wav").c_str());
}

// One update of the party: the keys, the body's move, the eye after a step, the sounds.
std::optional<HardLanding> Move(
	const World& world,
	const Tables& tables,
	Camera& cam,
	MoveSounds& sounds,
	const bool* keys,
	float seconds,
	bool featherFall,
	bool waterWalk,
	bool alwaysRun
) {
	const MoveInput in = ReadKeys(cam, keys, seconds, alwaysRun);
	const float feet = cam.body.feet;
	const bool wasGrounded = cam.body.grounded;
	const auto* indoors = std::get_if<Indoors>(&world);
	const auto* outdoors = std::get_if<Outdoors>(&world);
	std::optional<OutdoorGround> overWater; // plan water-walk
	if (waterWalk && outdoors != nullptr)
		overWater.emplace(outdoors->region, true);
	const ObstacleGround ground(
		overWater ? static_cast<const Ground&>(*overWater) : groundOf(world),
		outdoors != nullptr ? outdoors->withMonsters : common(world).obstacles
	);
	const MoveEvents events = moveBody(ground, cam.body, in, seconds);
	if (wasGrounded && cam.body.grounded && cam.body.feet > feet)
		cam.eyeLag = std::max(cam.eyeLag - (cam.body.feet - feet), -BodyTuning::STEP);
	cam.eyeLag = std::min(0.f, cam.eyeLag + EYE_CATCH_UP * seconds);

	if (events.jumped)
		sounds.jump.Play(0.6f);
	std::optional<HardLanding> hard;
	if (events.landed && *events.landed >= BodyTuning::FALL_DAMAGE_FROM && featherFall) {
		sounds.landSoft.Play(0.6f); // plan magic-normal-spells
		ui::message(std::format("The party floats down {:.0f} m (Feather Fall)", *events.landed));
	} else if (events.landed && *events.landed >= BodyTuning::FALL_DAMAGE_FROM) {
		sounds.landHard.Play();
		std::optional<float> water;
		if (indoors != nullptr)
			water = indoors->map.water;
		else if (outdoors != nullptr)
			water = outdoors->region.text.water;
		hard = HardLanding{*events.landed, water && *water - cam.body.feet >= BodyTuning::FALL_WATER_DEPTH};
	} else if (events.landed && *events.landed >= SOFT_LANDING)
		sounds.landSoft.Play(0.6f);
	if (events.footsteps > 0) {
		const Tread tread = indoors != nullptr ? treadIndoors(indoors->map, tables, cam.body)
											   : treadOutdoors(outdoors->region, cam.body);
		const size_t kind = tread.water ? SURFACE_KINDS : static_cast<size_t>(tread.surface);
		sounds.steps[kind][static_cast<size_t>(sounds.foot)].Play(0.7f);
		sounds.foot = 1 - sounds.foot;
	}
	return hard;
}
