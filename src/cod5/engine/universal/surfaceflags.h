/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef SURFACEFLAGS_H
#define SURFACEFLAGS_H

// surface flags; bits 20 to 24 are the type of the surface
#define SURF_NODAMAGE               0x00000001
#define SURF_SLICK                  0x00000002
#define SURF_SKY                    0x00000004
#define SURF_LADDER                 0x00000008
#define SURF_NOIMPACT               0x00000010
#define SURF_NOMARKS                0x00000020
#define SURF_HDRPORTAL              0x00000040
#define SURF_NODRAW                 0x00000080
#define SURF_NOPENETRATE            0x00000100
#define SURF_NOLIGHTMAP             0x00000400
#define SURF_NOSTEPS                0x00002000
#define SURF_NONSOLID               0x00004000
#define SURF_NODLIGHT               0x00020000
#define SURF_NOCASTSHADOW           0x00040000
#define SURF_ONLYCASTSHADOW         0x00080000
#define SURF_MANTLEON               0x02000000
#define SURF_MANTLEOVER             0x04000000
#define SURF_MOUNT                  0x08000000
#define SURF_PORTAL                 0x80000000

#define SURF_TYPE_SHIFT             20
#define SURF_TYPE_MASK              0x01F00000
#define SURF_TYPEINDEX( flags )     ( ( (flags) & SURF_TYPE_MASK ) >> SURF_TYPE_SHIFT )

#define SURF_TYPE_DEFAULT           0
#define SURF_TYPE_BARK              1
#define SURF_TYPE_BRICK             2
#define SURF_TYPE_CARPET            3
#define SURF_TYPE_CLOTH             4
#define SURF_TYPE_CONCRETE          5
#define SURF_TYPE_DIRT              6
#define SURF_TYPE_FLESH             7
#define SURF_TYPE_FOLIAGE           8
#define SURF_TYPE_GLASS             9
#define SURF_TYPE_GRASS             10
#define SURF_TYPE_GRAVEL            11
#define SURF_TYPE_ICE               12
#define SURF_TYPE_METAL             13
#define SURF_TYPE_MUD               14
#define SURF_TYPE_PAPER             15
#define SURF_TYPE_PLASTER           16
#define SURF_TYPE_ROCK              17
#define SURF_TYPE_SAND              18
#define SURF_TYPE_SNOW              19
#define SURF_TYPE_WATER             20
#define SURF_TYPE_WOOD              21
#define SURF_TYPE_ASPHALT           22
#define SURF_TYPE_CERAMIC           23
#define SURF_TYPE_PLASTIC           24
#define SURF_TYPE_RUBBER            25
#define SURF_TYPE_CUSHION           26
#define SURF_TYPE_FRUIT             27
#define SURF_TYPE_PAINTED_METAL     28
#define SURF_TYPE_PLAYER            29
#define SURF_TYPE_TALL_GRASS        30
#define SURF_TYPECOUNT              31

// contents of a brush
#define CONTENTS_SOLID              0x00000001
#define CONTENTS_FOLIAGE            0x00000002
#define CONTENTS_NONCOLLIDING       0x00000004
#define CONTENTS_GLASS              0x00000010
#define CONTENTS_WATER              0x00000020
#define CONTENTS_CANSHOOTCLIP       0x00000040
#define CONTENTS_MISSILECLIP        0x00000080
#define CONTENTS_VEHICLECLIP        0x00000200
#define CONTENTS_ITEMCLIP           0x00000400
#define CONTENTS_SKY                0x00000800
#define CONTENTS_AI_NOSIGHT         0x00001000
#define CONTENTS_CLIPSHOT           0x00002000
#define CONTENTS_PLAYERCLIP         0x00010000
#define CONTENTS_MONSTERCLIP        0x00020000
#define CONTENTS_MANTLE             0x01000000
#define CONTENTS_DETAIL             0x08000000
#define CONTENTS_STRUCTURAL         0x10000000
#define CONTENTS_TRANSLUCENT        0x20000000
#define CONTENTS_NODROP             0x80000000

#endif
