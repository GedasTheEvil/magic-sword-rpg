#ifndef PRECIPITATION_H
#define PRECIPITATION_H

struct Clouds;

// Rain and snow (plan rain): streaks or flakes in a box round the eye, anchored to the world (walking passes through
// them), drifting with the day's wind; their number by how much falls. Each drop's place comes from its number and
// the clock alone: no state.
namespace Precipitation {
// After the scene outdoors, under gProj and gMv (the camera's), the eye at (x, y, z) in world space; `seconds` the
// frame clock. Depth tested (a roof or a wall in front hides them), no depth write. Nothing when nothing falls.
void draw(const Clouds& clouds, float x, float y, float z, float seconds);
} // namespace Precipitation

#endif
