/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef FX_SHARED_H
#define FX_SHARED_H

struct FxEffectDef;
struct Material;
struct XModel;

enum FxElemType
{
	FX_ELEM_TYPE_SPRITE_BILLBOARD = 0,
	FX_ELEM_TYPE_SPRITE_ORIENTED = 1,
	FX_ELEM_TYPE_TAIL = 2,
	FX_ELEM_TYPE_LINE = 3,
	FX_ELEM_TYPE_TRAIL = 4,
	FX_ELEM_TYPE_CLOUD = 5,
	FX_ELEM_TYPE_MODEL = 6,
	FX_ELEM_TYPE_OMNI_LIGHT = 7,
	FX_ELEM_TYPE_SPOT_LIGHT = 8,
	FX_ELEM_TYPE_SOUND = 9,
	FX_ELEM_TYPE_DECAL = 10,
	FX_ELEM_TYPE_RUNNER = 11,
	FX_ELEM_TYPE_COUNT = 12
};

enum FxFlagType
{
	FX_FLAG_TYPE_EDITOR = 0,
	FX_FLAG_TYPE_RUNTIME = 1,
	FX_FLAG_TYPE_ATLAS = 2,
	FX_FLAG_TYPE_COUNT = 3
};

struct FxFloatRange
{
	float base;
	float amplitude;
};

struct FxIntRange
{
	int base;
	int amplitude;
};

struct FxSpawnDefLooping
{
	int intervalMsec;
	int count;
};

struct FxSpawnDefOneShot
{
	FxIntRange count;
};

union FxSpawnDef
{
	FxSpawnDefLooping looping;
	FxSpawnDefOneShot oneShot;
};

struct FxElemAtlas
{
	unsigned char behavior;
	unsigned char index;
	unsigned char fps;
	unsigned char loopCount;
	unsigned char colIndexBits;
	unsigned char rowIndexBits;
	short entryCount;
};

struct FxElemVec3Range
{
	float base[3];
	float amplitude[3];
};

struct FxElemVelStateInFrame
{
	FxElemVec3Range velocity;
	FxElemVec3Range totalDelta;
};

struct FxElemVelStateSample
{
	FxElemVelStateInFrame local;
	FxElemVelStateInFrame world;
};

struct FxElemVisualState
{
	unsigned char color[4];
	float rotationDelta;
	float rotationTotal;
	float size[2];
	float scale;
};

struct FxElemVisStateSample
{
	FxElemVisualState base;
	FxElemVisualState amplitude;
};

union FxEffectDefRef
{
	const FxEffectDef *handle;
	const char *name;
};

union FxElemVisuals
{
	const void *anonymous;
	Material *material;
	XModel *model;
	FxEffectDefRef effectDef;
	const char *soundName;
};

struct FxElemMarkVisuals
{
	Material *materials[2];
};

union FxElemDefVisuals
{
	FxElemMarkVisuals *markArray;
	FxElemVisuals *array;
	FxElemVisuals instance;
};

struct FxTrailVertex
{
	float pos[2];
	float normal[2];
	float texCoord;
};

struct FxTrailDef
{
	int scrollTimeMsec;
	int repeatDist;
	int splitDist;
	int vertCount;
	FxTrailVertex *verts;
	int indCount;
	unsigned short *inds;
};

struct FxElemDef
{
	int flags;
	FxSpawnDef spawn;
	FxFloatRange spawnRange;
	FxFloatRange fadeInRange;
	FxFloatRange fadeOutRange;
	float spawnFrustumCullRadius;
	FxIntRange spawnDelayMsec;
	FxIntRange lifeSpanMsec;
	FxFloatRange spawnOrigin[3];
	FxFloatRange spawnOffsetRadius;
	FxFloatRange spawnOffsetHeight;
	FxFloatRange spawnAngles[3];
	FxFloatRange angularVelocity[3];
	FxFloatRange initialRotation;
	FxFloatRange gravity;
	FxFloatRange reflectionFactor;
	FxElemAtlas atlas;
	float windInfluence;
	unsigned char elemType;
	unsigned char visualCount;
	unsigned char velIntervalCount;
	unsigned char visStateIntervalCount;
	FxElemVelStateSample *velSamples;
	FxElemVisStateSample *visSamples;
	FxElemDefVisuals visuals;
	float collMins[3];
	float collMaxs[3];
	FxEffectDefRef effectOnImpact;
	FxEffectDefRef effectOnDeath;
	FxEffectDefRef effectEmitted;
	FxFloatRange emitDist;
	FxFloatRange emitDistVariance;
	FxTrailDef *trailDef;
	unsigned char sortOrder;
	unsigned char lightingFrac;
	unsigned char useItemClip;
	unsigned char unused[1];
};

struct FxEffectDef
{
	const char *name;
	int flags;
	int totalSize;
	int msecLoopingLife;
	int elemDefCountLooping;
	int elemDefCountOneShot;
	int elemDefCountEmission;
	unsigned char efPriority;
	unsigned char reserved[3];
	FxElemDef *elemDefs;
};

#endif
