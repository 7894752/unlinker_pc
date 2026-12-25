/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef CM_CLIPMAP_H
#define CM_CLIPMAP_H

#include "../universal/q_shared.h"
#include "qfiles.h"

struct cbrushside_t;
struct cLeafBrushNode_s;
struct XModel;

struct CollisionBorder
{
	float distEq[3];
	float zBase;
	float zSlope;
	float start;
	float length;
};

struct CollisionPartition
{
	unsigned char triCount;
	unsigned char borderCount;
	int firstTri;
	CollisionBorder *borders;
};
struct cbrush_t;
struct MapEnts;
struct DynEntityDef;
struct DynEntityPose;
struct DynEntityClient;
struct DynEntityColl;

struct cStaticModelWritable
{
	unsigned short nextModelInWorldSector;
};

struct cStaticModel_s
{
	cStaticModelWritable writable;
	XModel *xmodel;
	float origin[3];
	float invScaledAxis[3][3];
	float absmin[3];
	float absmax[3];
};

struct cNode_t
{
	cplane_s *plane;
	short children[2];
};

struct cLeaf_t
{
	unsigned short firstCollAabbIndex;
	unsigned short collAabbCount;
	int brushContents;
	int terrainContents;
	float mins[3];
	float maxs[3];
	int leafBrushNode;
	short cluster;
};

struct cmodel_t
{
	float mins[3];
	float maxs[3];
	float radius;
	cLeaf_t leaf;
};

struct clipMap_t
{
	const char *name;
	int isInUse;
	int planeCount;
	cplane_s *planes;
	unsigned int numStaticModels;
	cStaticModel_s *staticModelList;
	unsigned int numMaterials;
	dmaterial_t *materials;
	unsigned int numBrushSides;
	cbrushside_t *brushsides;
	unsigned int numBrushEdges;
	unsigned char *brushEdges;
	unsigned int numNodes;
	cNode_t *nodes;
	unsigned int numLeafs;
	cLeaf_t *leafs;
	unsigned int leafbrushNodesCount;
	cLeafBrushNode_s *leafbrushNodes;
	unsigned int numLeafBrushes;
	unsigned short *leafbrushes;
	unsigned int numLeafSurfaces;
	unsigned int *leafsurfaces;
	unsigned int vertCount;
	float (*verts)[3];
	int triCount;
	unsigned short *triIndices;
	unsigned char *triEdgeIsWalkable;
	int borderCount;
	CollisionBorder *borders;
	int partitionCount;
	CollisionPartition *partitions;
	int aabbTreeCount;
	CollisionAabbTree *aabbTrees;
	unsigned int numSubModels;
	cmodel_t *cmodels;
	unsigned short numBrushes;
	cbrush_t *brushes;
	int numClusters;
	int clusterBytes;
	unsigned char *visibility;
	int vised;
	MapEnts *mapEnts;
	cbrush_t *box_brush;
	cmodel_t box_model;
	unsigned short dynEntCount[2];
	DynEntityDef *dynEntDefList[2];
	DynEntityPose *dynEntPoseList[2];
	DynEntityClient *dynEntClientList[2];
	DynEntityColl *dynEntCollList[2];
	unsigned int checksum;
};

#endif
