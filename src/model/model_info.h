#ifndef MODEL_INFO_H
#define MODEL_INFO_H

#include "md3_mesh.h"
#include "skinned_mesh.h"
#include "../core/rng.h"
#include <array>
#include <memory>
#include <vector>

// Animation clips. Each is one file, see ClipFile; a missing optional clip shows the reference clip.
enum class ModelState : unsigned char {
	Die = 0,
	Idle = 1,
	Move = 2,
	Attack = 3,
	Jump = 4,
	Climb = 5,
	Rise = 6,
	AttackRanged = 7,
	Crouch = 8, // the player crouched, still (plan crouch)
	CrouchWalk = 9,
	CrouchDown = 10, // standing to crouched; its frame follows Player::crouchPhase
	Drag = 11, // the player bent over a thing dragged, still (plan drag-animation)
	DragPull = 12, // stepping back, pulling it
	DragPush = 13, // stepping forward, pushing it
	DragDown = 14, // standing to bent over; its frame follows Player::crouchPhase
	Fly = 15, // a bird on the wing (plan village-animals)
	Run = 16 // a chase or a flight at full speed (plan animal-models); without the clip the walk stands in
};
constexpr int MODEL_STATE_COUNT = 17;

// The game's update tick (the sim steps every UPDATE_TICK_MS).
constexpr int UPDATE_TICK_MS = 16;

// AdvancePlayback steps a clip every FRAME_STEP_MS, on the first tick past it: FRAME_STEP_PERIOD_MS on 16 ms ticks,
// more when the game's ticks run late. BlendOf spreads a step over the last one's length, so a fast clip (a walk of
// many frames a step) does not hold still at each step's end and shake.
constexpr int FRAME_STEP_MS = 100;
constexpr int FRAME_STEP_PERIOD_MS = (FRAME_STEP_MS + UPDATE_TICK_MS - 1) / UPDATE_TICK_MS * UPDATE_TICK_MS;

// Playback position of one animation. Monsters of one type share one model, so each keeps its own.
struct AnimPlayback {
	float frame = 0.0f;
	int stepStart = 0; // GameClock ms when the frame last advanced
	float step = 0.0f; // what the next step adds (AdvancePlayback); 0: a frame set by hand, drawn as it is
	int stepMs = FRAME_STEP_PERIOD_MS; // how long the last step took: BlendOf spreads the next one over that
};

// Playback of every clip, indexed by ModelState. Kept by each monster / the player, the clips are shared.
using ClipPlayback = std::array<AnimPlayback, MODEL_STATE_COUNT>;

// Steps p through a clip of frameCount frames on the clock: speed / 25 frames every FRAME_STEP_MS. A looping clip
// starts over, a one-shot one holds its last frame.
// AdvancePlayback's speed for this many frames a second: it steps 0.04 * speed frames every FRAME_STEP_PERIOD_MS.
[[nodiscard]] constexpr float SpeedOf(float framesPerSecond) {
	return framesPerSecond * static_cast<float>(FRAME_STEP_PERIOD_MS) / 40.f;
}
void AdvancePlayback(AnimPlayback& p, int frameCount, bool loop, float speed);
// The frame one step of AdvancePlayback moves frame to.
[[nodiscard]] float NextFrame(float frame, int frameCount, bool loop, float step);

// What a model draws (plan model-frame-interpolation): key frame a, blended toward b by t in [0, 1).
struct FrameBlend {
	int a = 0;
	int b = 0;
	float t = 0.0f;
};
// The pose of p at GameClock ms now: its frame plus the part of the step under way, the clock snapped to rate steps a
// second first. Never past what the next step sets: a looping clip goes on from its last frame to frame 0, a
// one-shot one holds its last. rate 0 (key frames): p's frame, no blend.
[[nodiscard]] FrameBlend BlendOf(const AnimPlayback& p, int frameCount, bool loop, int now, int rate);

// media/models/<category>/<name><suffix>.md3 for one clip. The first entry of a list is the reference clip:
// it is required, sets the normalization of all clips (frame 0) and stands in for missing optional ones.
struct ClipFile {
	ModelState state;
	const char* suffix;
	bool required;
	bool loop; // false: plays once and holds the last frame
};
using ClipFiles = std::vector<ClipFile>;

