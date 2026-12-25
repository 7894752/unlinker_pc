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

struct ComWorld
{
	const char *name;
	int isInUse;
	unsigned int primaryLightCount;
	ComPrimaryLight *primaryLights;
};

#endif
