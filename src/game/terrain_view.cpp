#include "terrain_view.h"
#include "../render/frame_timer.h"

#include "../core/paths.h"
#include "../render/gl/batch.h"
#include "../render/gl/gl_includes.h"
#include "../render/gl/matrix_stack.h"
#include "../render/lighting.h"
#include "../render/shadow_maps.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <string>

namespace {

constexpr int FLOATS = 8; // a vertex: position, normal, texture coordinate

// A byte offset into the bound buffer, as GL takes it (animated_model.cpp's).
const void* bufferOffset(size_t bytes) { return std::bit_cast<const void*>(static_cast<std::uintptr_t>(bytes)); }

struct Weights {
	std::array<float, SURFACE_KINDS> w{};
};

// A corner's share of each surface among the (up to four) cells round it.
Weights cornerWeights(const Region& region, int i, int j) {
	Weights out;
	int cells = 0;
	for (int dj = -1; dj <= 0; dj++)
		for (int di = -1; di <= 0; di++) {
			const int ci = i + di, cj = j + dj;
			if (ci < 0 || cj < 0 || ci >= region.width || cj >= region.depth)
				continue;
			out.w[static_cast<size_t>(region.surface(ci, cj))] += 1.f;
			cells++;
		}
	for (float& w : out.w)
		w /= static_cast<float>(std::max(cells, 1));
	return out;
}

void pushVertex(std::vector<float>& v, const Region& region, float x, float z) {
	const float y = region.heightAt(x, z);
	const float e = CELL_METRES * 0.5f;
	const float dx = (region.heightAt(x + e, z) - region.heightAt(x - e, z)) / (2.f * e);
	const float dz = (region.heightAt(x, z + e) - region.heightAt(x, z - e)) / (2.f * e);
	const float len = std::sqrt(dx * dx + 1.f + dz * dz);
	// u east, v north (the textures' top is north): the normal map's frame (lighting.cpp, mappedNormal).
	v.insert(
		v.end(),
		{x, y, z, -dx / len, 1.f / len, -dz / len, x / TerrainView::TILE_METRES, -z / TerrainView::TILE_METRES}
	);
}

void freePass(unsigned& vao, unsigned& colours, unsigned& indices) {
	if (vao != 0)
		glDeleteVertexArrays(1, &vao);
	if (colours != 0)
		glDeleteBuffers(1, &colours);
	if (indices != 0)
		glDeleteBuffers(1, &indices);
	vao = colours = indices = 0;
}

} // namespace

TerrainView::~TerrainView() {
	for (Chunk& c : chunks) {
		for (Pass& p : c.passes)
			freePass(p.vao, p.colours, p.indices);
		if (c.vertices != 0)
			glDeleteBuffers(1, &c.vertices);
	}
}

void TerrainView::build(const Region& region) {
	for (size_t k = 0; k < SURFACE_KINDS; k++) {
		const std::string stem = std::string(MEDIA_DIR "textures/terrain/") + SURFACE_NAMES[k];
		textures[k].LoadPNG((stem + ".png").c_str());
		normals[k].LoadPNG((stem + "_n.png").c_str());
	}
	const unsigned char pixel[4] = {255, 255, 255, 255};
	white.LoadPixels(pixel, 1, 1, TexFilter::Flat);
	water = region.text.water.has_value();
	waterHeight = region.text.water.value_or(0.f);
	sizeX = region.sizeX();
	sizeZ = region.sizeZ();
	for (int cj = 0; cj * CHUNK_CELLS < region.depth; cj++)
		for (int ci = 0; ci * CHUNK_CELLS < region.width; ci++)
			buildChunk(region, ci, cj);
}