// Monsters: <name>.md3 move, _att attack, _die die, optional _idle (e.g. a bat on the ceiling), _jump (a leap) and
// _climb (a climber on a ladder, its back to the camera), _run (a chase or a flight at full speed; the wolf's, plan
// animal-models).
inline const ClipFiles MONSTER_CLIPS = {
	{ModelState::Move, "", true, true},
	{ModelState::Attack, "_att", true, true},
	{ModelState::Die, "_die", true, false},
	{ModelState::Idle, "_idle", false, true},
	{ModelState::Jump, "_jump", false, false},
	{ModelState::Climb, "_climb", false, true},
	{ModelState::Run, "_run", false, true}
};
// Sand burrowers (the worm, Rerek; MonsterKind::sandBurrow): the MONSTER_CLIPS and an optional _rise, played once as
// it bursts up out of the sand and backwards as it dives (Monster::showBurrow, plan worm-boss).
inline const ClipFiles SAND_BURROWER_CLIPS = {
	{ModelState::Move, "", true, true},
	{ModelState::Attack, "_att", true, true},
	{ModelState::Die, "_die", true, false},
	{ModelState::Idle, "_idle", false, true},
	{ModelState::Rise, "_rise", false, false}
};
// Walkers with a ranged attack (the Anubis): the melee swing is the ranged clip too, played once; the shot leaves at
// its release (plan anubis-ranged-attack).
inline const ClipFiles RANGED_CLIPS = {
	{ModelState::Move, "", true, true},
	{ModelState::Attack, "_att", true, true},
	{ModelState::Die, "_die", true, false},
	{ModelState::Idle, "_idle", false, true},
	{ModelState::AttackRanged, "_att", true, false},
	{ModelState::Climb, "_climb", false, true}
};
// Walkers that throw (the baboon, Babi): the ranged clip is its own file, _att_ranged, played once
// (RangedRules::ownClip); a walk-jumper's leap (Babi's) _jump.
inline const ClipFiles THROWER_CLIPS = {
	{ModelState::Move, "", true, true},
	{ModelState::Attack, "_att", true, true},
	{ModelState::Die, "_die", true, false},
	{ModelState::Idle, "_idle", false, true},
	{ModelState::Jump, "_jump", false, false},
	{ModelState::AttackRanged, "_att_ranged", true, false},
	{ModelState::Climb, "_climb", false, true}
};
// Rollers (the giant scarab, Khepri; RollRules): the MONSTER_CLIPS and the roll, _att_ranged, played once.
inline const ClipFiles ROLLER_CLIPS = {
	{ModelState::Move, "", true, true},
	{ModelState::Attack, "_att", true, true},
	{ModelState::Die, "_die", true, false},
	{ModelState::Idle, "_idle", false, true},
	{ModelState::Jump, "_jump", false, false},
	{ModelState::AttackRanged, "_att_ranged", true, false}
};
// Ambushers (the mimic): the idle clip is the disguise and the reference, so the awake loop never has to show it.
inline const ClipFiles AMBUSH_CLIPS = {
	{ModelState::Idle, "_idle", true, true},
	{ModelState::Move, "", true, true},
	{ModelState::Attack, "_att", true, true},
	{ModelState::Die, "_die", true, false}
};
// Ambushers that hop after the player once woken (the cursed mimic): the hop is the move clip, a leap over a pit the
// optional _jump.
inline const ClipFiles AMBUSH_HOP_CLIPS = {
	{ModelState::Idle, "_idle", true, true},
	{ModelState::Move, "", true, true},
	{ModelState::Attack, "_att", true, true},
	{ModelState::Die, "_die", true, false},
	{ModelState::Jump, "_jump", false, false}
};
// Entombed (the mummy): walks like the MONSTER_CLIPS, lies in its coffin (_idle) until it climbs out (_rise, once).
inline const ClipFiles ENTOMBED_CLIPS = {
	{ModelState::Move, "", true, true},
	{ModelState::Attack, "_att", true, true},
	{ModelState::Die, "_die", true, false},
	{ModelState::Idle, "_idle", true, true},
	{ModelState::Rise, "_rise", true, false},
	{ModelState::Climb, "_climb", false, true}
};
// Entombed with a ranged attack (the mummy priest): the staff swing is the ranged clip too, as RANGED_CLIPS.
inline const ClipFiles ENTOMBED_RANGED_CLIPS = {
	{ModelState::Move, "", true, true},
	{ModelState::Attack, "_att", true, true},
	{ModelState::Die, "_die", true, false},
	{ModelState::Idle, "_idle", true, true},
	{ModelState::Rise, "_rise", true, false},
	{ModelState::AttackRanged, "_att", true, false},
	{ModelState::Climb, "_climb", false, true}
};
// Coiled (the cobra): lies coiled (_idle) until it rears up (_rise, once), then walks; spits venom (_att_ranged, once).
inline const ClipFiles COILED_CLIPS = {
	{ModelState::Move, "", true, true},
	{ModelState::Attack, "_att", true, true},
	{ModelState::Die, "_die", true, false},
	{ModelState::Idle, "_idle", true, true},
	{ModelState::Rise, "_rise", true, false},
	{ModelState::AttackRanged, "_att_ranged", true, false}
};
// Floating (the blue lotus): rooted in half water, floats as a flower (_idle) until it rears up (_rise, once), then
// sways (the move clip, the reference) and bites.
inline const ClipFiles FLOATING_CLIPS = {
	{ModelState::Move, "", true, true},
	{ModelState::Attack, "_att", true, true},
	{ModelState::Die, "_die", true, false},
	{ModelState::Idle, "_idle", true, true},
	{ModelState::Rise, "_rise", true, false}
};
// Rising (the bog's dead, plan bog-dead; tools/blender/models/bog_dead.py): the skinned <name>.glb; it lies in the mud
// or under water at the first frame of "rise" until the party comes near, then stands up by it (once, its frame set by
// Monster::risen).
inline const ClipFiles RISING_CLIPS = {
	{ModelState::Move, "", true, true},
	{ModelState::Attack, "_att", true, true},
	{ModelState::Die, "_die", true, false},
	{ModelState::Idle, "_idle", true, true},
	{ModelState::Rise, "_rise", true, false}
};
// Villagers walking a region (plan village-walkers; tools/blender/models/villager.py): the skinned <name>.glb (plan
// skeletal-models), its clip "base" the walk, the reference, "idle", standing, and the fight's "att" and "die" (a
// villager attacked turns monster; die once); a guard's "att_ranged", a shot with the bow (plan village-guards; once).
inline const ClipFiles VILLAGER_CLIPS = {
	{ModelState::Move, "", true, true},
	{ModelState::Idle, "_idle", true, true},
	{ModelState::Attack, "_att", true, true},
	{ModelState::Die, "_die", true, false},
	{ModelState::AttackRanged, "_att_ranged", false, false}
};
// Animals (plan village-animals; tools/blender/models/farm_animals.py, birds.py): the skinned <name>.glb, its clip
// "base" the walk, the reference, "idle" (grazing, pecking), "die" once, a bird's "fly" (flapping, aloft), and "run",
// the gallop it flees at (plan animal-models, tools/blender/models/animal_set.py). They never fight: no attack clip
// (the reference stands in).
inline const ClipFiles ANIMAL_CLIPS = {
	{ModelState::Move, "", true, true},
	{ModelState::Idle, "_idle", true, true},
	{ModelState::Die, "_die", true, false},
	{ModelState::Fly, "_fly", false, true},
	{ModelState::Run, "_run", false, true}
};
// The player: <name>.md3 idle (standing), _walk, _die, optional _jump, _climb and the crouch's _crouch (still),
// _crouch_walk and _crouch_down (standing to crouched), the drag's _drag (still), _drag_pull, _drag_push and _drag_down
// (standing to bent over). No attack clip (the weapon swings).
inline const ClipFiles PLAYER_CLIPS = {
	{ModelState::Idle, "", true, true},
	{ModelState::Move, "_walk", true, true},
	{ModelState::Die, "_die", true, false},
	{ModelState::Jump, "_jump", false, false},
	{ModelState::Climb, "_climb", false, true},
	{ModelState::Crouch, "_crouch", false, true},
	{ModelState::CrouchWalk, "_crouch_walk", false, true},
	{ModelState::CrouchDown, "_crouch_down", false, false},
	{ModelState::Drag, "_drag", false, true},
	{ModelState::DragPull, "_drag_pull", false, true},
	{ModelState::DragPush, "_drag_push", false, true},
	{ModelState::DragDown, "_drag_down", false, false}
};

