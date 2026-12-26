#ifndef SKY_H
#define SKY_H

struct Daylight;
struct Clouds;

// The sky outdoors (plan outdoor-lighting): a dome round the eye in the day's gradient, the horizon's colour at and
// below the horizon, so the hazed ground far away fades into it; the sun, the moon and at night the stars on it (plan
// time-of-day); the weather's clouds over them, the overcast hiding the sun and the moon (plan weather-sunlight).
namespace Sky {
// Before the world, under gProj and gMv (the camera's), the eye at (x, y, z) in world space: draws behind everything
// (no depth test or write). `day` as the weather left it (dimDay); eyeHeight: over the morning mist's foot (the water).
void draw(const Daylight& day, const Clouds& clouds, float x, float y, float z, float eyeHeight);
} // namespace Sky

#endif
