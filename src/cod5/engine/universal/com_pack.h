/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef COM_PACK_TYPES_H
#define COM_PACK_TYPES_H

union PackedUnitVec
{
	unsigned int packed;
	unsigned char array[4];
};

union PackedTexCoords
{
	unsigned int packed;
	unsigned short array[2];
};

#endif
