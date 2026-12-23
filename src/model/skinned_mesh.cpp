#include "skinned_mesh.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <memory>
#include "../core/logger.h"
#include "../../external/cgltf/cgltf.h"

namespace {
constexpr Mat4f IDENTITY = {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f};

struct DataDeleter {
	void operator()(cgltf_data* data) const { cgltf_free(data); }
};
using Data = std::unique_ptr<cgltf_data, DataDeleter>;

// T * R * S of a pose, column-major.
Mat4f matrixOf(const JointPose& p) {
	const auto [x, y, z, w] = p.r;
	const float xx = x * x, yy = y * y, zz = z * z, xy = x * y, xz = x * z, yz = y * z, wx = w * x, wy = w * y,
				wz = w * z;
	return {
		(1.f - 2.f * (yy + zz)) * p.s[0],
		2.f * (xy + wz) * p.s[0],
		2.f * (xz - wy) * p.s[0],
		0.f,
		2.f * (xy - wz) * p.s[1],
		(1.f - 2.f * (xx + zz)) * p.s[1],
		2.f * (yz + wx) * p.s[1],
		0.f,
		2.f * (xz + wy) * p.s[2],
		2.f * (yz - wx) * p.s[2],
		(1.f - 2.f * (xx + yy)) * p.s[2],
		0.f,
		p.t[0],
		p.t[1],
		p.t[2],
		1.f
	};
}

std::array<float, 3> lerp3(const std::array<float, 3>& a, const std::array<float, 3>& b, float t) {
	return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t};
}

// The shortest arc from a to b, at t.
std::array<float, 4> slerp(const std::array<float, 4>& a, std::array<float, 4> b, float t) {
	float dot = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
	if (dot < 0.f) {
		dot = -dot;
		for (float& c : b)
			c = -c;
	}
	float ka = 1.f - t, kb = t;
	if (dot < 0.9995f) {
		const float angle = std::acos(dot);
		const float sine = std::sin(angle);
		ka = std::sin((1.f - t) * angle) / sine;
		kb = std::sin(t * angle) / sine;
	}
	std::array<float, 4> q{};
	float length = 0.f;
	for (size_t i = 0; i < 4; i++) {
		q[i] = ka * a[i] + kb * b[i];
		length += q[i] * q[i];
	}
	length = std::sqrt(length);
	for (float& c : q)
		c /= length > 0.f ? length : 1.f;
	return q;
}

Mat4f normalizationMatrix(const ModelNormalization& n) {
	return {n.scale, 0.f, 0.f, 0.f, 0.f, n.scale, 0.f, 0.f, 0.f, 0.f, n.scale, 0.f, n.x, n.y, n.z, 1.f};
}

// The output of a sampler at time `at`: count floats, interpolated between its keys (a cubic spline's values only).
void sample(const cgltf_animation_sampler& s, float at, float* out, size_t count) {
	const cgltf_accessor* in = s.input;
	const size_t keys = in->count;
	const size_t stride = s.interpolation == cgltf_interpolation_type_cubic_spline ? 3 : 1;
	const size_t middle = stride == 3 ? 1 : 0;
	auto value = [&](size_t key, float* v) { cgltf_accessor_read_float(s.output, key * stride + middle, v, count); };
	auto time = [&](size_t key) {
		float t = 0.f;
		cgltf_accessor_read_float(in, key, &t, 1);
		return t;
	};
	size_t next = 0;
	while (next < keys && time(next) <= at)
		next++;
	if (next == 0 || next == keys) {
		value(next == 0 ? 0 : keys - 1, out);
		return;
	}
	const size_t prev = next - 1;
	const float t0 = time(prev), t1 = time(next);
	const float k = s.interpolation == cgltf_interpolation_type_step || t1 <= t0
						? 0.f
						: std::clamp((at - t0) / (t1 - t0), 0.f, 1.f);
	std::array<float, 4> a{}, b{};
	value(prev, a.data());
	value(next, b.data());
	if (count == 4) {
		const auto q = slerp(a, b, k);
		std::copy(q.begin(), q.end(), out);
		return;
	}
	for (size_t i = 0; i < count; i++)
		out[i] = a[i] + (b[i] - a[i]) * k;
}

JointPose restOf(const cgltf_node& node) {
	JointPose p;
	if (node.has_translation)
		std::copy(node.translation, node.translation + 3, p.t.begin());
	if (node.has_rotation)
		std::copy(node.rotation, node.rotation + 4, p.r.begin());
	if (node.has_scale)
		std::copy(node.scale, node.scale + 3, p.s.begin());
	return p;
}
} // namespace

std::string SkinClipName(std::string_view suffix) {
	if (suffix.empty())
		return "base";
	return std::string(suffix.front() == '_' ? suffix.substr(1) : suffix);
}

