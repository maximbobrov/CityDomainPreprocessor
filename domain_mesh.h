// Builds the rotated coarse domain mesh (NX_C x NY_C) that sits on top of the
// fine height map, and small helpers used while smoothing it.

#ifndef DOMAIN_MESH_H
#define DOMAIN_MESH_H

#include "globals.h"

// Resamples the fine height map (and satellite texture) onto the rotated,
// user-positioned coarse domain grid. Also classifies each coarse cell into
// a thermal-area marker by matching its satellite colour against a fixed
// palette. Must be called after angle/x_city/y_city/city_alpha/city_beta change.
void get_coarse_mesh(void);

// 3D vector cross product.
VEC3 cross(VEC3 a, VEC3 b);

// Smooths z_map_coarse in place with one pass of nearest-neighbour averaging
// along the domain edges and a 3x3 average in the interior.
void filter(void);

#endif
