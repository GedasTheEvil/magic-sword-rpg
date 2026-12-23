#ifndef SKINNED_MESH_H
#define SKINNED_MESH_H
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "md3_mesh.h"

// A skinned model (plan skeletal-models), without GL: a .glb (glTF 2.0 binary, tools/blender/gltf_export.py writes
// them) read into the mesh once in its bind pose with up to 4 joints and weights a vertex, the joint hierarchy, and
// every clip as its sampled poses, one a frame as an MD3 clip has its frames. The GPU skins the mesh with the bone
// palette of a pose (SkinnedModel in render); the sim reads the measures of a posed frame as an Md3Mesh's.

using Mat4f = std::array<float, 16>; // column-major, as GL's

// One joint's local transform in a pose: translation, rotation (a unit quaternion x, y, z, w), scale.
struct JointPose {
	std::array<float, 3> t{0.f, 0.f, 0.f};
	std::array<float, 4> r{0.f, 0.f, 0.f, 1.f};
	std::array<float, 3> s{1.f, 1.f, 1.f};
};

// A named animation: frames poses of every joint, frame f's joint j at poses[f * jointCount + j].
struct SkinClip {
	std::string name;
	int frames = 0;
	std::vector<JointPose> poses;
};

// The animation name of the clip in the file <name><suffix>.md3 would hold: the suffix without its '_' ("_att":
// "att"); the reference clip (suffix ""): "base".
[[nodiscard]] std::string SkinClipName(std::string_view suffix);

class SkinnedMesh {
  public:
	static constexpr int MAX_JOINTS = 64; // the bone palette's size in the shaders (render/gl/skin.h)
	static constexpr int WEIGHTS = 4; // joints a vertex

	int vertexCount = 0;
	std::vector<float> positions; // the bind pose, 3 floats a vertex
	std::vector<float> normals; // 3 floats a vertex
	std::vector<float> texCoords; // 2 floats a vertex, v up (as Md3Mesh's)
	std::vector<std::uint8_t> joints; // WEIGHTS joint indices a vertex
	std::vector<float> weights; // WEIGHTS a vertex, summing to 1
	std::vector<std::uint32_t> indices; // 3 per triangle
	// The joints, each after its parent: name, parent's index (-1: a root), the inverse bind matrix, and for a root the
	// fixed transform of the nodes above it (the armature's object).
	std::vector<std::string> jointNames;
	std::vector<int> parents;
	std::vector<Mat4f> inverseBind;
	std::vector<Mat4f> above;
	std::vector<JointPose> rest; // the joints' own transforms in the file, for a joint a clip does not move
	std::vector<SkinClip> clips;
	// A material of alphaMode MASK on a primitive (plan mpfb-brows-walkers: card hair): its alphaCutoff, the texture's
	// alpha at or below it cut out (DefaultShader::Kind::AlphaTest); -1: opaque, the alpha a metal mask as an MD3's.
	float alphaCutoff = -1.f;
	// Its material is named "fur" (plan animal-models): cards with the skin's normals, drawn as they are.
	bool furNormals = false;
	// Applied after the skinning: the model's scale and offset (Centrify / Normalize), as an Md3Mesh's vertices.
	ModelNormalization normalization;

	bool Load(const char fileName[]); // false (and logged): not a readable skinned .glb
	[[nodiscard]] int JointCount() const { return static_cast<int>(parents.size()); }
	[[nodiscard]] int TriangleCount() const { return static_cast<int>(indices.size() / 3); }
	[[nodiscard]] int ClipIndex(std::string_view name) const; // -1: none
	[[nodiscard]] int JointIndex(std::string_view name) const; // -1: none

	// The joints' model-space matrices of clip's pose at frame a blended toward frame b by t (translation and scale
	// lerped, rotation slerped), the normalization applied: what an attachment on a joint follows.
	void JointMatrices(int clip, int a, int b, float t, std::vector<Mat4f>& out) const;
	// The bone palette of that pose: each joint's matrix times its inverse bind matrix, jointCount matrices.
	void Palette(int clip, int a, int b, float t, std::vector<Mat4f>& out) const;
	// The skinned positions of clip's frame f (3 floats a vertex), as Md3Mesh's frames hold them.
	[[nodiscard]] std::vector<float> Posed(int clip, int f) const;

	// Clip's frame 0 to unit size, centred in x/z, base at y = 0 (Md3Mesh::Centrify); every clip shares it.
	ModelNormalization Centrify(int clip);
	void Normalize(const ModelNormalization& n) { normalization = n; }
	// Of clip's frame f, as Md3Mesh's.
	[[nodiscard]] std::pair<float, float> YRange(int clip, int f) const;
	[[nodiscard]] std::pair<float, float> HalfXZ(int clip, int f) const;
	[[nodiscard]] XZBox Footprint(int clip, int f) const;
};

// a times b, column-major.
[[nodiscard]] Mat4f MulMat4(const Mat4f& a, const Mat4f& b);
// The point p moved by m.
[[nodiscard]] std::array<float, 3> TransformPoint(const Mat4f& m, const std::array<float, 3>& p);

#endif
