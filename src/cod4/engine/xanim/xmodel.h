/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef XMODEL_H
#define XMODEL_H

#include "xanim_public.h"

struct Material;
struct XSurface;

#define MAX_LODS 4

struct PhysPreset;
struct PhysGeomList;
struct XModelHighMipBounds;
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
    int partBits[4];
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
    XModelHighMipBounds *highMipBounds;
};
struct XModelCollTri_s
{
    float plane[4], svec[4], tvec[4];
};
struct XModelCollSurf_s
{
    XModelCollTri_s *collTris;
    int numCollTris;
    float mins[3], maxs[3];
    int boneIdx, contents, surfFlags;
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
    float mins[3], maxs[3];
    short numLods;
    short collLod;
    XModelStreamInfo streamInfo;
    int memUsage;
    unsigned char flags;
    bool bad;
    PhysPreset *physPreset;
    PhysGeomList *physGeoms;
};

#endif
