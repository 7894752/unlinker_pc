/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MATERIAL_FORMAT_H
#define MATERIAL_FORMAT_H

#include <cstdint>

/*
A file of raw/materials, the output of the asset converter: this header, the texture records, the water records, the constant records,
then the strings. All offsets count from the start of the file.
*/
struct MaterialRaw
{
	uint32_t nameOffset;
	uint32_t refImageNameOffset;
	uint8_t gameFlags;
	uint8_t sortKey;
	uint8_t textureAtlasRowCount;
	uint8_t textureAtlasColumnCount;
	float maxDeformMove;
	uint8_t deformFlags;
	uint8_t usage;
	uint16_t toolFlags;
	uint32_t locale;
	uint16_t autoTexScaleWidth;
	uint16_t autoTexScaleHeight;
	float tessSize;
	uint32_t surfaceFlags;
	uint32_t contents;
	uint32_t refStateBits[2];
	uint16_t textureCount;
	uint16_t constantCount;
	uint32_t techSetNameOffset;
	uint32_t textureTableOffset;
	uint32_t constantTableOffset;
};

// Materials with these sort keys lie on another surface. In the original files they have a polygon offset.
constexpr bool IsDecalSortKey( uint8_t sortKey )
{
#ifdef GAME_COD4
	return ( sortKey >= 9 && sortKey <= 15 ) || ( sortKey >= 29 && sortKey <= 31 );
#else
	return sortKey == 12 || sortKey == 17 || sortKey == 30 || sortKey == 31;
#endif
}

struct MaterialTextureDefRaw
{
	uint32_t nameOffset;
	uint8_t samplerState;
	uint8_t semantic;
	uint16_t pad;
	uint32_t imageOffset;	// image name, or the MaterialWaterDef of a water map
};

struct MaterialWaterDef
{
	int32_t textureWidth;
	float horizontalWorldLength;
	float verticalWorldLength;
	float amplitude;
	float windSpeed;
	float windDirection[2];
	uint32_t mapNameOffset;	// always 0
};

struct MaterialConstantDefRaw
{
	uint32_t nameOffset;
	float literal[4];
};

static_assert( sizeof( MaterialRaw ) == 64 && sizeof( MaterialTextureDefRaw ) == 12 && sizeof( MaterialWaterDef ) == 32 && sizeof( MaterialConstantDefRaw ) == 20 );

// MaterialRaw::gameFlags and MaterialInfo::gameFlags
enum : uint8_t
{
	MTL_GAMEFLAG_FORCE_CASTS_SHADOW = 0x01,	// World at War
	MTL_GAMEFLAG_LIGHTMAP = 0x02,
	MTL_GAMEFLAG_NOMARKS = 0x04,
	MTL_GAMEFLAG_SKY = 0x08,
	MTL_GAMEFLAG_REFLECTION_PROBE = 0x10,
	MTL_GAMEFLAG_HDR_PORTAL = 0x20,
	MTL_GAMEFLAG_CASTS_SHADOW = 0x40,
	MTL_GAMEFLAG_WATER = 0x80,				// World at War
};

// MaterialRaw::toolFlags
enum : uint16_t
{
	MTL_TOOLFLAG_BLEND_OPAQUE = 0x10,
	MTL_TOOLFLAG_BLEND_ALPHA = 0x20,
	MTL_TOOLFLAG_BLEND_GT0 = 0x30,
	MTL_TOOLFLAG_BLEND_GE128 = 0x40,
	MTL_TOOLFLAG_BLEND_LT128 = 0x50,
	MTL_TOOLFLAG_BLEND_ADD = 0x60,
	MTL_TOOLFLAG_BLEND_MULTIPLY = 0x70,
	MTL_TOOLFLAG_CLAMP = 0x80,
	MTL_TOOLFLAG_FOR_MODEL = 0x200,
	MTL_TOOLFLAG_FOR_WORLD = 0x800,
	MTL_TOOLFLAG_HAS_EDITOR_MATERIAL = 0x1000,	// the map editor shows the material "<name>_editor"
};

enum : uint8_t
{
	SAMPLER_MIPMAP_NEAREST = 0x08,
	SAMPLER_MIPMAP_LINEAR = 0x10,
	SAMPLER_MIPMAP_MASK = 0x18,
	SAMPLER_CLAMP_MASK = 0xE0,
};

// first word of the state bits
enum : uint32_t
{
	GFXS0_SRCBLEND_RGB_MASK = 0x0000000F,
	GFXS0_DSTBLEND_RGB_MASK = 0x000000F0,
	GFXS0_BLENDOP_RGB_MASK = 0x00000700,
	GFXS0_BLEND_RGB_MASK = 0x000007FF,
	GFXS0_ATEST_DISABLE = 0x00000800,
	GFXS0_ATEST_GT_0 = 0x00001000,
	GFXS0_ATEST_LT_128 = 0x00002000,
	GFXS0_ATEST_GE_128 = 0x00003000,
	GFXS0_ATEST_MASK = 0x00003800,			// with the bit that turns the test off
	GFXS0_CULL_NONE = 0x00004000,
	GFXS0_CULL_BACK = 0x00008000,
	GFXS0_CULL_FRONT = 0x0000C000,
	GFXS0_CULL_MASK = 0x0000C000,
	GFXS0_SRCBLEND_ALPHA_MASK = 0x000F0000,
	GFXS0_DSTBLEND_ALPHA_MASK = 0x00F00000,
	GFXS0_BLENDOP_ALPHA_MASK = 0x07000000,
	GFXS0_COLORWRITE_RGB = 0x08000000,
	GFXS0_COLORWRITE_ALPHA = 0x10000000,
	GFXS0_POLYMODE_LINE = 0x80000000,
};

enum : uint32_t
{
	GFXS_BLENDOP_DISABLE = 0,
	GFXS_BLENDOP_ADD = 1,

	GFXS_BLEND_ZERO = 1,
	GFXS_BLEND_ONE = 2,
	GFXS_BLEND_SRCCOLOR = 3,
	GFXS_BLEND_SRCALPHA = 5,
	GFXS_BLEND_INVSRCALPHA = 6,
	GFXS_BLEND_INVDESTCOLOR = 10,
};

constexpr uint32_t BlendRgb( uint32_t op, uint32_t src, uint32_t dst )
{
	return op << 8 | dst << 4 | src;
}

#ifdef GAME_COD5
// Material::stateFlags
enum : uint8_t
{
	MTL_STATE_FLAG_DECAL = 0x04,
	MTL_STATE_FLAG_WRITES_DEPTH = 0x08,
};
#endif

// second word of the state bits
enum : uint32_t
{
	GFXS1_DEPTHWRITE = 0x00000001,
	GFXS1_DEPTHTEST_ALWAYS = 0x00000000,
	GFXS1_DEPTHTEST_DISABLE = 0x00000002,
	GFXS1_DEPTHTEST_LESS = 0x00000004,
	GFXS1_DEPTHTEST_EQUAL = 0x00000008,
	GFXS1_DEPTHTEST_LESSEQUAL = 0x0000000C,
	GFXS1_DEPTHTEST_MASK = 0x0000000E,		// with the bit that turns the test off
	GFXS1_POLYGON_OFFSET_1 = 0x00000010,
	GFXS1_POLYGON_OFFSET_2 = 0x00000020,
	GFXS1_POLYGON_OFFSET_SHADOWMAP = 0x00000030,
	GFXS1_POLYGON_OFFSET_MASK = 0x00000030,
	GFXS1_STENCIL_MASK = 0x000000C0,
	GFXS1_STENCIL_BACK_MASK = 0xFFF00000,
};

#endif
