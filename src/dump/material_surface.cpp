/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "material_surface.h"
#include "material_format.h"
#include "material_info.h"
#include "technique_name.h"

#include <algorithm>
#include <bit>

namespace
{
	// lines of deffiles/materials/usage.txt
	enum MaterialUsage : uint8_t
	{
		USAGE_TOOLS = 2,
#ifdef GAME_COD4
		USAGE_FLOOR = 4,
		USAGE_INTERIOR_WALL = 7,
		USAGE_EXTERIOR_WALL = 9,
		USAGE_EXTERIOR_TRIM = 10,
		USAGE_WINDOW = 11,
		USAGE_SIGN = 13,
		USAGE_FOLIAGE = 19,
		USAGE_GROUND = 20,
		USAGE_LIQUID = 21,
		USAGE_ROCK = 23,
		USAGE_SKY = 24,
#else
		USAGE_INTERIOR_WALL = 3,
		USAGE_EXTERIOR_WALL = 5,
		USAGE_EXTERIOR_TRIM = 6,
		USAGE_GROUND = 9,
		USAGE_FLOOR = 10,
		USAGE_WINDOW = 13,
		USAGE_SIGN = 21,
		USAGE_FOLIAGE = 24,
		USAGE_ROCK = 25,
		USAGE_LIQUID = 26,
		USAGE_SKY = 27,
#endif
	};

	// lines of deffiles/materials/locale.txt
	enum MaterialLocale : uint32_t
	{
		LOCALE_TEST = 0x2,
		LOCALE_TOOLS = 0x4,
		LOCALE_DECAL = 0x8,
	};

	// The asset converter or the linker turns these surface flags into game flags of the material
	struct SurfaceGameFlag
	{
		uint32_t surfaceFlag;
		uint8_t gameFlag;
		bool isShadow = false;	// says nothing in a material that cannot cast a shadow
	};

	constexpr SurfaceGameFlag SURFACE_GAME_FLAGS[] =
	{
		{ SURF_NOMARKS, MTL_GAMEFLAG_NOMARKS },
		{ SURF_SKY, MTL_GAMEFLAG_SKY },
		{ SURF_HDRPORTAL, MTL_GAMEFLAG_HDR_PORTAL },
#ifdef GAME_COD5
		{ SURF_NOPENETRATE, MTL_GAMEFLAG_WATER },
		{ SURF_ONLYCASTSHADOW, MTL_GAMEFLAG_FORCE_CASTS_SHADOW, true },
#endif
	};

	uint32_t SurfaceTypeIndex( const Material &material )
	{
		return material.info.surfaceTypeBits ? std::countr_zero( material.info.surfaceTypeBits ) + 1 : 0;
	}

	bool CanCastShadow( const Material &material )
	{
		return material.stateBitsEntry[TECHNIQUE_BUILD_SHADOWMAP_DEPTH] != 255 && !( material.stateFlags & MTL_STATE_FLAG_DECAL );
	}

	struct SurfaceFlags
	{
		uint32_t known = 0;		// the flags that can be read from the material, set or not
		uint32_t set = 0;
	};

	// What the materials made from one raw file still show of its surface flags
	SurfaceFlags ReadSurfaceFlags( const std::vector< const Material * > &variants )
	{
		SurfaceFlags flags = { SURF_TYPE_MASK, SurfaceTypeIndex( *variants.front() ) << SURF_TYPE_SHIFT & SURF_TYPE_MASK };
		const auto add = [&flags]( uint32_t flag, bool isSet ) {
			flags.known |= flag;
			if ( isSet )
				flags.set |= flag;
		};
		for ( const Material *material : variants )
		{
			const uint8_t gameFlags = material->info.gameFlags;
			const bool canCastShadow = CanCastShadow( *material );
			for ( const SurfaceGameFlag &entry : SURFACE_GAME_FLAGS )
			{
				if ( !entry.isShadow || canCastShadow )
					add( entry.surfaceFlag, gameFlags & entry.gameFlag );
			}
			// The linker gives every material a shadow that can cast one, except when this flag is set
			if ( canCastShadow )
				add( SURF_NOCASTSHADOW, !( gameFlags & MTL_GAMEFLAG_CASTS_SHADOW ) );
		}
		return flags;
	}

	// The linker does not keep these flags, but all original materials with these technique sets have them
	uint32_t UsualSurfaceFlags( std::string_view techSet )
	{
		if ( IsTechniqueSetKind( techSet, "sky" ) )
			return SURF_NOIMPACT;
		if ( IsTechniqueSetKind( techSet, "water" ) )
			return SURF_NODLIGHT;
#ifdef GAME_COD5
		if ( IsTechniqueSetKind( techSet, "ambient" ) || IsTechniqueSetKind( techSet, "treecanopy" ) )
			return SURF_NOIMPACT;
#endif
		return 0;
	}

