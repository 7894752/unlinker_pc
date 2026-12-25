/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef XMODEL_H
#define XMODEL_H

struct DObjAnimMat;
struct Material;
struct PhysConstraints;

#define MAX_LODS 4

struct PhysGeomList;
struct PhysPreset;
struct XSurface;
struct XModelCollSurf_s;

// Per-bone bounds, one 0x28-byte record per bone.
struct XBoneInfo
{
	float bounds[2][3];
	float offset[3];
	float radiusSquared;
};

struct XModelLodInfo
{
	float dist;
	unsigned short numsurfs;
	unsigned short surfIndex;
	unsigned int partBits[4];
	unsigned char lod;
	unsigned char smcIndexPlusOne;
	unsigned char smcAllocBits;
	unsigned char unused;
};

enum XModelLodRampType
{
	XMODEL_LOD_RAMP_RIGID,
	XMODEL_LOD_RAMP_SKINNED,
	XMODEL_LOD_RAMP_COUNT
};

struct XModelStreamInfo
{
	unsigned char reserved;
};

struct XModel
{
	const char *name;
	unsigned char numBones;
	unsigned char numRootBones;
	unsigned char numsurfs;
	unsigned char lodRampType;
	unsigned short *boneNames;
	unsigned char *parentList;
	short *quats;
	float *trans;
	unsigned char *partClassification;
	DObjAnimMat *baseMat;
	XSurface *surfs;
	Material **materialHandles;
	XModelLodInfo lodInfo[MAX_LODS];
	XModelCollSurf_s *collSurfs;
	int numCollSurfs;
	int contents;
	XBoneInfo *boneInfo;
	float radius;
	float mins[3];
	float maxs[3];
	short numLods;
	short collLod;
	XModelStreamInfo streamInfo;
	int memUsage;
	unsigned char flags;
	bool bad;
	PhysPreset *physPreset;
	PhysGeomList *physGeoms;
	PhysGeomList *collmap;
	PhysConstraints *physConstraints;
};

#endif
