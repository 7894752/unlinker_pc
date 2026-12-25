/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef Q_SHARED_H
#define Q_SHARED_H

typedef int qboolean;
typedef unsigned char byte;
typedef unsigned short ushort;
typedef unsigned int uint;
typedef float vec_t;
typedef float vec2_t[2];
typedef float vec3_t[3];
typedef float vec4_t[4];

#define MAX_QPATH 64

typedef struct cplane_s
{
	vec3_t normal;
	float dist;
	byte type;
	byte signbits;
	byte pad[2];
} cplane_t;

#endif