// One clip of a model, as the sim sees it.
struct ClipInfo {
	bool present = false; // its file was loaded
	int frames = 0;
	bool loop = true;
};

// What the sim reads from a character's model files (no GL): the clips' frame counts and loop flags, and the frame 0
// extents the hitboxes and lifts are built from. Characters keep their own ModelState and ClipPlayback.
struct ModelInfo {
	static constexpr int CLIP_SPEED = 35; // AdvancePlayback's default speed of a character clip
	std::array<ClipInfo, MODEL_STATE_COUNT> clips{};
	ModelState reference = ModelState::Move; // first clip of the ClipFiles
	// Frame 0 extents in model units: a flyer hangs from the ceiling by the idle clip's top.
	float referenceTop = 1.f;
	float halfX = 0.5f, halfZ = 0.5f; // of the reference clip, round the centre (Centrify)
	float idleBottom = 0.f, idleTop = 1.f;

	// Half width of the hitbox: the larger of the two, the body length whichever way the model is turned.
	[[nodiscard]] float HalfWidth() const { return halfX > halfZ ? halfX : halfZ; }
	[[nodiscard]] const ClipInfo& Clip(ModelState state) const { return clips[static_cast<int>(state)]; }
	// The clip a state shows: its own, or the reference clip standing in.
	[[nodiscard]] ModelState Shown(ModelState state) const { return Clip(state).present ? state : reference; }
	// Random move / idle phase, so monsters spawned in the same tick don't march in step.
	[[nodiscard]] ClipPlayback SpawnPlayback(Rng& rng) const;
	// Enters state: a one-shot clip (die, jump) plays from the start.
	void Enter(ModelState& current, ModelState state, ClipPlayback& playback) const;
	void Advance(ModelState state, ClipPlayback& playback, float share = 1.f) const; // at this share of its speed
	// Advance with the rise clip run in riseMs (rounded up to FRAME_STEP_MS steps); riseMs 0: CLIP_SPEED. The walk
	// clip (Move) plays at walkSpeed (WalkSpeed).
	void Advance(ModelState state, ClipPlayback& playback, int riseMs, float walkSpeed = CLIP_SPEED) const;
	// AdvancePlayback's speed that plays the walk clip (Move) cyclesPerSecond times a second (plan walk-clip-stride).
	[[nodiscard]] float WalkSpeed(float cyclesPerSecond) const;
	// A one-shot clip (die, jump) has reached its last frame.
	[[nodiscard]] bool Finished(ModelState state, const ClipPlayback& playback) const;
	// Of a one-shot clip: 0 at its first frame, 1 at its last.
	[[nodiscard]] float Progress(ModelState state, const ClipPlayback& playback) const;
};

// The clips of media/models/<name><suffix>.md3 (name: "<category>/<name>"), every one normalized like the reference
// clip (Centrify), so the model doesn't jump between animations; or, when media/models/<name>.glb is there (plan
// skeletal-models), its animations named by SkinClipName(suffix), normalized by the reference clip's posed frame 0.
// Fills info; meshes (if given) gets the loaded clips for drawing. False: no reference clip.
struct ClipMeshes {
	std::array<Md3Mesh, MODEL_STATE_COUNT> md3; // by ModelState, of the MD3 files
	std::shared_ptr<SkinnedMesh> skinned; // of a .glb: every clip in one; null for MD3 files
	std::array<int, MODEL_STATE_COUNT> skinClip{}; // the skinned clip a ModelState plays (-1: none)
};
bool LoadClips(const char* name, const ClipFiles& files, ModelInfo& info, ClipMeshes* meshes = nullptr);

#endif
