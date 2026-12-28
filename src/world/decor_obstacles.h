#ifndef DECOR_OBSTACLES_H
#define DECOR_OBSTACLES_H

#include "collision.h"
#include "decor_row.h"
#include <vector>

// What a placed decor blocks, for the tools without a loaded scene (bin/mapcheck, bin/fightsim; the game reads the
// same from its models, src/game/world_scene.cpp).

// The decor row's boxes, else the box round its model's frame 0; none for one that does not block or has no model
// (bin/tablecheck reports it).
[[nodiscard]] std::vector<Obstacle> decorObstacles(const DecorRow& row, float x, float y, float z, float yawDeg);

#endif
