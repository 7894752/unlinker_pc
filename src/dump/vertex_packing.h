/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef VERTEX_PACKING_H
#define VERTEX_PACKING_H

#include <cstdint>

/*
Texture coordinates have 16 bits each in the fastfile. The linker rounds the values from this function to the same bits again.
*/
void UnpackTexCoords( uint32_t packed, float texCoords[2] );

/*
Normal, tangent and binormal of a vertex from the 8 bits for each coordinate and the side of the binormal in the fastfile: unit vectors,
perpendicular to each other, which the linker packs to the same bits again. Returns false when there are no such vectors because the values
do not come from linker_pc; the vectors are the nearest ones then.
*/
bool UnpackOrthogonalNormalTangent( uint32_t packedNormal, uint32_t packedTangent, float binormalSign, float normal[3], float tangent[3], float binormal[3] );

#endif