void TerrainView::buildChunk(const Region& region, int ci, int cj) {
	const int i0 = ci * CHUNK_CELLS, j0 = cj * CHUNK_CELLS;
	const int cw = std::min(CHUNK_CELLS, region.width - i0), cd = std::min(CHUNK_CELLS, region.depth - j0);
	// The corners (cw + 1) x (cd + 1), then the cells' centres cw x cd.
	auto corner = [&](int a, int b) { return static_cast<std::uint32_t>(b * (cw + 1) + a); };
	auto centre = [&](int a, int b) { return static_cast<std::uint32_t>((cw + 1) * (cd + 1) + b * cw + a); };
	std::vector<float> vertices;
	std::vector<Weights> weights;
	for (int b = 0; b <= cd; b++)
		for (int a = 0; a <= cw; a++) {
			pushVertex(
				vertices,
				region,
				static_cast<float>(i0 + a) * CELL_METRES,
				static_cast<float>(j0 + b) * CELL_METRES
			);
			weights.push_back(cornerWeights(region, i0 + a, j0 + b));
		}
	for (int b = 0; b < cd; b++)
		for (int a = 0; a < cw; a++) {
			pushVertex(
				vertices,
				region,
				(static_cast<float>(i0 + a) + 0.5f) * CELL_METRES,
				(static_cast<float>(j0 + b) + 0.5f) * CELL_METRES
			);
			Weights own;
			own.w[static_cast<size_t>(region.surface(i0 + a, j0 + b))] = 1.f;
			weights.push_back(own);
		}

	Chunk chunk;
	std::array<float, 3> low = {vertices[0], vertices[1], vertices[2]}, high = low;
	for (size_t v = 0; v < vertices.size(); v += FLOATS)
		for (size_t a = 0; a < 3; a++) {
			low[a] = std::min(low[a], vertices[v + a]);
			high[a] = std::max(high[a], vertices[v + a]);
		}
	for (size_t a = 0; a < 3; a++)
		chunk.centre[a] = (low[a] + high[a]) / 2.f;
	chunk.radius = std::hypot(high[0] - low[0], high[1] - low[1], high[2] - low[2]) / 2.f;
	glGenBuffers(1, &chunk.vertices);
	glBindBuffer(GL_ARRAY_BUFFER, chunk.vertices);
	glBufferData(
		GL_ARRAY_BUFFER,
		static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
		vertices.data(),
		GL_STATIC_DRAW
	);

	// Per kind: the opaque triangles (the first kind they have) and the blended ones (a later kind they have).
	std::array<std::vector<std::uint32_t>, SURFACE_KINDS> opaque, blended;
	for (int b = 0; b < cd; b++)
		for (int a = 0; a < cw; a++) {
			const std::array<std::uint32_t, 4> ring =
				{corner(a, b), corner(a + 1, b), corner(a + 1, b + 1), corner(a, b + 1)};
			const std::uint32_t mid = centre(a, b);
			for (size_t t = 0; t < 4; t++) {
				const std::array<std::uint32_t, 3> tri = {ring[t], mid, ring[(t + 1) % 4]}; // anticlockwise from above
				bool first = true;
				for (size_t k = 0; k < SURFACE_KINDS; k++) {
					if (weights[tri[0]].w[k] <= 0.f && weights[tri[1]].w[k] <= 0.f && weights[tri[2]].w[k] <= 0.f)
						continue;
					(first ? opaque : blended)[k].insert((first ? opaque : blended)[k].end(), tri.begin(), tri.end());
					first = false;
				}
			}
		}

	for (size_t k = 0; k < SURFACE_KINDS; k++) {
		Pass& pass = chunk.passes[k];
		if (opaque[k].empty() && blended[k].empty())
			continue;
		// The vertex alpha: this kind's weight over the weights of the kinds up to it (white: the texture's colour).
		std::vector<std::uint8_t> colours;
		colours.reserve(weights.size() * 4);
		for (const Weights& w : weights) {
			float upTo = 0.f;
			for (size_t q = 0; q <= k; q++)
				upTo += w.w[q];
			const float alpha = upTo > 0.f ? w.w[k] / upTo : 0.f;
			colours.insert(colours.end(), {255, 255, 255, static_cast<std::uint8_t>(std::lround(alpha * 255.f))});
		}
		std::vector<std::uint32_t> indices = opaque[k];
		indices.insert(indices.end(), blended[k].begin(), blended[k].end());
		pass.opaque = static_cast<int>(opaque[k].size());
		pass.blended = static_cast<int>(blended[k].size());

		glGenVertexArrays(1, &pass.vao);
		glBindVertexArray(pass.vao);
		glBindBuffer(GL_ARRAY_BUFFER, chunk.vertices);
		constexpr GLsizei STRIDE = FLOATS * sizeof(float);
		glEnableVertexAttribArray(DefaultShader::POSITION);
		glVertexAttribPointer(DefaultShader::POSITION, 3, GL_FLOAT, GL_FALSE, STRIDE, nullptr);
		glEnableVertexAttribArray(DefaultShader::NORMAL);
		glVertexAttribPointer(DefaultShader::NORMAL, 3, GL_FLOAT, GL_FALSE, STRIDE, bufferOffset(3 * sizeof(float)));
		glEnableVertexAttribArray(DefaultShader::TEX_COORD);
		glVertexAttribPointer(DefaultShader::TEX_COORD, 2, GL_FLOAT, GL_FALSE, STRIDE, bufferOffset(6 * sizeof(float)));
		glGenBuffers(1, &pass.colours);
		glBindBuffer(GL_ARRAY_BUFFER, pass.colours);
		glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(colours.size()), colours.data(), GL_STATIC_DRAW);
		glEnableVertexAttribArray(DefaultShader::COLOUR);
		glVertexAttribPointer(DefaultShader::COLOUR, 4, GL_UNSIGNED_BYTE, GL_TRUE, 0, nullptr);
		glGenBuffers(1, &pass.indices);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, pass.indices);
		glBufferData(
			GL_ELEMENT_ARRAY_BUFFER,
			static_cast<GLsizeiptr>(indices.size() * sizeof(std::uint32_t)),
			indices.data(),
			GL_STATIC_DRAW
		);
		glBindVertexArray(0);
	}
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	chunks.push_back(chunk);
}

