#ifndef ANIMATED_MODEL_H
#define ANIMATED_MODEL_H
#include <array>
#include <memory>
#include <utility>
#include <vector>
#include "../core/timer.h"
#include "../model/md3_mesh.h"
#include "../model/model_info.h"

struct Mat4;
namespace DefaultShader {
struct Style;
} // namespace DefaultShader

class AnimatedModel {
  protected:
	AnimPlayback playback; // of Show() / Advance() without an argument
	int speed;
	int texture;
	bool compiled;
	Md3Mesh mesh;
	unsigned vbo = 0; // the frames' vertices, after Compile
	unsigned ibo = 0; // the triangles' indices
	unsigned vao = 0; // the vertex array over them (plan gl-core-world)
	// Frame 0's bounding sphere (Compile), grown for the poses that reach past it: a shadow map's culling.
	std::array<float, 4> bound{0.f, 0.f, 0.f, 0.f};
	// Binds the program (a Batch::Program) and draws the key frames of p from the vertex array.
	using Program = bool (*)(const DefaultShader::Style& style, const Mat4& projection, const Mat4& modelView);
	void draw(const AnimPlayback& p, int textureId, const DefaultShader::Style& style, Program program) const;

  public:
	bool loop;
	AnimatedModel();
	~AnimatedModel();
	AnimatedModel(const AnimatedModel&) = delete; // owns its buffers
	AnimatedModel& operator=(const AnimatedModel&) = delete;
	int Load(const char filename[]); // MD3 (see tools/blender/md3.py)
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
	void setSpeed(int nSpeed);
	void BindTexture(int t);
	// Draws from a vertex buffer from now on and frees frames 1.. of the vertex data, unless keepFrames (Vertex of
	// any frame).
	void Compile(bool keepFrames = false);
	// A mesh already loaded (loadClips): its frames are taken over.
	void Adopt(Md3Mesh&& loaded) { mesh = std::move(loaded); }
	ModelNormalization Centrify() { return mesh.Centrify(); } // frame 0 to unit size, centred in x/z, base at y = 0
	void Normalize(const ModelNormalization& n) { mesh.Normalize(n); }
	// Lowest and highest y of frame f.
	[[nodiscard]] std::pair<float, float> YRange(int f) const { return mesh.YRange(f); }
	// Farthest |x| and |z| of frame f from the origin.
	[[nodiscard]] std::pair<float, float> HalfXZ(int f) const { return mesh.HalfXZ(f); }
	[[nodiscard]] XZBox Footprint(int f) const { return mesh.Footprint(f); } // lowest and highest x and z of frame f
	[[nodiscard]] int VertexCount() const { return mesh.vertexCount; }
	[[nodiscard]] int TriangleCount() const { return mesh.TriangleCount(); }
	// Vertex i of frame f (see Compile).
	[[nodiscard]] std::array<float, 3> Vertex(int f, int i) const { return mesh.Vertex(f, i); }
	void Reset();
	[[nodiscard]] int FrameCount() const { return mesh.frameCount; }
};

#endif
