#include "skinned_model.h"
#include "frame_timer.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <utility>
#include "lighting.h"
#include "shadow_maps.h"
#include "gl/default_shaders.h"
#include "gl/gl_context.h"
#include "gl/gl_includes.h"
#include "gl/matrix_stack.h"
#include "gl/skin.h"

namespace {
const void* bufferOffset(size_t bytes) { return std::bit_cast<const void*>(static_cast<std::uintptr_t>(bytes)); }

template <typename T> size_t bytesOf(const std::vector<T>& v) { return v.size() * sizeof(T); }
} // namespace

SkinnedModel::SkinnedModel(std::shared_ptr<const SkinnedMesh> mesh, int reference) : mesh_(std::move(mesh)) {
	const SkinnedMesh& m = *mesh_;
	// One buffer, an array after the other: positions (at 0, as a shadow caster reads them), normals, texture
	// coordinates, weights, joints.
	const size_t normals = bytesOf(m.positions);
	const size_t uvs = normals + bytesOf(m.normals);
	const size_t weights = uvs + bytesOf(m.texCoords);
	const size_t joints = weights + bytesOf(m.weights);
	const size_t total = joints + bytesOf(m.joints);
	glGenBuffers(1, &vbo_);
	glBindBuffer(GL_ARRAY_BUFFER, vbo_);
	glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(total), nullptr, GL_STATIC_DRAW);
	auto put = [](size_t at, const auto& v) {
		glBufferSubData(GL_ARRAY_BUFFER, static_cast<GLintptr>(at), static_cast<GLsizeiptr>(bytesOf(v)), v.data());
	};
	put(0, m.positions);
	put(normals, m.normals);
	put(uvs, m.texCoords);
	put(weights, m.weights);
	put(joints, m.joints);
	glGenBuffers(1, &ibo_);
	glGenVertexArrays(1, &vao_);
	glBindVertexArray(vao_);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_);
	glBufferData(
		GL_ELEMENT_ARRAY_BUFFER,
		static_cast<GLsizeiptr>(bytesOf(m.indices)),
		m.indices.data(),
		GL_STATIC_DRAW
	);
	glEnableVertexAttribArray(DefaultShader::POSITION);
	glEnableVertexAttribArray(DefaultShader::NORMAL);
	glEnableVertexAttribArray(DefaultShader::TEX_COORD);
	glEnableVertexAttribArray(Skin::WEIGHTS);
	glEnableVertexAttribArray(Skin::JOINTS);
	glVertexAttribPointer(DefaultShader::POSITION, 3, GL_FLOAT, GL_FALSE, 0, bufferOffset(0));
	glVertexAttribPointer(DefaultShader::NORMAL, 3, GL_FLOAT, GL_FALSE, 0, bufferOffset(normals));
	glVertexAttribPointer(DefaultShader::TEX_COORD, 2, GL_FLOAT, GL_FALSE, 0, bufferOffset(uvs));
	glVertexAttribPointer(Skin::WEIGHTS, 4, GL_FLOAT, GL_FALSE, 0, bufferOffset(weights));
	glVertexAttribPointer(Skin::JOINTS, 4, GL_UNSIGNED_BYTE, GL_FALSE, 0, bufferOffset(joints));
	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	gpuBytes_ = total + bytesOf(m.indices);

	const std::vector<float> v = m.Posed(reference, 0);
	if (v.size() >= 3) {
		std::array<float, 3> lo{v[0], v[1], v[2]}, hi = lo;
		for (size_t i = 0; i < v.size(); i += 3)
			for (size_t k = 0; k < 3; k++) {
				lo[k] = std::min(lo[k], v[i + k]);
				hi[k] = std::max(hi[k], v[i + k]);
			}
		constexpr float POSE_REACH = 1.3f; // as AnimatedModel's: an attack's or a death's poses reach past frame 0
		bound_ = {
			(lo[0] + hi[0]) / 2.f,
			(lo[1] + hi[1]) / 2.f,
			(lo[2] + hi[2]) / 2.f,
			POSE_REACH * std::hypot(hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2]) / 2.f
		};
	}
}

SkinnedModel::~SkinnedModel() {
	if (!glContextCurrent())
		return;
	glDeleteBuffers(1, &vbo_);
	glDeleteBuffers(1, &ibo_);
	glDeleteVertexArrays(1, &vao_);
}

void SkinnedModel::Draw(int clip, const FrameBlend& f, const DefaultShader::Style& style, Program program) const {
	mesh_->Palette(clip, f.a, f.b, f.t, palette_);
	flat_.clear();
	for (const Mat4f& m : palette_)
		flat_.insert(flat_.end(), m.begin(), m.end());
	const int joints = mesh_->JointCount();
	const auto indices = static_cast<int>(mesh_->indices.size());
	if (program == &Lighting::use && ShadowMaps::capturing()) { // a shadow caster: kept, not drawn
		ShadowMaps::Caster c;
		c.vao = vao_;
		c.vbo = vbo_;
		c.indices = indices;
		c.modelView = gMv.top();
		c.centre[0] = bound_[0];
		c.centre[1] = bound_[1];
		c.centre[2] = bound_[2];
		c.radius = bound_[3];
		ShadowMaps::capture(c, flat_.data(), joints);
		return;
	}
	Skin::set(flat_.data(), joints);
	if (program(style, gProj.top(), gMv.top())) {
		glBindVertexArray(vao_);
		glVertexAttrib4f(DefaultShader::COLOUR, 1.f, 1.f, 1.f, 1.f); // no colour array: the tint is the colour
		glDrawElements(GL_TRIANGLES, indices, GL_UNSIGNED_INT, nullptr);
		FrameTimer::drew(indices);
		glBindVertexArray(0);
	}
	Skin::set(nullptr, 0);
}