void TerrainView::draw() {
	DefaultShader::Style style;
	style.kind = DefaultShader::Kind::Texture;
	if (!Lighting::use(style, gProj.top(), gMv.top()))
		return;
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	for (size_t k = 0; k < SURFACE_KINDS; k++) {
		textures[k].Bind();
		Lighting::setNormalMap(static_cast<unsigned>(normals[k].ID()));
		Lighting::use(style, gProj.top(), gMv.top()); // the normal map's toggle into the program
		for (const Chunk& c : chunks) {
			const Pass& p = c.passes[k];
			if (p.vao == 0)
				continue;
			glBindVertexArray(p.vao);
			if (p.opaque > 0) {
				glDisable(GL_BLEND);
				glDrawElements(GL_TRIANGLES, p.opaque, GL_UNSIGNED_INT, nullptr);
				FrameTimer::drew(p.opaque);
			}
			if (p.blended > 0) {
				glEnable(GL_BLEND);
				glDepthMask(GL_FALSE);
				glDrawElements(
					GL_TRIANGLES,
					p.blended,
					GL_UNSIGNED_INT,
					bufferOffset(static_cast<size_t>(p.opaque) * sizeof(std::uint32_t))
				);
				FrameTimer::drew(p.blended);
				glDepthMask(GL_TRUE);
			}
		}
	}
	glBindVertexArray(0);
	glDisable(GL_BLEND);
	Lighting::setNormalMap(0);
}

void TerrainView::castShadows(float x, float z, float range) const {
	for (const Chunk& c : chunks) {
		if (std::hypot(c.centre[0] - x, c.centre[2] - z) > range + c.radius)
			continue;
		for (const Pass& p : c.passes) // each triangle once: the opaque ones of the first kind it has
			if (p.vao != 0 && p.opaque > 0) {
				ShadowMaps::Caster caster;
				caster.vao = p.vao;
				caster.indices = p.opaque;
				caster.meshLayout = true;
				caster.sunOnly = true;
				caster.modelView = gMv.top();
				caster.centre[0] = c.centre[0];
				caster.centre[1] = c.centre[1];
				caster.centre[2] = c.centre[2];
				caster.radius = c.radius;
				ShadowMaps::capture(caster);
			}
	}
}

void TerrainView::drawWater() {
	if (!water)
		return;
	constexpr float MARGIN = 2.f; // past the region's edge, under the far ground there
	Batch& batch = Lighting::batch();
	batch.style.kind = DefaultShader::Kind::Texture;
	white.Bind();
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDepthMask(GL_FALSE);
	batch.begin(Primitive::Quads);
	batch.normal(0.f, 1.f, 0.f);
	batch.colour(0.22f, 0.36f, 0.42f, 0.78f);
	batch.vertex(-MARGIN, waterHeight, -MARGIN);
	batch.vertex(-MARGIN, waterHeight, sizeZ + MARGIN);
	batch.vertex(sizeX + MARGIN, waterHeight, sizeZ + MARGIN);
	batch.vertex(sizeX + MARGIN, waterHeight, -MARGIN);
	batch.end();
	batch.colour(1.f, 1.f, 1.f, 1.f);
	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
}
