#ifndef COLLISION_BOX_H
#define COLLISION_BOX_H

#include <vector>

// A collision box in model space (plan object-collision, collision.h): its footprint (half-sizes along the model's x
// and z, its middle off the origin) and its height up from the origin. Metres as it stands in the world (a monster's
// at its size). The tables' `box` column holds one.
struct CollisionBox {
	float halfX = 0.f, halfZ = 0.f;
	float offX = 0.f, offZ = 0.f;
	float height = 0.f;
};

// The `box` column of the monster and decor tables (plan object-collision): `W D H` metres (width along the model's
// x, depth along its z, height up from its origin), `W D H X Z` with its middle off the origin, `none` for a thing
// that blocks nothing; empty: the box round the model's frame 0. Several boxes split by `;` (plan village-buildings:
// a gate's two towers with the way open between them).
struct BoxColumn {
	bool solid = true;
	std::vector<CollisionBox> boxes; // empty: the one from the model
};

#endif