Mat4f MulMat4(const Mat4f& a, const Mat4f& b) {
	Mat4f m{};
	for (size_t c = 0; c < 4; c++)
		for (size_t r = 0; r < 4; r++) {
			float sum = 0.f;
			for (size_t k = 0; k < 4; k++)
				sum += a[k * 4 + r] * b[c * 4 + k];
			m[c * 4 + r] = sum;
		}
	return m;
}

std::array<float, 3> TransformPoint(const Mat4f& m, const std::array<float, 3>& p) {
	return {
		m[0] * p[0] + m[4] * p[1] + m[8] * p[2] + m[12],
		m[1] * p[0] + m[5] * p[1] + m[9] * p[2] + m[13],
		m[2] * p[0] + m[6] * p[1] + m[10] * p[2] + m[14]
	};
}

bool SkinnedMesh::Load(const char fileName[]) {
	*this = SkinnedMesh{};
	auto fail = [&](const char* why) {
		LOG_ERRORF("entities", "Skinned model %s: %s", fileName, why);
		return false;
	};
	cgltf_options options{};
	cgltf_data* raw = nullptr;
	if (cgltf_parse_file(&options, fileName, &raw) != cgltf_result_success)
		return fail("not a glTF file");
	const Data data(raw);
	if (cgltf_load_buffers(&options, raw, fileName) != cgltf_result_success)
		return fail("its buffers do not load");
	const cgltf_node* holder = nullptr;
	for (size_t i = 0; i < raw->nodes_count && holder == nullptr; i++)
		if (raw->nodes[i].mesh != nullptr && raw->nodes[i].skin != nullptr)
			holder = &raw->nodes[i];
	if (holder == nullptr)
		return fail("no skinned mesh");
	const cgltf_skin& skin = *holder->skin;
	if (skin.joints_count == 0 || skin.joints_count > MAX_JOINTS)
		return fail("no joints, or more than MAX_JOINTS");

	// The joints in an order with every parent before its children: by depth among the joints.
	std::map<const cgltf_node*, size_t> fileIndex; // in the skin
	for (size_t j = 0; j < skin.joints_count; j++)
		fileIndex[skin.joints[j]] = j;
	auto depth = [&](const cgltf_node* n) {
		int d = 0;
		for (const cgltf_node* p = n->parent; p != nullptr; p = p->parent)
			d += fileIndex.contains(p) ? 1 : 0;
		return d;
	};
	std::vector<size_t> order(skin.joints_count);
	for (size_t j = 0; j < order.size(); j++)
		order[j] = j;
	std::ranges::stable_sort(order, [&](size_t a, size_t b) { return depth(skin.joints[a]) < depth(skin.joints[b]); });
	std::vector<std::uint8_t> remap(skin.joints_count);
	std::map<const cgltf_node*, int> ownIndex;
	for (size_t k = 0; k < order.size(); k++) {
		remap[order[k]] = static_cast<std::uint8_t>(k);
		ownIndex[skin.joints[order[k]]] = static_cast<int>(k);
	}
	for (size_t k = 0; k < order.size(); k++) {
		const cgltf_node* node = skin.joints[order[k]];
		jointNames.emplace_back(node->name != nullptr ? node->name : "");
		const auto parent = node->parent != nullptr ? ownIndex.find(node->parent) : ownIndex.end();
		parents.push_back(parent != ownIndex.end() ? parent->second : -1);
		Mat4f up = IDENTITY;
		if (parent == ownIndex.end() && node->parent != nullptr)
			cgltf_node_transform_world(node->parent, up.data());
		above.push_back(up);
		Mat4f inverse = IDENTITY;
		if (skin.inverse_bind_matrices != nullptr)
			cgltf_accessor_read_float(skin.inverse_bind_matrices, order[k], inverse.data(), 16);
		inverseBind.push_back(inverse);
		if (node->has_matrix)
			return fail("a joint with a matrix, not translation, rotation and scale");
		rest.push_back(restOf(*node));
	}

	// The mesh: every triangle primitive, one after the other.
	for (size_t pi = 0; pi < holder->mesh->primitives_count; pi++) {
		const cgltf_primitive& prim = holder->mesh->primitives[pi];
		if (prim.type != cgltf_primitive_type_triangles)
			continue;
		const cgltf_accessor *pos = nullptr, *nrm = nullptr, *uv = nullptr, *jnt = nullptr, *wgt = nullptr;
		for (size_t a = 0; a < prim.attributes_count; a++) {
			const cgltf_attribute& attr = prim.attributes[a];
			if (attr.type == cgltf_attribute_type_position)
				pos = attr.data;
			else if (attr.type == cgltf_attribute_type_normal)
				nrm = attr.data;
			else if (attr.type == cgltf_attribute_type_texcoord && attr.index == 0)
				uv = attr.data;
			else if (attr.type == cgltf_attribute_type_joints && attr.index == 0)
				jnt = attr.data;
			else if (attr.type == cgltf_attribute_type_weights && attr.index == 0)
				wgt = attr.data;
		}
		if (pos == nullptr || nrm == nullptr || jnt == nullptr || wgt == nullptr)
			return fail("a primitive without positions, normals, joints or weights");
		if (prim.material != nullptr && prim.material->alpha_mode == cgltf_alpha_mode_mask) {
			alphaCutoff = prim.material->alpha_cutoff;
			furNormals = prim.material->name != nullptr && std::string_view(prim.material->name) == "fur";
		}
		const auto first = static_cast<std::uint32_t>(vertexCount);
		for (size_t v = 0; v < pos->count; v++) {
			std::array<float, 4> f{};
			cgltf_accessor_read_float(pos, v, f.data(), 3);
			positions.insert(positions.end(), f.begin(), f.begin() + 3);
			cgltf_accessor_read_float(nrm, v, f.data(), 3);
			normals.insert(normals.end(), f.begin(), f.begin() + 3);
			f = {};
			if (uv != nullptr)
				cgltf_accessor_read_float(uv, v, f.data(), 2);
			texCoords.push_back(f[0]);
			texCoords.push_back(1.f - f[1]); // glTF's v runs down
			std::array<cgltf_uint, 4> j{};
			cgltf_accessor_read_uint(jnt, v, j.data(), 4);
			cgltf_accessor_read_float(wgt, v, f.data(), 4);
			const float sum = f[0] + f[1] + f[2] + f[3];
			for (size_t k = 0; k < 4; k++) {
				if (j[k] >= skin.joints_count)
					return fail("a vertex on a joint the skin does not have");
				joints.push_back(remap[j[k]]);
				weights.push_back(sum > 0.f ? f[k] / sum : (k == 0 ? 1.f : 0.f));
			}
		}
		vertexCount += static_cast<int>(pos->count);
		if (prim.indices != nullptr)
			for (size_t i = 0; i < prim.indices->count; i++)
				indices.push_back(first + static_cast<std::uint32_t>(cgltf_accessor_read_index(prim.indices, i)));
		else
			for (size_t i = 0; i < pos->count; i++)
				indices.push_back(first + static_cast<std::uint32_t>(i));
	}
	if (vertexCount == 0)
		return fail("no triangles");

	// The clips, sampled at the times of their longest channel: one pose a frame.
	for (size_t ai = 0; ai < raw->animations_count; ai++) {
		const cgltf_animation& anim = raw->animations[ai];
		const cgltf_accessor* times = nullptr;
		for (size_t s = 0; s < anim.samplers_count; s++)
			if (times == nullptr || anim.samplers[s].input->count > times->count)
				times = anim.samplers[s].input;
		if (times == nullptr)
			continue;
		SkinClip clip;
		clip.name = anim.name != nullptr ? anim.name : "";
		clip.frames = static_cast<int>(times->count);
		const auto joints = static_cast<size_t>(JointCount());
		for (int f = 0; f < clip.frames; f++)
			clip.poses.insert(clip.poses.end(), rest.begin(), rest.end());
		for (size_t c = 0; c < anim.channels_count; c++) {
			const cgltf_animation_channel& ch = anim.channels[c];
			const auto joint = ownIndex.find(ch.target_node);
			if (joint == ownIndex.end() || ch.sampler == nullptr)
				continue;
			for (size_t f = 0; f < static_cast<size_t>(clip.frames); f++) {
				float at = 0.f;
				cgltf_accessor_read_float(times, f, &at, 1);
				JointPose& p = clip.poses[f * joints + static_cast<size_t>(joint->second)];
				if (ch.target_path == cgltf_animation_path_type_translation)
					sample(*ch.sampler, at, p.t.data(), 3);
				else if (ch.target_path == cgltf_animation_path_type_rotation)
					sample(*ch.sampler, at, p.r.data(), 4);
				else if (ch.target_path == cgltf_animation_path_type_scale)
					sample(*ch.sampler, at, p.s.data(), 3);
			}
		}
		clips.push_back(std::move(clip));
	}
	return true;
}

