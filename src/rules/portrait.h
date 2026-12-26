#ifndef PORTRAIT_H
#define PORTRAIT_H

#include "../core/rng.h"
#include "character.h"
#include "../world/rule_names.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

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

// ---- The idle faces (plan living-portraits): now and then, at random, a neutral face blinks, glances aside, rolls its
// head or yawns.

// A frame of the idle motion, Still the neutral face itself. Left and right are the picture's; the half turns play on
// the way there and back.
enum class IdleFrame : std::uint8_t {
	Still,
	BlinkHalf,
	Blink,
	LookLeftHalf,
	LookLeft,
	LookRightHalf,
	LookRight,
	LookUp,
	LookDown,
	LookUpLeft,
	LookUpRight,
	Yawn1,
	Yawn2,
	Yawn3
};
constexpr int IDLE_FRAMES = 14;
constexpr std::array<const char*, IDLE_FRAMES> IDLE_FRAME_NAMES = {
	"neutral",
	"blink_half",
	"blink",
	"look_left_half",
	"look_left",
	"look_right_half",
	"look_right",
	"look_up",
	"look_down",
	"look_up_left",
	"look_up_right",
	"yawn_1",
	"yawn_2",
	"yawn_3"
};
[[nodiscard]] std::string idlePicture(int portrait, IdleFrame f); // as portraitPicture: the idle frame's

enum class IdleAct : std::uint8_t { Blink, Glance, HeadRoll, Yawn };
struct IdleStep {
	IdleFrame frame = IdleFrame::Still;
	int ms = 0;
};

// When and how long (milliseconds), how likely (percent).
namespace IdleTuning {
constexpr int BLINK_EVERY_MIN = 2000, BLINK_EVERY_MAX = 6000;
constexpr int ACT_EVERY_MIN = 8000, ACT_EVERY_MAX = 25000; // a glance, a head roll or a yawn
constexpr int LID_HALF_MS = 60, LID_CLOSED_MS = 80;
constexpr int DOUBLE_BLINK_PERCENT = 15, DOUBLE_BLINK_GAP_MS = 120;
constexpr int TURN_MS = 70; // a half turn's frame
constexpr int GLANCE_MIN_MS = 600, GLANCE_MAX_MS = 1500;
constexpr int GLANCE_BLINK_PERCENT = 30; // a blink's half frame on the way back
constexpr int ROLL_MS = 120;
constexpr int YAWN_STEP_MS = 250, YAWN_HOLD_MS = 1000;
constexpr int ROLL_PERCENT = 12, YAWN_PERCENT = 10, YAWN_NIGHT_PERCENT = 35; // of the acts; the rest glances
constexpr int NIGHT_FROM_HOUR = 22, NIGHT_TO_HOUR = 5;
} // namespace IdleTuning

[[nodiscard]] bool yawnsMore(int hour); // the night: 22:00 to 5:00
// An act's frames, each with its time; which way, how long and a double blink from `rng`.
[[nodiscard]] std::vector<IdleStep> idleSteps(IdleAct act, Rng& rng);

// The four members' idle faces, each with its own timers and random stream, so they never act in step. On the UI's
// time (GameClock), so they live on while the world waits; never saved. The same seed gives the same frames.
class IdleFaces {
  public:
	explicit IdleFaces(std::uint64_t seed = 1);
	// Once a frame, with the faces the conditions and hits give: only a neutral one moves, any other cuts its act
	// short.
	void update(const std::array<Expression, PARTY_SIZE>& faces, bool night, int now);
	[[nodiscard]] IdleFrame frame(int member) const { return members_[static_cast<size_t>(member)].shown; }

  private:
	struct Member {
		Rng rng;
		IdleFrame shown = IdleFrame::Still;
		std::vector<IdleStep> steps; // the act under way, empty: none
		int startedAt = 0;
		bool waiting = false; // the two times below are set
		int blinkAt = 0, actAt = 0;
		void rest();
		void move(bool night, int now);
	};
	std::array<Member, PARTY_SIZE> members_;
	int last_ = 0;
};

#endif
