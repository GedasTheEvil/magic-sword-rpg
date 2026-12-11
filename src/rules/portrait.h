#ifndef PORTRAIT_H
#define PORTRAIT_H

#include "character.h"
#include <array>
#include <cstdint>
#include <string>

// The portraits' expressions (plan portraits, design.md Party): the face a character shows on the party bar, by its
// worst condition, and a short hurt face after it lost health. GL-free; tools/portraits.py paints the pictures,
// media/textures/portraits/<portrait>/<expression>.png.

enum class Expression : std::uint8_t { Neutral, Hurt, Afraid, Sick, Unconscious, Dead, Stoned };
constexpr int EXPRESSIONS = 7;
constexpr std::array<const char*, EXPRESSIONS> EXPRESSION_NAMES =
	{"neutral", "hurt", "afraid", "sick", "unconscious", "dead", "stoned"};

constexpr int HURT_FACE_MS = 700; // how long the hurt face shows after a loss of health

// The face of a condition: dead, stoned, unconscious their own; poisoned, diseased, weak sick; afraid, insane,
// paralysed afraid; good and cursed neutral.
[[nodiscard]] Expression conditionExpression(Condition c);
// The face to show: the worst condition's, but the hurt face for HURT_FACE_MS after a loss of health (hurtAt, the
// time of it; below 0 never) while the condition's face is neutral, afraid or sick.
[[nodiscard]] Expression expressionOf(Condition worst, int hurtAt, int now);
// The picture's path from the repo root's media/ directory: textures/portraits/<portrait>/<expression>.png; a
// portrait out of range is portrait 0's.
[[nodiscard]] std::string portraitPicture(int portrait, Expression e);

// When each member last lost health: update() once a frame compares their health with the last frame's, so every
// source of damage (a hit, a fall, a debug key) starts the hurt face without telling it.
class HurtFaces {
  public:
	void update(const Party& party, int now);
	[[nodiscard]] int hurtAt(int member) const { return hurtAt_[static_cast<size_t>(member)]; }
	[[nodiscard]] Expression expression(const PartyTables& tables, const Character& c, int member, int now) const;

  private:
	bool seen_ = false;
	std::array<int, PARTY_SIZE> health_{};
	std::array<int, PARTY_SIZE> hurtAt_{-1, -1, -1, -1};
};

#endif
