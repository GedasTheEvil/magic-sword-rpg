#include "indoor_view.h"
#include "../render/frame_timer.h"

#include "../core/paths.h"
#include "../render/gl/gl_includes.h"
#include "../render/gl/matrix_stack.h"
#include "../render/lighting.h"
#include <algorithm>
#include <bit>
#include <cstdint>

namespace {

// A byte offset into the bound buffer, as GL takes it (animated_model.cpp's).
const void* bufferOffset(size_t bytes) { return std::bit_cast<const void*>(static_cast<std::uintptr_t>(bytes)); }

} // namespace

IndoorView::~IndoorView() {
	for (std::vector<Part>* list : {&parts, &moving})
		for (Part& p : *list) {
			glDeleteVertexArrays(1, &p.vao);
			glDeleteBuffers(1, &p.vertices);
			glDeleteBuffers(1, &p.indices);
		}
}

const IndoorView::Pictures& IndoorView::picturesOf(const std::string& texture, const Tables& tables) {
	Pictures& p = pictures[texture];
	if (p.texture == nullptr) {
		const std::string& picture = tables.texture(texture)->picture;
		p.texture = std::make_unique<Texture>();
		p.texture->LoadPNG(Paths::find(MEDIA_DIR "textures", picture + ".png").c_str());
		p.normals = std::make_unique<Texture>();
		p.normals->LoadPNG(Paths::find(MEDIA_DIR "textures", picture + "_n.png").c_str());
	}
	return p;
}

void IndoorView::fill(Part& part, const SurfaceMesh& mesh, bool dynamic) {
	const GLenum usage = dynamic ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW;
	const bool first = part.vao == 0;
	if (first) {
		glGenVertexArrays(1, &part.vao);
		glGenBuffers(1, &part.vertices);
		glGenBuffers(1, &part.indices);
	}
	part.count = static_cast<int>(mesh.indices.size());
	glBindVertexArray(part.vao);
	glBindBuffer(GL_ARRAY_BUFFER, part.vertices);
	glBufferData(
		GL_ARRAY_BUFFER,
		static_cast<GLsizeiptr>(mesh.vertices.size() * sizeof(float)),
		mesh.vertices.data(),
		usage
	);
	if (first) {
		constexpr GLsizei STRIDE = SurfaceMesh::VERTEX_FLOATS * sizeof(float);
		glEnableVertexAttribArray(DefaultShader::POSITION);
		glVertexAttribPointer(DefaultShader::POSITION, 3, GL_FLOAT, GL_FALSE, STRIDE, nullptr);
		glEnableVertexAttribArray(DefaultShader::NORMAL);
		glVertexAttribPointer(DefaultShader::NORMAL, 3, GL_FLOAT, GL_FALSE, STRIDE, bufferOffset(3 * sizeof(float)));
		glEnableVertexAttribArray(DefaultShader::TEX_COORD);
		glVertexAttribPointer(DefaultShader::TEX_COORD, 2, GL_FLOAT, GL_FALSE, STRIDE, bufferOffset(6 * sizeof(float)));
	}
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, part.indices);
	glBufferData(
		GL_ELEMENT_ARRAY_BUFFER,
		static_cast<GLsizeiptr>(mesh.indices.size() * sizeof(std::uint32_t)),
		mesh.indices.data(),
		usage
	);
	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void IndoorView::build(const IndoorMap& map, const Tables& tables) {
	for (const SurfaceMesh& mesh : buildIndoorMesh(map, MeshPart::Still)) {
		Part part;
		part.texture = mesh.texture;
		part.pictures = &picturesOf(mesh.texture, tables);
		fill(part, mesh, false);
		parts.push_back(part);
	}
	rebuildMoving(map, tables);
}

void IndoorView::rebuildMoving(const IndoorMap& map, const Tables& tables) {
	for (Part& p : moving)
		p.count = 0; // a texture the part no longer shows draws nothing
	for (const SurfaceMesh& mesh : buildIndoorMesh(map, MeshPart::Moving)) {
		auto it = std::ranges::find(moving, mesh.texture, &Part::texture);
		if (it == moving.end()) {
			moving.push_back({0, 0, 0, 0, &picturesOf(mesh.texture, tables), mesh.texture});
			it = moving.end() - 1;
		}
		fill(*it, mesh, true);
	}
}

void IndoorView::draw() {
	DefaultShader::Style style;
	style.kind = DefaultShader::Kind::Texture;
	glEnable(GL_CULL_FACE); // two sectors' walls back to back share a plane
	for (const std::vector<Part>* list : {&parts, &moving})
		for (const Part& p : *list) {
			if (p.count == 0)
				continue;
			p.pictures->texture->Bind();
			Lighting::setNormalMap(static_cast<unsigned>(p.pictures->normals->ID()));
			if (!Lighting::use(style, gProj.top(), gMv.top()))
				continue;
			glVertexAttrib4f(DefaultShader::COLOUR, 1.f, 1.f, 1.f, 1.f);
			glBindVertexArray(p.vao);
			glDrawElements(GL_TRIANGLES, p.count, GL_UNSIGNED_INT, nullptr);
			FrameTimer::drew(p.count);
		}
	glBindVertexArray(0);
	glDisable(GL_CULL_FACE);
	Lighting::setNormalMap(0);
}
