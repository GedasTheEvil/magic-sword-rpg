#ifndef DETAIL_H
#define DETAIL_H
#include "../model/detail_map.h"

// The buildings' tiling detail pictures from close by (plan building-detail-textures): a wall's one baked picture is
// blurred from a few metres. media/textures/detail/ (tools/textures/details.py), two texture arrays every building
// shares. Main thread, with a GL context.
namespace Detail {
// Metres from the eye the detail is full to and gone from.
constexpr float FULL = 6.f;
constexpr float GONE = 14.f;

// Loads the pictures once; false (logged) when one is missing.
bool load();
// Binds the arrays to these texture units.
void bind(int colourUnit, int normalUnit);
void release();
// GLSL: the pictures' table (which picture a layer shows, how many cells it has, the rows' shift).
extern const char* const GLSL;
} // namespace Detail

#endif
