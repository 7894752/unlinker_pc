/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef QFILES_H
#define QFILES_H

#include "../universal/q_shared.h"

/*
==============================================================================

  .d3dbsp file format

==============================================================================
*/

#define BSP_IDENT	(('P'<<24)+('S'<<16)+('B'<<8)+'I')
		// little-endian "IBSP"

#define BSP_VERSION			31

enum LumpType {
	LUMP_MATERIALS = 0, LUMP_LIGHTBYTES = 1,
	LUMP_LIGHTGRIDENTRIES = 2, LUMP_LIGHTGRIDCOLORS = 3,
	LUMP_PLANES = 4, LUMP_BRUSHSIDES = 5, LUMP_BRUSHSIDEEDGECOUNTS = 6,
	LUMP_BRUSHEDGES = 7, LUMP_BRUSHES = 8, LUMP_TRIANGLES = 9,
	LUMP_DRAWVERTS = 10, LUMP_DRAWINDICES = 11, LUMP_CULLGROUPS = 12,
	LUMP_CULLGROUPINDICES = 13, LUMP_OBSOLETE_1 = 14, LUMP_OBSOLETE_2 = 15,
	LUMP_OBSOLETE_3 = 16, LUMP_OBSOLETE_4 = 17, LUMP_OBSOLETE_5 = 18,
	LUMP_PORTALVERTS = 19, LUMP_OBSOLETE_6 = 20, LUMP_UINDS = 21,
	LUMP_BRUSHVERTSCOUNTS = 22, LUMP_BRUSHVERTS = 23,
	LUMP_AABBTREES = 24, LUMP_CELLS = 25, LUMP_PORTALS = 26,
	LUMP_NODES = 27, LUMP_LEAFS = 28, LUMP_LEAFBRUSHES = 29,
	LUMP_LEAFSURFACES = 30, LUMP_COLLISIONVERTS = 31, LUMP_COLLISIONTRIS = 32,
	LUMP_COLLISIONEDGEWALKABLE = 33, LUMP_COLLISIONBORDERS = 34,
	LUMP_COLLISIONPARTITIONS = 35, LUMP_COLLISIONAABBS = 36,
	LUMP_MODELS = 37, LUMP_VISIBILITY = 38, LUMP_ENTITIES = 39,
	LUMP_PATHCONNECTIONS = 40, LUMP_REFLECTION_PROBES = 41,
	LUMP_VERTEX_LAYER_DATA = 42, LUMP_PRIMARY_LIGHTS = 43,
	LUMP_LIGHTGRIDHEADER = 44, LUMP_LIGHTGRIDROWS = 45, LUMP_OBSOLETE_10 = 46,
	LUMP_UNLAYERED_TRIANGLES = 47, LUMP_UNLAYERED_DRAWVERTS = 48,
	LUMP_UNLAYERED_DRAWINDICES = 49, LUMP_UNLAYERED_CULLGROUPS = 50,
	LUMP_UNLAYERED_AABBTREES = 51, LUMP_WATERHEADER = 52,
	LUMP_WATERCELLS = 53, LUMP_WATERCELLDATA = 54,
	LUMP_BURNABLEHEADER = 55, LUMP_BURNABLECELLS = 56,
	LUMP_BURNABLECELLDATA = 57, LUMP_SIMPLELIGHTMAPBYTES = 58,
	LUMP_LODCHAINS = 59, LUMP_LODINFOS = 60, LUMP_LODSURFACES = 61,
	LUMP_LIGHTREGIONS = 62, LUMP_LIGHTREGION_HULLS = 63,
	LUMP_LIGHTREGION_AXES = 64, LUMP_WIILIGHTGRID = 65,
	LUMP_LIGHTGRID2D_LIGHTS = 66, LUMP_LIGHTGRID2D_INDICES = 67,
	LUMP_LIGHTGRID2D_POINTS = 68, LUMP_LIGHTGRID2D_CELLS = 69,
	LUMP_LIGHT_CORONAS = 70,
};

#define BSP_CHUNK_LIMIT 100

struct BspLump {
	LumpType type;
	unsigned int length;
};

struct BspHeader {
	unsigned int ident;
	unsigned int version;
	unsigned int chunkCount;
	BspLump chunks[BSP_CHUNK_LIMIT];
};

struct DiskModel {
	float mins[3], maxs[3];
	unsigned short firstTriSoup[2], triSoupCount[2];
	unsigned int firstSurface, numSurfaces, firstBrush, numBrushes;
};

struct DiskTriangleSoup {
	unsigned short materialIndex;
	byte lightmapIndex, reflectionProbeIndex, primaryLightIndex;
	bool hasPrimaryLightConflict, castsSunShadow;
	short castsShadow;
	unsigned int firstVertexLayerData, firstVertex;
	unsigned short vertexCount, indexCount;
	int firstIndex;
};