int SkinnedMesh::ClipIndex(std::string_view name) const {
	for (size_t i = 0; i < clips.size(); i++)
		if (clips[i].name == name)
			return static_cast<int>(i);
	return -1;
}

int SkinnedMesh::JointIndex(std::string_view name) const {
	for (size_t i = 0; i < jointNames.size(); i++)
		if (jointNames[i] == name)
			return static_cast<int>(i);
	return -1;
}

void SkinnedMesh::JointMatrices(int clip, int a, int b, float t, std::vector<Mat4f>& out) const {
	const auto count = static_cast<size_t>(JointCount());
	out.resize(count);
	const SkinClip* c = clip >= 0 && clip < static_cast<int>(clips.size()) ? &clips[static_cast<size_t>(clip)]
																		   : nullptr;
	const int last = c != nullptr ? c->frames - 1 : 0;
	const auto fa = static_cast<size_t>(std::clamp(a, 0, std::max(last, 0)));
	const auto fb = static_cast<size_t>(std::clamp(b, 0, std::max(last, 0)));
	const Mat4f norm = normalizationMatrix(normalization);
	for (size_t j = 0; j < count; j++) {
		JointPose p = rest[j];
		if (c != nullptr && c->frames > 0) {
			const JointPose& pa = c->poses[fa * count + j];
			const JointPose& pb = c->poses[fb * count + j];
			p = t > 0.f && fa != fb ? JointPose{lerp3(pa.t, pb.t, t), slerp(pa.r, pb.r, t), lerp3(pa.s, pb.s, t)} : pa;
		}
		const int parent = parents[j];
		// Parents come first: out[parent] is its model-space matrix already, normalization included.
		out[j] = parent >= 0 ? MulMat4(out[static_cast<size_t>(parent)], matrixOf(p))
							 : MulMat4(norm, MulMat4(above[j], matrixOf(p)));
	}
}

