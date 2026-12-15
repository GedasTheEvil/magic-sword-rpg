#ifndef SKY_H
#define SKY_H

struct Daylight;

// The sky outdoors (plan outdoor-lighting): a dome round the eye in the day's gradient, the horizon's colour at and
// below the horizon, so the hazed ground far away fades into it; the sun, the moon and at night the stars on it (plan
// time-of-day).
namespace Sky {
// Before the world, under gProj and gMv (the camera's), the eye at (x, y, z) in world space: draws behind everything
// (no depth test or write).
void draw(const Daylight& day, float x, float y, float z);
} // namespace Sky

#endif
