/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef COM_BSP_API_H
#define COM_BSP_API_H

struct ComPrimaryLight
{
	unsigned char type;
	unsigned char canUseShadowMap;
	unsigned char exponent;
	unsigned char unused;
	short primaryLightIndex;
	float color[3];
	float dir[3];
	float origin[3];
	float radius;
	float cosHalfFovOuter;
	float cosHalfFovInner;
	float cosHalfFovExpanded;
	float rotationLimit;
	float translationLimit;
	const char *defName;
};

struct ComWaterCell
{
	short waterheight;
	char flooroffset;
	unsigned char shoredist;
	unsigned char color[4];
};

struct ComBurnableCell
{
	int x;
	int y;
	unsigned char *data;
};

struct ComWaterHeader
{
	int minx;
	int miny;
	int maxx;
	int maxy;
};

struct ComBurnableHeader
{
	int minx;
	int miny;
	int maxx;
	int maxy;
};

struct ComWorld
{
	const char *name;
	int isInUse;
	unsigned int primaryLightCount;
	ComPrimaryLight *primaryLights;
	ComWaterHeader waterHeader;
	unsigned int numWaterCells;
	ComWaterCell *waterCells;
	ComBurnableHeader burnableHeader;
	unsigned int numBurnableCells;
	ComBurnableCell *burnableCells;
};

#endif