void SkinnedMesh::Palette(int clip, int a, int b, float t, std::vector<Mat4f>& out) const {
	JointMatrices(clip, a, b, t, out);
	for (size_t j = 0; j < out.size(); j++)
		out[j] = MulMat4(out[j], inverseBind[j]);
}

std::vector<float> SkinnedMesh::Posed(int clip, int f) const {
	std::vector<Mat4f> palette;
	Palette(clip, f, f, 0.f, palette);
	std::vector<float> out(positions.size(), 0.f);
	for (size_t v = 0; v < static_cast<size_t>(vertexCount); v++) {
		const std::array<float, 3> p{positions[v * 3], positions[v * 3 + 1], positions[v * 3 + 2]};
		for (size_t k = 0; k < WEIGHTS; k++) {
			const float w = weights[v * WEIGHTS + k];
			if (w <= 0.f)
				continue;
			const auto q = TransformPoint(palette[joints[v * WEIGHTS + k]], p);
			for (size_t i = 0; i < 3; i++)
				out[v * 3 + i] += w * q[i];
		}
	}
	return out;
}

ModelNormalization SkinnedMesh::Centrify(int clip) {
	normalization = {};
	const std::vector<float> v = Posed(clip, 0);
	std::array<float, 3> lo{1000.f, 1000.f, 1000.f}, hi{-1000.f, -1000.f, -1000.f};
	for (size_t i = 0; i < v.size(); i += 3)
		for (size_t k = 0; k < 3; k++) {
			lo[k] = std::min(lo[k], v[i + k]);
			hi[k] = std::max(hi[k], v[i + k]);
		}
	// The largest extent, as Md3Mesh::getScale picks it.
	const float sx = hi[0] - lo[0], sy = hi[1] - lo[1], sz = hi[2] - lo[2];
	const float extent = sx > sy && sx > sz ? sx : (sy > sx && sy > sz ? sy : sz);
	const float scale = extent > 0.f ? 1.f / extent : 1.f;
	normalization = {scale, -(lo[0] + hi[0]) * scale / 2.f, -lo[1] * scale, -(lo[2] + hi[2]) * scale / 2.f};
	return normalization;
}

std::pair<float, float> SkinnedMesh::YRange(int clip, int f) const {
	const std::vector<float> v = Posed(clip, f);
	std::pair<float, float> range{1000.f, -1000.f};
	for (size_t i = 1; i < v.size(); i += 3) {
		range.first = std::min(range.first, v[i]);
		range.second = std::max(range.second, v[i]);
	}
	return range;
}

std::pair<float, float> SkinnedMesh::HalfXZ(int clip, int f) const {
	const std::vector<float> v = Posed(clip, f);
	std::pair<float, float> half{0.f, 0.f};
	for (size_t i = 0; i < v.size(); i += 3) {
		half.first = std::max(half.first, std::fabs(v[i]));
		half.second = std::max(half.second, std::fabs(v[i + 2]));
	}
	return half;
}

XZBox SkinnedMesh::Footprint(int clip, int f) const {
	const std::vector<float> v = Posed(clip, f);
	if (v.empty())
		return {};
	XZBox box{v[0], v[0], v[2], v[2]};
	for (size_t i = 0; i < v.size(); i += 3) {
		box.minX = std::min(box.minX, v[i]);
		box.maxX = std::max(box.maxX, v[i]);
		box.minZ = std::min(box.minZ, v[i + 2]);
		box.maxZ = std::max(box.maxZ, v[i + 2]);
	}
	return box;
}
