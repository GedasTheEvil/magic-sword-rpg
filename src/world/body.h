#ifndef BODY_H
#define BODY_H

#include <cmath>
#include <numbers>

// The party's body (design.md, Maps, The body; plan first-person-movement): one cylinder that walks, steps, jumps and
// falls. The movement (movement.h) and the map checker read these numbers, so a change here changes both.
namespace BodyTuning {

constexpr float RADIUS = 0.4f; // metres
constexpr float HEIGHT = 1.8f;
constexpr float EYE_HEIGHT = 1.6f;
constexpr float STEP = 0.5f; // the highest step up, walking
constexpr float AIR_STEP = 0.1f; // the highest step up in the air: a jump reaches its height and a hair more
constexpr float MAX_SLOPE_DEG = 40.f; // the steepest ground it walks up
constexpr float JUMP_UP = 1.f; // the top of a jump, feet over the ground
constexpr float JUMP_ACROSS = 3.f; // the length of a jump on flat ground, the fastest one
constexpr float FALL_DAMAGE_FROM = 6.f; // a fall this high hurts (the damage: fallDamage, plan fall-damage)
constexpr float FALL_WATER_DEPTH = 0.5f; // water this deep halves a fall's damage
constexpr float WATER_SINK = 0.15f; // Water Walk (plan water-walk): the soles go this deep into the surface
constexpr float WADE_DEPTH = 1.f; // the deepest water it walks into; deeper stops it as the shore (design.md, Movement)

constexpr float WALK_SPEED = 4.f; // metres a second
constexpr float RUN_SPEED = 7.f;
constexpr float TURN_SPEED = 120.f; // degrees a second, the turn keys
constexpr float LOOK_SPEED = 90.f; // degrees a second, the look up and down keys
constexpr float MAX_PITCH_DEG = 85.f;
constexpr float STRIDE = 2.f; // metres between two footsteps

// A jump takes off at most this fast across (walking speed): JUMP_ACROSS is the length of the fastest jump.
constexpr float JUMP_SPEED_ACROSS = WALK_SPEED;
constexpr float JUMP_SECONDS = JUMP_ACROSS / JUMP_SPEED_ACROSS; // in the air on flat ground
// The gravity that makes the jump JUMP_UP high in JUMP_SECONDS: up for half of it, down for the other half.
constexpr float GRAVITY = 8.f * JUMP_UP / (JUMP_SECONDS * JUMP_SECONDS); // metres a second squared
constexpr float JUMP_SPEED_UP = GRAVITY * JUMP_SECONDS / 2.f;

// The slope limit as a gradient: rise per metre across.
inline float maxGradient() { return std::tan(MAX_SLOPE_DEG * std::numbers::pi_v<float> / 180.f); }

} // namespace BodyTuning

#endif