	uint32_t UsualContents( uint32_t surfaceFlags, std::string_view techSet )
	{
		if ( IsTechniqueSetKind( techSet, "sky" ) )
			return CONTENTS_SKY;
		if ( IsTechniqueSetKind( techSet, "water" ) )
			return CONTENTS_WATER | CONTENTS_DETAIL;
		switch ( SURF_TYPEINDEX( surfaceFlags ) )
		{
		case SURF_TYPE_FOLIAGE:
			return CONTENTS_FOLIAGE;
		case SURF_TYPE_GLASS:
			return CONTENTS_GLASS;
		case SURF_TYPE_WATER:
			return CONTENTS_WATER;
		}
		return CONTENTS_SOLID;
	}

	// Most decals of World at War do not collide with anything.
	uint32_t AddNonColliding( uint32_t contents, const Material &material )
	{
#ifdef GAME_COD5
		const bool isDecal = IsDecalSortKey( material.info.sortKey ) && Contains( RawMaterialName( material ), "decal" );
		if ( isDecal && contents != CONTENTS_GLASS )
			return ( contents & ~CONTENTS_SOLID ) | CONTENTS_NONCOLLIDING;
#endif
		return contents;
	}

	// what most of the original materials with this type of surface have
	MaterialUsage UsageOfSurface( uint32_t surfaceType )
	{
		switch ( surfaceType )
		{
		case SURF_TYPE_CARPET:
		case SURF_TYPE_CERAMIC:
		case SURF_TYPE_RUBBER:
			return USAGE_FLOOR;
		case SURF_TYPE_DIRT:
		case SURF_TYPE_GRASS:
		case SURF_TYPE_GRAVEL:
		case SURF_TYPE_ICE:
		case SURF_TYPE_MUD:
		case SURF_TYPE_SAND:
		case SURF_TYPE_SNOW:
		case SURF_TYPE_ASPHALT:
			return USAGE_GROUND;
		case SURF_TYPE_CLOTH:
		case SURF_TYPE_METAL:
			return USAGE_EXTERIOR_TRIM;
		case SURF_TYPE_PAPER:
		case SURF_TYPE_PLASTER:
			return USAGE_INTERIOR_WALL;
		case SURF_TYPE_FOLIAGE:
			return USAGE_FOLIAGE;
		case SURF_TYPE_GLASS:
			return USAGE_WINDOW;
		case SURF_TYPE_ROCK:
			return USAGE_ROCK;
		case SURF_TYPE_WATER:
			return USAGE_LIQUID;
		}
		return USAGE_EXTERIOR_WALL;
	}
}

uint8_t GameFlagsOfSurface( uint32_t surfaceFlags )
{
	uint8_t gameFlags = surfaceFlags & SURF_NOCASTSHADOW ? 0 : MTL_GAMEFLAG_CASTS_SHADOW;
	for ( const SurfaceGameFlag &entry : SURFACE_GAME_FLAGS )
	{
		if ( surfaceFlags & entry.surfaceFlag )
			gameFlags |= entry.gameFlag;
	}
	return gameFlags;
}

MaterialSurface RestoreSurface( const std::vector< const Material * > &variants, std::string_view techSet, const dmaterial_t *mapMaterial )
{
	const Material &material = *variants.front();
	const SurfaceFlags flags = ReadSurfaceFlags( variants );
	if ( !mapMaterial )
	{
		const uint32_t surfaceFlags = flags.set | UsualSurfaceFlags( techSet );
		return { surfaceFlags, AddNonColliding( UsualContents( surfaceFlags, techSet ), material ) };
	}

	// The map can be older than the material: a changed material file gets into the fastfile without a new run of the map compiler
	const uint32_t surfaceFlags = flags.set | ( mapMaterial->surfaceFlags & ~flags.known );
	// The map compiler adds the detail flag of the brush and removes the flag of surfaces that nothing collides with
	const uint32_t contents = mapMaterial->contentFlags & ~( CONTENTS_DETAIL | CONTENTS_STRUCTURAL );
	if ( contents == 0 )
		return { surfaceFlags, CONTENTS_NONCOLLIDING };
	if ( contents == CONTENTS_SOLID || contents & CONTENTS_WATER )
		return { surfaceFlags, UsualContents( surfaceFlags, techSet ) };
	return { surfaceFlags, AddNonColliding( contents, material ) };
}

EditorGroups UsualEditorGroups( uint32_t surfaceFlags, uint8_t sortKey, std::string_view techSet )
{
	if ( IsTechniqueSetKind( techSet, "tools" ) )
		return { USAGE_TOOLS, LOCALE_TOOLS };
	if ( IsTechniqueSetKind( techSet, "sky" ) )
		return { USAGE_SKY, LOCALE_TEST };
	if ( IsDecalSortKey( sortKey ) )
		return { USAGE_SIGN, LOCALE_TEST | LOCALE_DECAL };
	return { UsageOfSurface( SURF_TYPEINDEX( surfaceFlags ) ), LOCALE_TEST };
}
