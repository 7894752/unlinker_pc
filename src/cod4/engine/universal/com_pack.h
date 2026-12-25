/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef COM_PACK_H
#define COM_PACK_H

#include "q_shared.h"
union PackedUnitVec
{
	unsigned packed;
	byte array[4];
};
union PackedTexCoords
{
	unsigned packed;
	unsigned short array[2];
};

#endif
