/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef COLLISION_BRUSH_H
#define COLLISION_BRUSH_H

#include "brush_side.h"

#include <array>
#include <vector>

constexpr int AXIAL_SIDE_COUNT = 6;
constexpr int MAX_BRUSH_SIDES = 32;

// What linker_pc makes of a brush in the collision file of a model.
struct CollisionBrush
{
	BrushPoint mins;
	BrushPoint maxs;
	std::vector< BrushPlane > planes;	// only the ones that are not axial
	std::vector< BrushPoint > verts;	// every point in which three planes meet; empty when they are not known
};

// Calculates the brush exactly like the linker; false when the linker refuses it.
bool CompileCollisionBrush( const std::vector< BrushPlane > &filePlanes, CollisionBrush &brush );

/*
The inverse. hasFace tells which axial sides of the brush have a face, in the order -x, +x, -y, +y, -z, +z. Returns false when the sides,
the best ones that were found, do not lead to exactly the same brush.
*/
bool FindBrushSides( const CollisionBrush &brush, const std::array< bool, AXIAL_SIDE_COUNT > &hasFace, std::vector< BrushSide > &sides );

#endif
