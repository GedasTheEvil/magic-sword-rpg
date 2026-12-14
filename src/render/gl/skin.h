#ifndef SKIN_H
#define SKIN_H

#include "gl_includes.h"

// GPU skinning (plan skeletal-models): a skinned model's vertices carry up to 4 joint indices and weights, and the
// vertex shaders move each by its joints' matrices from the bone palette, a uniform block every program shares.
// set() uploads a draw's palette and turns the skinning on for the draws that follow, until set(nullptr, 0).
namespace Skin {

// The vertex attributes, beside DefaultShader's (0, 1, 6, 7) and the next key frame's (2, 3).
constexpr GLuint JOINTS = 4; // 4 unsigned bytes, read as floats
constexpr GLuint WEIGHTS = 5; // 4 floats summing to 1
constexpr int MAX_JOINTS = 64; // SkinnedMesh::MAX_JOINTS
constexpr GLuint BLOCK_BINDING = 0; // the palette's uniform buffer binding

// The GLSL of a vertex shader that skins (after the version line): the attributes, the Bones block, the uSkinned
// switch and skinMatrix(), the weighted sum of the vertex's joint matrices.
extern const char* const GLSL;

// After a program links (linkProgram): its Bones block, if it has one, reads the palette.
void bindBlock(GLuint program);
// The palette of the next draws: count column-major 4 x 4 matrices; nullptr: no skinning.
void set(const float* palette, int count);
// What a program's uSkinned gets now: 1 while a palette is set, else 0.
[[nodiscard]] float on();

} // namespace Skin

#endif
