#ifndef DAYLIGHT_H
#define DAYLIGHT_H

#include <array>

// The light outdoors (plan outdoor-lighting): the sun, the sky's gradient and the haze towards it. GL-free; the
// renderer takes it as the lighting's atmosphere and the sky's colours. One fixed day for now; a time of day picks it
// later. World axes: x east, y up, z south (north is -z).
using Float3 = std::array<float, 3>;

struct Daylight {
	Float3 sunDir{}; // unit, from the ground towards the sun
	Float3 sun{}; // the sun's light on a surface facing it
	Float3 ambient{}; // the sky's light everywhere
	Float3 zenith{}; // the sky straight up
	Float3 horizon{}; // the sky at the horizon, and the haze's colour: the ground fades into it
	float fogStart = 0.f; // eye distance the haze starts at
	float fogDensity = 0.f; // per unit past fogStart
};

// The unit vector towards a sun at this compass bearing (0 north, 90 east) and height over the horizon.
Float3 sunDirection(float azimuthDeg, float elevationDeg);

// The haze's share at an eye distance (0 clear, towards 1), as the lit shader has it.
float hazeAt(float distance, float start, float density);
// The density that makes the haze reach `share` (0..1) at `distance`, starting at `start`: the far clip hidden.
float hazeDensity(float start, float distance, float share);

// The sky's colour in a direction `up` high (its y, -1..1): the horizon at 0 and below, towards the zenith above.
Float3 skyColour(const Daylight& day, float up);

// The day the regions are lit by until a clock picks one: an afternoon sun in the south-west. farClip: the camera's
// far plane, hidden in the haze.
Daylight fairDay(float farClip);

#endif
