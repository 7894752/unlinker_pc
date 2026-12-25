/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef PACKED_QUAT_H
#define PACKED_QUAT_H

#include <cstdint>

// The files of models and animations have rotations in 16 bits without their last component. This is the value the linker adds; it is never
// negative.
int16_t GetQuatW( int x, int y, int z );

#endif
