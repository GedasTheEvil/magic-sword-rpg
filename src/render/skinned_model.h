#ifndef SKINNED_MODEL_H
#define SKINNED_MODEL_H
#include <array>
#include <cstddef>
#include <memory>
#include <vector>
#include "../model/model_info.h"
#include "../model/skinned_mesh.h"

struct Mat4;
namespace DefaultShader {
struct Style;
} // namespace DefaultShader

// A skinned model on the GPU (plan skeletal-models): a SkinnedMesh's bind pose, joints and weights in one vertex
// buffer, drawn in a clip's pose by its bone palette (gl/skin.h). One for all the clips of a model: AnimatedModel
// shows one of its clips (AdoptSkinned), every clip's AnimatedModel shares it.
class SkinnedModel {
  public:
	using Program = bool (*)(const DefaultShader::Style& style, const Mat4& projection, const Mat4& modelView);

	// Uploads mesh (normalized already, LoadClips); reference: the clip whose frame 0 sets the bounding sphere.
	SkinnedModel(std::shared_ptr<const SkinnedMesh> mesh, int reference);
	~SkinnedModel();
	SkinnedModel(const SkinnedModel&) = delete; // owns its buffers
	SkinnedModel& operator=(const SkinnedModel&) = delete;

	[[nodiscard]] const SkinnedMesh& Mesh() const { return *mesh_; }
	// Draws clip's pose f with program under gProj and gMv, the bound texture; a lit draw while the shadow maps
	// capture is kept as a caster instead.
	void Draw(int clip, const FrameBlend& f, const DefaultShader::Style& style, Program program) const;
	[[nodiscard]] size_t GpuBytes() const { return gpuBytes_; } // the vertex and index buffers

  private:
	std::shared_ptr<const SkinnedMesh> mesh_;
	unsigned vbo_ = 0, ibo_ = 0, vao_ = 0;
	size_t gpuBytes_ = 0;
	std::array<float, 4> bound_{}; // the reference clip's frame 0 bounding sphere, grown by POSE_REACH
	mutable std::vector<Mat4f> palette_; // Draw's, kept to spare the allocations
	mutable std::vector<float> flat_;
};

#endif
