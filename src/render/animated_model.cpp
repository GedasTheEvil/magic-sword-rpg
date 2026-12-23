#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string_view>
#include <utility>
#include <vector>
#include "animated_model.h"
#include "frame_timer.h"
#include "lighting.h"
#include "shadow_maps.h"
#include "textures.h"
#include "gl/gl_context.h"
#include "gl/gl_includes.h"
#include "gl/matrix_stack.h"
#include "../core/logger.h"
#include "../core/timer.h"

using namespace std;

namespace {
// GL takes an offset into the bound buffer as a pointer.
const void* bufferOffset(size_t bytes) { return std::bit_cast<const void*>(static_cast<std::uintptr_t>(bytes)); }

int gAnimationRate = AnimatedModel::DEFAULT_ANIMATION_RATE;
} // namespace

AnimatedModel::AnimatedModel() {
	speed = 1;
	compiled = false;
	texture = 0;
	loop = true;
	playback.stepStart = GameClock::now();
}
AnimatedModel::~AnimatedModel() {
	if (glContextCurrent() && compiled) {
		glDeleteBuffers(1, &vbo);
		glDeleteBuffers(1, &ibo);
		glDeleteBuffers(1, &detailVbo); // 0: ignored
		glDeleteVertexArrays(1, &vao);
	}
}
int AnimatedModel::Load(const char fileName[]) {
	if (!std::string_view(fileName).ends_with(".glb"))
		return mesh.Load(fileName) ? 1 : 0;
	auto loaded = std::make_shared<SkinnedMesh>();
	if (!loaded->Load(fileName) || loaded->clips.empty())
		return 0;
	skinClip = std::max(loaded->ClipIndex("base"), 0);
	skinLoaded = std::move(loaded);
	return 1;
}
ModelNormalization AnimatedModel::Centrify() {
	if (skinLoaded)
		return skinLoaded->Centrify(skinClip);
	return mesh.Centrify();
}
void AnimatedModel::Normalize(const ModelNormalization& n) {
	if (skinLoaded)
		skinLoaded->Normalize(n);
	else
		mesh.Normalize(n);
}
const SkinnedMesh* AnimatedModel::Skin() const {
	if (skinned)
		return &skinned->Mesh();
	return skinLoaded.get();
}
void AnimatedModel::Show() const { Show(playback); }
void AnimatedModel::Show(const AnimPlayback& p) const { Show(p, texture); }
void AnimatedModel::Show(const AnimPlayback& p, int textureId) const {
	DefaultShader::Style style;
	const BatchVertex& current = Lighting::batch().currentValues(); // the world's current colour, as glColor was
	style.tint[0] = current.r;
	style.tint[1] = current.g;
	style.tint[2] = current.b;
	style.tint[3] = current.a;
	const SkinnedMesh* skin = Skin();
	Lighting::setMetalMask(skin == nullptr || skin->alphaCutoff < 0.f); // a cutout's alpha is not a metal mask
	Lighting::setFurNormals(skin != nullptr && skin->furNormals);
	draw(p, textureId, style, Lighting::use);
	Lighting::setMetalMask(false);
	Lighting::setFurNormals(false);
}
void AnimatedModel::Show(const AnimPlayback& p, int textureId, const DefaultShader::Style& style) const {
	draw(p, textureId, style, DefaultShader::use);
}
void AnimatedModel::draw(
	const AnimPlayback& p,
	int textureId,
	const DefaultShader::Style& style,
	Program program
) const {
	glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(textureId));
	if (skinned) {
		const float cutoff = skinned->Mesh().alphaCutoff;
		DefaultShader::Style cut = style;
		if (cutoff >= 0.f && style.kind == DefaultShader::Kind::Texture) { // card hair (plan mpfb-brows-walkers)
			cut.kind = DefaultShader::Kind::AlphaTest;
			cut.alphaRef = cutoff * style.tint[3]; // a see-through one keeps its strands (plan bog-dead)
		}
		skinned->Draw(skinClip, BlendOf(p, FrameCount(), loop, GameClock::now(), gAnimationRate), cut, program);
		return;
	}
	if (!compiled)
		return; // every model is compiled after its load
	const FrameBlend f = BlendOf(p, mesh.frameCount, loop, GameClock::now(), gAnimationRate);
	const auto vertices = static_cast<size_t>(mesh.vertexCount);
	const size_t frameBytes = 6 * sizeof(float) * vertices;
	// Key frame k's positions and normals in the buffer: after the texture coordinates, per frame its positions then
	// its normals.
	auto positions = [&](int frame) { return 2 * sizeof(float) * vertices + static_cast<size_t>(frame) * frameBytes; };
	// The blend toward the next key frame is the world shader's (the default programs draw key frame a).
	if (program == &Lighting::use && ShadowMaps::capturing()) { // a shadow caster (plan model-shadows): kept, not drawn
		ShadowMaps::Caster c;
		c.vao = vao;
		c.vbo = vbo;
		c.positionsA = positions(f.a);
		c.positionsB = positions(f.b);
		c.blend = f.t > 0.f && f.b != f.a ? f.t : 0.f;
		c.indices = static_cast<int>(mesh.indices.size());
		c.modelView = gMv.top();
		c.centre[0] = bound[0];
		c.centre[1] = bound[1];
		c.centre[2] = bound[2];
		c.radius = bound[3];
		ShadowMaps::capture(c);
		return;
	}
	const bool blend = f.t > 0.f && f.b != f.a && Lighting::setBlend(f.t);
	if (program(style, gProj.top(), gMv.top())) {
		glBindVertexArray(vao);
		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		const size_t a = positions(f.a);
		glVertexAttribPointer(DefaultShader::POSITION, 3, GL_FLOAT, GL_FALSE, 0, bufferOffset(a));
		glVertexAttribPointer(DefaultShader::NORMAL, 3, GL_FLOAT, GL_FALSE, 0, bufferOffset(a + frameBytes / 2));
		if (blend) {
			const size_t b = positions(f.b);
			glEnableVertexAttribArray(Lighting::NEXT_POSITION_ATTRIB);
			glEnableVertexAttribArray(Lighting::NEXT_NORMAL_ATTRIB);
			glVertexAttribPointer(Lighting::NEXT_POSITION_ATTRIB, 3, GL_FLOAT, GL_FALSE, 0, bufferOffset(b));
			glVertexAttribPointer(
				Lighting::NEXT_NORMAL_ATTRIB,
				3,
				GL_FLOAT,
				GL_FALSE,
				0,
				bufferOffset(b + frameBytes / 2)
			);
		} else {
			glDisableVertexAttribArray(Lighting::NEXT_POSITION_ATTRIB);
			glDisableVertexAttribArray(Lighting::NEXT_NORMAL_ATTRIB);
		}
		glVertexAttrib4f(DefaultShader::COLOUR, 1.f, 1.f, 1.f, 1.f); // no colour array: the tint is the colour
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(mesh.indices.size()), GL_UNSIGNED_INT, nullptr);
		FrameTimer::drew(static_cast<int>(mesh.indices.size()));
		glBindVertexArray(0);
	}
	if (blend)
		Lighting::setBlend(0.f);
}
void AnimatedModel::SetAnimationRate(int perSecond) { gAnimationRate = perSecond; }
void AnimatedModel::Advance() { Advance(playback); }
void AnimatedModel::Advance(AnimPlayback& p) const { AdvancePlayback(p, FrameCount(), loop, speed); }
void AnimatedModel::setSpeed(int nSpeed) {
	if (nSpeed < 1)
		speed = 1;
	else
		speed = nSpeed;
}
void AnimatedModel::Compile(bool keepFrames) {
	if (skinLoaded && !skinned)
		skinned = std::make_shared<SkinnedModel>(skinLoaded, skinClip);
	if (compiled || skinned)
		return; // avoid too many compilations; a skinned model's buffers are its SkinnedModel's

	// One buffer: the texture coordinates (shared by the frames), then per frame its positions and its normals.
	std::vector<float> data;
	data.reserve(mesh.texCoords.size() + mesh.frames.size() * 6 * static_cast<size_t>(mesh.vertexCount));
	data.insert(data.end(), mesh.texCoords.begin(), mesh.texCoords.end());
	for (const VF& f : mesh.frames) {
		data.insert(data.end(), f.v.begin(), f.v.end());
		data.insert(data.end(), f.n.begin(), f.n.end());
	}
	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(data.size() * sizeof(float)), data.data(), GL_STATIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glGenBuffers(1, &ibo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
	glBufferData(
		GL_ELEMENT_ARRAY_BUFFER,
		static_cast<GLsizeiptr>(mesh.indices.size() * sizeof(GLuint)),
		mesh.indices.data(),
		GL_STATIC_DRAW
	);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	// The vertex array: the indices and the texture coordinates for good, the frames' arrays set per draw (Show).
	glGenVertexArrays(1, &vao);
	glBindVertexArray(vao);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glEnableVertexAttribArray(DefaultShader::POSITION);
	glEnableVertexAttribArray(DefaultShader::NORMAL);
	glEnableVertexAttribArray(DefaultShader::TEX_COORD);
	glVertexAttribPointer(DefaultShader::TEX_COORD, 2, GL_FLOAT, GL_FALSE, 0, bufferOffset(0));
	if (!detail.empty()) {
		glGenBuffers(1, &detailVbo);
		glBindBuffer(GL_ARRAY_BUFFER, detailVbo);
		glBufferData(
			GL_ARRAY_BUFFER,
			static_cast<GLsizeiptr>(detail.size() * sizeof(float)),
			detail.data(),
			GL_STATIC_DRAW
		);
		constexpr GLsizei STRIDE = DetailMap::FLOATS * sizeof(float);
		glEnableVertexAttribArray(Lighting::DETAIL_ATTRIB);
		glEnableVertexAttribArray(Lighting::DETAIL_ALONG_ATTRIB);
		glVertexAttribPointer(Lighting::DETAIL_ATTRIB, 3, GL_FLOAT, GL_FALSE, STRIDE, bufferOffset(0));
		glVertexAttribPointer(
			Lighting::DETAIL_ALONG_ATTRIB,
			4,
			GL_FLOAT,
			GL_FALSE,
			STRIDE,
			bufferOffset(3 * sizeof(float))
		);
		glEnableVertexAttribArray(Lighting::DETAIL_REACH_ATTRIB);
		glVertexAttribPointer(
			Lighting::DETAIL_REACH_ATTRIB,
			4,
			GL_FLOAT,
			GL_FALSE,
			STRIDE,
			bufferOffset(7 * sizeof(float))
		);
		detail = {};
	}
	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	compiled = true;
	if (mesh.vertexCount > 0) { // the bounding sphere, before the frames go
		const std::vector<float>& v = mesh.frames[0].v;
		std::array<float, 3> lo{v[0], v[1], v[2]}, hi = lo;
		for (size_t i = 0; i < v.size(); i += 3)
			for (size_t k = 0; k < 3; k++) {
				lo[k] = std::min(lo[k], v[i + k]);
				hi[k] = std::max(hi[k], v[i + k]);
			}
		constexpr float POSE_REACH = 1.3f; // an attack's or a death's frames reach past frame 0
		bound = {
			(lo[0] + hi[0]) / 2.f,
			(lo[1] + hi[1]) / 2.f,
			(lo[2] + hi[2]) / 2.f,
			POSE_REACH * std::hypot(hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2]) / 2.f
		};
	}
	// The buffer holds its own copy. Frame 0 stays for the measures (YRange, HalfXZ, Vertex).
	if (!keepFrames) {
		mesh.frames.resize(1);
		mesh.frames.shrink_to_fit();
	}
}
bool AnimatedModel::SetDetail(const DetailMap& map) {
	if (compiled || skinLoaded)
		return false;
	detail = splitForDetail(mesh, map);
	return !detail.empty();
}
void AnimatedModel::BindTexture(int t) { texture = t; }
void AnimatedModel::Reset() { playback.frame = 0.0; }
void AnimatedModel::AdoptSkinned(std::shared_ptr<const SkinnedModel> model, int clip) {
	skinned = std::move(model);
	skinClip = clip;
}
int AnimatedModel::FrameCount() const {
	const SkinnedMesh* m = Skin();
	if (m == nullptr)
		return mesh.frameCount;
	return skinClip >= 0 && skinClip < static_cast<int>(m->clips.size())
			   ? m->clips[static_cast<size_t>(skinClip)].frames
			   : 1;
}
std::pair<float, float> AnimatedModel::YRange(int f) const {
	const SkinnedMesh* m = Skin();
	return m != nullptr ? m->YRange(skinClip, f) : mesh.YRange(f);
}
std::pair<float, float> AnimatedModel::HalfXZ(int f) const {
	const SkinnedMesh* m = Skin();
	return m != nullptr ? m->HalfXZ(skinClip, f) : mesh.HalfXZ(f);
}
XZBox AnimatedModel::Footprint(int f) const {
	const SkinnedMesh* m = Skin();
	return m != nullptr ? m->Footprint(skinClip, f) : mesh.Footprint(f);
}
int AnimatedModel::VertexCount() const {
	const SkinnedMesh* m = Skin();
	return m != nullptr ? m->vertexCount : mesh.vertexCount;
}
int AnimatedModel::TriangleCount() const {
	const SkinnedMesh* m = Skin();
	return m != nullptr ? m->TriangleCount() : mesh.TriangleCount();
}
std::array<float, 3> AnimatedModel::Vertex(int f, int i) const {
	const SkinnedMesh* m = Skin();
	if (m == nullptr)
		return mesh.Vertex(f, i);
	const std::vector<float> v = m->Posed(skinClip, f);
	const auto at = 3 * static_cast<size_t>(i);
	return {v[at], v[at + 1], v[at + 2]};
}
void MakeClipModels(const ModelInfo& info, ClipMeshes&& meshes, ClipModels& clips) {
	std::shared_ptr<const SkinnedModel> skinned;
	if (meshes.skinned)
		skinned = std::make_shared<SkinnedModel>(meshes.skinned, meshes.skinClip[static_cast<size_t>(info.reference)]);
	for (size_t s = 0; s < clips.size(); s++) {
		clips[s].reset();
		if (!info.clips[s].present)
			continue;
		auto clip = std::make_unique<AnimatedModel>();
		if (skinned)
			clip->AdoptSkinned(skinned, meshes.skinClip[s]);
		else
			clip->Adopt(std::move(meshes.md3[s]));
		clip->setSpeed(ModelInfo::CLIP_SPEED);
		clip->loop = info.clips[s].loop;
		clip->Compile();
		clips[s] = std::move(clip);
	}
}
