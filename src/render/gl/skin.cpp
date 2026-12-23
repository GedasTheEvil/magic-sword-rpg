#include "skin.h"
#include <cstddef>

namespace {
constexpr size_t MATRIX_BYTES = 16 * sizeof(float);
GLuint gBuffer = 0;
float gOn = 0.f;

// A new store for the bound palette buffer, always as large as the shader's block: what a draw reads must not be
// smaller.
void newStore() {
	glBufferData(GL_UNIFORM_BUFFER, static_cast<GLsizeiptr>(Skin::MAX_JOINTS * MATRIX_BYTES), nullptr, GL_STREAM_DRAW);
}

// The palette's buffer, made once and bound to BLOCK_BINDING for good: a program's block always has one to read.
void ensureBuffer() {
	if (gBuffer != 0)
		return;
	glGenBuffers(1, &gBuffer);
	glBindBuffer(GL_UNIFORM_BUFFER, gBuffer);
	newStore();
	glBindBufferBase(GL_UNIFORM_BUFFER, Skin::BLOCK_BINDING, gBuffer);
	glBindBuffer(GL_UNIFORM_BUFFER, 0);
}
} // namespace

const char* const Skin::GLSL = R"(
layout(location = 4) in vec4 aJoints;
layout(location = 5) in vec4 aWeights;
layout(std140) uniform Bones {
	mat4 uBones[64];
};
uniform float uSkinned; // 1: aPos and aNormal are the bind pose, moved by the palette
mat4 skinMatrix() {
	return aWeights.x * uBones[int(aJoints.x)] + aWeights.y * uBones[int(aJoints.y)] +
		   aWeights.z * uBones[int(aJoints.z)] + aWeights.w * uBones[int(aJoints.w)];
}
)";

void Skin::bindBlock(GLuint program) {
	const GLuint block = glGetUniformBlockIndex(program, "Bones");
	if (block == GL_INVALID_INDEX)
		return;
	ensureBuffer();
	glUniformBlockBinding(program, block, BLOCK_BINDING);
}

void Skin::set(const float* palette, int count) {
	gOn = palette != nullptr && count > 0 ? 1.f : 0.f;
	if (gOn == 0.f)
		return;
	ensureBuffer();
	glBindBuffer(GL_UNIFORM_BUFFER, gBuffer);
	const int n = count < MAX_JOINTS ? count : MAX_JOINTS;
	// Written over the old store, which queued draws still read, the driver waits for the GPU (plan skin-buffer-stall).
	newStore();
	glBufferSubData(GL_UNIFORM_BUFFER, 0, static_cast<GLsizeiptr>(static_cast<size_t>(n) * MATRIX_BYTES), palette);
	glBindBuffer(GL_UNIFORM_BUFFER, 0);
}

float Skin::on() { return gOn; }
