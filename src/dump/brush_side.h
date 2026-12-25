/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef BRUSH_SIDE_H
#define BRUSH_SIDE_H

#include <array>
#include <vector>

using BrushPoint = std::array< float, 3 >;

struct BrushPlane
{
	BrushPoint normal;
	float dist;
};

// a side of a brush in a .map file: three points on its plane
using BrushSide = std::array< BrushPoint, 3 >;

// the sum of the products with double precision, like the linker calculates it
double Dot( const BrushPoint &a, const BrushPoint &b );

bool SameBits( const BrushPoint &a, const BrushPoint &b );
bool SameBits( const BrushPlane &a, const BrushPlane &b );

// Calculates the plane exactly like the linker; false when the points do not define one.
bool GetSidePlane( const BrushSide &side, BrushPlane &plane );

// The inverse: finds points that lead to exactly this plane, corners of the side if possible. False when there are none; the side then
// has the best points that were found.
bool FindSidePoints( const BrushPlane &plane, const std::vector< BrushPoint > &corners, BrushSide &side );

#endif
