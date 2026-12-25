/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef XSURFACE_H
#define XSURFACE_H

#include "../universal/com_pack.h"

struct GfxPackedVertex;
class IDirect3DVertexBuffer9;
class IDirect3DIndexBuffer9;
// Range of rigidly skinned vertices owned by one bone; the collision tree is not used by skinning.
struct XRigidVertList
{
	unsigned short boneOffset;
	unsigned short vertCount;
	unsigned short triOffset;
	unsigned short triCount;
	void *collisionTree;
};

struct XSurfaceVertexInfo
{
	short vertCount[4];
	unsigned short *vertsBlend;
};

struct XSurface
{
	unsigned char tileMode;
	unsigned char deformed;
	unsigned short vertCount;
	unsigned short triCount;
	unsigned short baseTriIndex;
	unsigned short baseVertIndex;
	unsigned short *triIndices;
	XSurfaceVertexInfo vertInfo;
	GfxPackedVertex *verts0;
	IDirect3DVertexBuffer9 *vb0;
	unsigned int vertListCount;
	XRigidVertList *vertList;
	IDirect3DIndexBuffer9 *indexBuffer;
	int partBits[4];
};

struct XVertexColorChannels
{
	unsigned char blue;
	unsigned char green;
	unsigned char red;
	unsigned char alpha;
};

union XVertexColor
{
	unsigned int packed;
	unsigned char array[4];
	XVertexColorChannels channels;
};

struct GfxPackedVertex
{
	float xyz[3];
	float binormalSign;
	XVertexColor color;
	PackedTexCoords texCoord;
	PackedUnitVec normal;
	PackedUnitVec tangent;
};

#endif
