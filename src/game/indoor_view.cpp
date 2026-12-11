#include "indoor_view.h"

#include "../core/paths.h"
#include "../render/gl/gl_includes.h"
#include "../render/gl/matrix_stack.h"
#include "../render/lighting.h"
#include "../world/indoor_mesh.h"
#include <bit>
#include <cstdint>
#include <string>

namespace {

// A byte offset into the bound buffer, as GL takes it (animated_model.cpp's).
const void* bufferOffset(size_t bytes) { return std::bit_cast<const void*>(static_cast<std::uintptr_t>(bytes)); }

} // namespace

IndoorView::~IndoorView() {
	for (Part& p : parts) {
		glDeleteVertexArrays(1, &p.vao);
		glDeleteBuffers(1, &p.vertices);
		glDeleteBuffers(1, &p.indices);
	}
}

void IndoorView::build(const IndoorMap& map, const Tables& tables) {
	for (const SurfaceMesh& mesh : buildIndoorMesh(map)) {
		Part part;
		const std::string stem = std::string(MEDIA_DIR "textures/") + tables.texture(mesh.texture)->picture;
		part.texture = std::make_unique<Texture>();
		part.texture->LoadPNG((stem + ".png").c_str());
		part.normals = std::make_unique<Texture>();
		part.normals->LoadPNG((stem + "_n.png").c_str());
		part.count = static_cast<int>(mesh.indices.size());

		glGenVertexArrays(1, &part.vao);
		glBindVertexArray(part.vao);
		glGenBuffers(1, &part.vertices);
		glBindBuffer(GL_ARRAY_BUFFER, part.vertices);
		glBufferData(
			GL_ARRAY_BUFFER,
			static_cast<GLsizeiptr>(mesh.vertices.size() * sizeof(float)),
			mesh.vertices.data(),
			GL_STATIC_DRAW
		);
		constexpr GLsizei STRIDE = SurfaceMesh::VERTEX_FLOATS * sizeof(float);
		glEnableVertexAttribArray(DefaultShader::POSITION);
		glVertexAttribPointer(DefaultShader::POSITION, 3, GL_FLOAT, GL_FALSE, STRIDE, nullptr);
		glEnableVertexAttribArray(DefaultShader::NORMAL);
		glVertexAttribPointer(DefaultShader::NORMAL, 3, GL_FLOAT, GL_FALSE, STRIDE, bufferOffset(3 * sizeof(float)));
		glEnableVertexAttribArray(DefaultShader::TEX_COORD);
		glVertexAttribPointer(DefaultShader::TEX_COORD, 2, GL_FLOAT, GL_FALSE, STRIDE, bufferOffset(6 * sizeof(float)));
		glGenBuffers(1, &part.indices);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, part.indices);
		glBufferData(
			GL_ELEMENT_ARRAY_BUFFER,
			static_cast<GLsizeiptr>(mesh.indices.size() * sizeof(std::uint32_t)),
			mesh.indices.data(),
			GL_STATIC_DRAW
		);
		glBindVertexArray(0);
		parts.push_back(std::move(part));
	}
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void IndoorView::draw() {
	DefaultShader::Style style;
	style.kind = DefaultShader::Kind::Texture;
	glEnable(GL_CULL_FACE); // two sectors' walls back to back share a plane
	for (const Part& p : parts) {
		p.texture->Bind();
		Lighting::setNormalMap(static_cast<unsigned>(p.normals->ID()));
		if (!Lighting::use(style, gProj.top(), gMv.top()))
			continue;
		glVertexAttrib4f(DefaultShader::COLOUR, 1.f, 1.f, 1.f, 1.f);
		glBindVertexArray(p.vao);
		glDrawElements(GL_TRIANGLES, p.count, GL_UNSIGNED_INT, nullptr);
	}
	glBindVertexArray(0);
	glDisable(GL_CULL_FACE);
	Lighting::setNormalMap(0);
}
