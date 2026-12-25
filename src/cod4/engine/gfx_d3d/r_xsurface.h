/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef XSURFACE_H
#define XSURFACE_H

#include "../universal/com_pack.h"

struct GfxPackedVertex;
struct IDirect3DVertexBuffer9;
// Range of rigidly skinned vertices owned by one bone; the collision tree is not used by skinning.
struct XRigidVertList
{
	unsigned short boneOffset;
	unsigned short vertCount;
	unsigned short triOffset;
	unsigned short triCount;
	struct XSurfaceCollisionTree *collisionTree;
};

struct XSurfaceVertexInfo
{
	short vertCount[4];
	unsigned short *vertsBlend;
};

struct XSurfaceCollisionAabb
{
	unsigned short mins[3];
	unsigned short maxs[3];
};

struct XSurfaceCollisionNode
{
	XSurfaceCollisionAabb aabb;
	unsigned short childBeginIndex;
	unsigned short childCount;
};

struct XSurfaceCollisionLeaf
{
	unsigned short triangleBeginIndex;
};

struct XSurfaceCollisionTree
{
	float trans[3];
	float scale[3];
	unsigned int nodeCount;
	XSurfaceCollisionNode *nodes;
	unsigned int leafCount;
	XSurfaceCollisionLeaf *leafs;
};

struct XSurface
{
	unsigned char tileMode;
	bool deformed;
	unsigned short vertCount;
	unsigned short triCount;
	unsigned char zoneHandle;
	unsigned short baseTriIndex;
	unsigned short baseVertIndex;
	unsigned short *triIndices;
	XSurfaceVertexInfo vertInfo;
	GfxPackedVertex *verts0;
	unsigned int vertListCount;
	XRigidVertList *vertList;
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
