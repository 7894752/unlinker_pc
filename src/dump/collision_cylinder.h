/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef COLLISION_CYLINDER_H
#define COLLISION_CYLINDER_H

// Calculates the matrix that linker_pc makes of the direction of a cylinder in a collision file.
void GetCylinderOrientation( const float direction[3], float orientation[3][3] );

// The inverse. False when no direction that was tried leads to exactly the same matrix; direction then is the first axis of the matrix.
bool FindCylinderDirection( const float orientation[3][3], float direction[3] );

#endif