struct DiskLeaf {
	unsigned int cluster, firstCollAabbIndex, collAabbCount;
	unsigned int firstLeafBrush, leafBrushCount, cellIndex;
};

struct DiskWaterHeader {
	int minx, miny, maxx, maxy;
	unsigned short materialIndex;
};

struct DiskWaterCell {
	short waterheight;
	char flooroffset;
	byte shoreDist;
	byte color[4];
};

struct DiskBurnableHeader {
	int minx, miny, maxx, maxy;
};

struct DiskBurnableSample {
	byte state;

	DiskBurnableSample() : state( 0 ) {
	}
};

struct DiskBurnableCell {
	int x, y;
	DiskBurnableSample data;
	int dataIndex;
};

struct DiskBurnableBlock {
	DiskBurnableSample data[32];
};

struct DiskLodChain {
	float origin[3];
	float lastDist;
	unsigned int firstLodInfo;
	unsigned short lodInfoCount;
};

struct DiskLodInfo {
	float dist;
	unsigned int firstSurf;
	unsigned short surfCount;
};

struct DiskGfxLightCorona {
	float origin[3];
	float radius;
	float color[3];
	float intensity;
};

struct GfxLightGridEntry {
	unsigned short colorsIndex;
	byte primaryLightIndex, needsTrace;
};

struct GfxLightGridColors {
	byte rgb[56][3];
};

enum GfxLightType {
	GFX_LIGHT_TYPE_NONE = 0,
	GFX_LIGHT_TYPE_DIR = 1,
	GFX_LIGHT_TYPE_SPOT = 2,
	GFX_LIGHT_TYPE_OMNI = 3
};

struct DiskPrimaryLight {
	byte type, canUseShadowMap;
	short cullDist;
	signed char priority;
	byte unused1[3];
	float color[3], dir[3], origin[3];
	float radius, cosHalfFovOuter, cosHalfFovInner;
	int exponent;
	float rotationLimit, translationLimit;
	char defName[MAX_QPATH];
};

struct DiskLightRegionHull {
	float kdopMidPoint[9], kdopHalfSize[9];
	unsigned int axisCount;
};

struct DiskLightRegionAxis {
	float dir[3], midPoint, halfSize;
};

struct DiskReflectionProbe {
	float origin[3];
	char name[MAX_QPATH];
	byte pixels[131064];
};

typedef struct dmaterial_t {
	char		material[MAX_QPATH];
	int			surfaceFlags;
	int			contentFlags;
} dmaterial_t;

// planes x^1 is always the opposite of plane x

typedef struct {
	float		normal[3];
	float		dist;
} dplane_t;

typedef struct {
	int			planeNum;
	int			children[2];	// negative numbers are -(leafs+1), not nodes
	int			mins[3];		// for frustum culling
	int			maxs[3];
} dnode_t;

typedef union {
	int			planeNum;
	float		planeDist;
} dbrushsidePlane_t;

typedef struct {
	dbrushsidePlane_t u;		// axial sides store distance; others store plane index
	int			shaderNum;
} dbrushside_t;

typedef struct {
	short		numSides;
	short		materialNum;		// the shader that determines the contents flags
} dbrush_t;

typedef struct {
	vec3_t			xyz;
	vec3_t			normal;
	unsigned char	color[4];
	vec2_t			texCoord;
	vec2_t			lmapCoord;
	vec3_t			tangent;
	vec3_t			binormal;
} DiskGfxVertex;

typedef struct {
	vec3_t		mins;
	vec3_t		maxs;
	int			firstSurface;
	int			surfaceCount;
} DiskGfxCullGroup;

typedef struct {
	int			firstSurface;
	unsigned int surfaceCount;
	int			childCount;
} DiskGfxAabbTree;

typedef struct {
	vec3_t		mins;
	vec3_t		maxs;
	unsigned short aabbTreeIndex[2];
	int			firstPortal;
	int			portalCount;
	int			firstCullGroup;
	int			cullGroupCount;
	byte		reflectionProbeCount;
	byte		reflectionProbes[64];
} DiskGfxCell;

typedef struct {
	int			planeIndex;
	int			cellIndex;
	int			firstPortalVertex;
	int			portalVertexCount;
} DiskGfxPortal;

typedef struct {
	float		distEq[3];
	float		zBase;
	float		zSlope;
	float		start;
	float		length;
} dcollisionBorder_t;

typedef struct {
	unsigned short	checkStamp;
	unsigned char	triCount;
	unsigned char	borderCount;
	int				firstTri;
	int				firstBorder;
	int				nuinds;
	int				fuind;
} dcollisionPartition_t;

typedef union CollisionAabbTreeIndex {
	int			firstChildIndex;
	int			partitionIndex;
} CollisionAabbTreeIndex;

typedef struct CollisionAabbTree {
	float		origin[3];
	unsigned short	materialIndex;
	unsigned short	childCount;
	float		halfSize[3];
	CollisionAabbTreeIndex	u;
} CollisionAabbTree;

#endif
