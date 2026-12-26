#ifndef ANIMATED_MODEL_H
#define ANIMATED_MODEL_H
#include <array>
#include <memory>
#include <utility>
#include <vector>
#include "../core/timer.h"
#include "../model/detail_map.h"
#include "../model/md3_mesh.h"
#include "../model/model_info.h"
#include "skinned_model.h"

struct Mat4;
namespace DefaultShader {
struct Style;
} // namespace DefaultShader

class AnimatedModel {
  protected:
	AnimPlayback playback; // of Show() / Advance() without an argument
	float speed; // AdvancePlayback's
	int texture;
	bool compiled;
	Md3Mesh mesh;
	unsigned vbo = 0; // the frames' vertices, after Compile
	unsigned ibo = 0; // the triangles' indices
	unsigned detailVbo = 0; // SetDetail's attributes
	std::vector<float> detail; // until Compile
	unsigned vao = 0; // the vertex array over them (plan gl-core-world)
	// Frame 0's bounding sphere (Compile), grown for the poses that reach past it: a shadow map's culling.
	std::array<float, 4> bound{0.f, 0.f, 0.f, 0.f};
	// A clip of a skinned model instead of the MD3 mesh (plan skeletal-models): loaded (Load of a .glb) and on the
	// GPU after Compile, or adopted (AdoptSkinned).
	std::shared_ptr<SkinnedMesh> skinLoaded;
	std::shared_ptr<const SkinnedModel> skinned;
	int skinClip = -1;
	// Binds the program (a Batch::Program) and draws the key frames of p from the vertex array.
	using Program = bool (*)(const DefaultShader::Style& style, const Mat4& projection, const Mat4& modelView);
	void draw(const AnimPlayback& p, int textureId, const DefaultShader::Style& style, Program program) const;

  public:
	bool loop;
	AnimatedModel();
	~AnimatedModel();
	AnimatedModel(const AnimatedModel&) = delete; // owns its buffers
	AnimatedModel& operator=(const AnimatedModel&) = delete;
	// MD3 (see tools/blender/md3.py), or a skinned .glb (plan skeletal-models) showing its clip "base" (else its
	// first).
	int Load(const char filename[]);
	void Show() const;
	void Show(const AnimPlayback& p) const; // a shared model: the caller keeps the playback
	// With another texture on the same UVs. In the world batch's current colour (Lighting::batch, as glColor was),
	// lit by Lighting (outside Lighting::begin..end: texture times colour), under gProj and gMv.
	void Show(const AnimPlayback& p, int textureId) const;
	// Drawn with a default program instead (plan gl-core-world): the journal's photo (Lit) and sketch (Colour). Key
	// frame a only, no metal shine.
	void Show(const AnimPlayback& p, int textureId, const DefaultShader::Style& style) const;
	// Options > Display > Animation rate: the poses a second Show blends between the key frames (BlendOf); 0: the
	// key frames only.
	static constexpr int DEFAULT_ANIMATION_RATE = 60;
	static void SetAnimationRate(int perSecond);
	void Advance();
	void Advance(AnimPlayback& p) const;
	void setSpeed(float nSpeed);
	void BindTexture(int t);
	// Draws from a vertex buffer from now on and frees frames 1.. of the vertex data, unless keepFrames (Vertex of
	// any frame).
	void Compile(bool keepFrames = false);
	// After Compile: the bounding sphere, its middle x, y, z and its radius, in the model's frame.
	[[nodiscard]] const std::array<float, 4>& Bound() const { return bound; }
	// A mesh already loaded (loadClips): its frames are taken over.
	void Adopt(Md3Mesh&& loaded) { mesh = std::move(loaded); }
	// A building's detail (plan building-detail-textures), before Compile: its vertices split and their attributes for
	// Lighting::setDetail. False: not this mesh's map.
	bool SetDetail(const DetailMap& map);
	// Shows clip of a skinned model (plan skeletal-models) from now on, the measures below of its posed frames.
	void AdoptSkinned(std::shared_ptr<const SkinnedModel> model, int clip);
	// The skinned mesh (null: an MD3 model) and the clip shown of it.
	[[nodiscard]] const SkinnedMesh* Skin() const;
	[[nodiscard]] int SkinClip() const { return skinClip; }
	void ShowSkinClip(int clip) { skinClip = clip; }
	// Frame 0 to unit size, centred in x/z, base at y = 0 (a .glb: its shown clip's frame 0, before Compile).
	ModelNormalization Centrify();
	void Normalize(const ModelNormalization& n);
	// Lowest and highest y of frame f.
	[[nodiscard]] std::pair<float, float> YRange(int f) const;
	// Farthest |x| and |z| of frame f from the origin.
	[[nodiscard]] std::pair<float, float> HalfXZ(int f) const;
	[[nodiscard]] XZBox Footprint(int f) const; // lowest and highest x and z of frame f
	[[nodiscard]] int VertexCount() const;
	[[nodiscard]] int TriangleCount() const;
	// Vertex i of frame f (see Compile).
	[[nodiscard]] std::array<float, 3> Vertex(int f, int i) const;
	void Reset();
	[[nodiscard]] int FrameCount() const;
};

// One AnimatedModel per clip LoadClips loaded (null where info has none), compiled, playing at CLIP_SPEED: the MD3
// meshes taken over, or a skinned model's clips sharing one SkinnedModel (plan skeletal-models).
using ClipModels = std::array<std::unique_ptr<AnimatedModel>, MODEL_STATE_COUNT>;
void MakeClipModels(const ModelInfo& info, ClipMeshes&& meshes, ClipModels& clips);

#endif
