#ifndef COLLISION_BOX_H
#define COLLISION_BOX_H

// A collision box in model space (plan object-collision, collision.h): its footprint (half-sizes along the model's x
// and z, its middle off the origin) and its height up from the origin. Metres as it stands in the world (a monster's
// at its size). The tables' `box` column holds one.
struct CollisionBox {
	float halfX = 0.f, halfZ = 0.f;
	float offX = 0.f, offZ = 0.f;
	float height = 0.f;
};

#endif
