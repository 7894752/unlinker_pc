/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_ANGLES_H
#define MAP_ANGLES_H

#include <functional>

namespace map_dump
{

/*
Recover the angles of an entity (pitch, yaw, roll in degrees) from the rotation that the linker made of them.

The map compiler and the console write angles with "%g", that is with six significant digits at most. The functions
look for the angles of that form which the linker converts to exactly the stored numbers. When no such angles exist
the closest ones are returned.
*/
void AnglesFromAxis( const float axis[3][3], float outAngles[3] );
void AnglesFromQuat( const float quat[4], float outAngles[3] );
void AnglesFromForward( const float forward[3], float outAngles[3] );

// Of all angles that give exactly this rotation the first ones that pass a test; false when none do.
using AngleTest = std::function< bool( const float angles[3] ) >;
bool AnglesFromQuat( const float quat[4], const AngleTest &isPossible, float outAngles[3] );

// The rotation the linker makes of angles, equal to the last bit.
void AnglesToAxis( const float angles[3], float outAxis[3][3] );

}

#endif
