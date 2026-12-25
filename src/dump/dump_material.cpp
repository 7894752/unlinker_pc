/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "binary_util.h"
#include "material_file.h"
#include "material_info.h"
#include "material_surface.h"
#include "material_zone.h"
#include "technique_name.h"
#include "core/dump.h"
#include "core/text.h"

#include <algorithm>

namespace
{
	// Size of a color map from another fastfile. The map editor takes the usual scale of a texture from it, 0 would leave the material without one.
	constexpr uint16_t UNKNOWN_IMAGE_SIZE = 256;

	const Material *FindWorldVariant( const std::vector< const Material * > &variants )
	{
		const auto found = std::find_if( variants.begin(), variants.end(), IsWorldMaterial );
		return found == variants.end() ? nullptr : *found;
	}

	uint8_t RestoreGameFlags( const std::vector< const Material * > &variants, std::string_view techSet )
	{
		uint8_t flags = variants.front()->info.gameFlags & ( MTL_GAMEFLAG_NOMARKS | MTL_GAMEFLAG_SKY | MTL_GAMEFLAG_REFLECTION_PROBE | MTL_GAMEFLAG_HDR_PORTAL );
		// The linker takes this flag away from all materials but those of the world
		if ( const Material *world = FindWorldVariant( variants ) )
			return flags | ( world->info.gameFlags & MTL_GAMEFLAG_LIGHTMAP );
		bool isLit = IsTechniqueSetKind( techSet, "l" );
#ifdef GAME_COD5
		isLit |= IsTechniqueSetKind( techSet, "ambient" );
#endif
		return isLit ? flags | MTL_GAMEFLAG_LIGHTMAP : flags;
	}

	// The linker gives the color and normal maps of opaque world materials smooth mip maps, whatever the raw file says; the original files have NEAREST
	uint8_t RestoreSamplerState( const Material &material, const MaterialTextureDef &texture )
	{
		constexpr uint8_t SORT_KEY_OPAQUE = 4;
		const bool isChanged = material.info.sortKey == SORT_KEY_OPAQUE && IsWorldMaterial( &material ) && ( texture.semantic == TS_COLOR_MAP || texture.semantic == TS_NORMAL_MAP );
		if ( isChanged && ( texture.samplerState & SAMPLER_MIPMAP_MASK ) == SAMPLER_MIPMAP_LINEAR )
			return ( texture.samplerState & ~SAMPLER_MIPMAP_MASK ) | SAMPLER_MIPMAP_NEAREST;
		return texture.samplerState;
	}

	MaterialWaterDef RestoreWater( const water_t &water )
	{
		return { water.M, water.Lx, water.Lz, water.amplitude, water.windvel, { water.winddir[0], water.winddir[1] }, 0 };
	}

	std::string RestoreName( uint32_t hash, std::string_view start, std::string_view end, const char *kind, MaterialZone &zone, DumpContext &context )
	{
		const std::string &name = zone.Names().Find( hash, start, end );
		if ( !zone.Names().IsKnown( hash ) )
			context.Loss( kind, "the fastfile has only a number for the name of a " + std::string( kind ) + ", '" + name + "' is a made-up name with the same number" );
		return name;
	}

	void RestoreTextures( const Material &material, RawMaterial &raw, MaterialZone &zone, DumpContext &context )
	{
		for ( const MaterialTextureDef &texture : TexturesOf( material ) )
		{
			RawTexture restored = { RestoreName( texture.nameHash, TextureNameStart( texture ), TextureNameEnd( texture ), "texture", zone, context ),
				RestoreSamplerState( material, texture ), texture.semantic };
			const GfxImage *image = texture.semantic == TS_WATER_MAP ? nullptr : texture.u.image;
			if ( texture.semantic == TS_WATER_MAP && texture.u.water )
				restored.water = RestoreWater( *texture.u.water );
			if ( image )
				restored.image = WithoutStubMark( image->name );
			if ( image && restored.name == "colorMap" )
			{
				raw.imageWidth = image->width ? image->width : UNKNOWN_IMAGE_SIZE;
				raw.imageHeight = image->height ? image->height : UNKNOWN_IMAGE_SIZE;
			}
			raw.textures.push_back( restored );
		}
	}

	void RestoreConstants( const Material &material, RawMaterial &raw, MaterialZone &zone, DumpContext &context )
	{
		for ( const MaterialConstantDef &constant : ConstantsOf( material ) )
			raw.constants.push_back( { RestoreName( constant.nameHash, ConstantNameStart( constant ), {}, "constant", zone, context ), std::to_array( constant.literal ) } );
	}

	/*
	The linker does not keep what only the map editor and the map compiler read: usage, locale, contents, most surface flags and the size of the
	texture. The file gets the usual values for this kind of material. Deform and tessellation values are 0 in nearly all original files.
	*/
	RawMaterial RestoreMaterial( const std::string &name, const MaterialVariants &variants, MaterialZone &zone, DumpContext &context )
	{
		// The variants differ only in what the linker made of the same file; it changes the world materials most
		const auto notWorld = std::find_if_not( variants.materials.begin(), variants.materials.end(), IsWorldMaterial );
		const Material &material = notWorld == variants.materials.end() ? *variants.materials.front() : **notWorld;
		const GeometryFlags geometry = zone.GeometryOfMaterial( variants );
		const dmaterial_t *mapMaterial = zone.MapMaterial( name );

		RawMaterial raw;
		raw.name = RawMaterialName( context.NameInMaterialFile( material ) );
		raw.techSet = RawTechniqueSetName( material );
		raw.gameFlags = RestoreGameFlags( variants.materials, raw.techSet );
		raw.sortKey = material.info.sortKey;
		raw.textureAtlasRowCount = material.info.textureAtlasRowCount;
		raw.textureAtlasColumnCount = material.info.textureAtlasColumnCount;
		raw.forModel = geometry.forModel;
		raw.forWorld = geometry.forWorld;
		raw.hasEditorMaterial = raw.gameFlags & MTL_GAMEFLAG_HDR_PORTAL;		// true for all portals of both games
		const MaterialSurface surface = RestoreSurface( variants.materials, raw.techSet, mapMaterial );
		raw.surfaceFlags = surface.surfaceFlags;
		raw.contents = surface.contents;
		if ( mapMaterial )
		{
			const EditorGroups groups = UsualEditorGroups( surface.surfaceFlags, raw.sortKey, raw.techSet );
			raw.usage = groups.usage;
			raw.locale = groups.locale;
		}
		raw.refStateBits = zone.ReferenceOfMaterial( variants ).bits;
		RestoreTextures( material, raw, zone, context );
		RestoreConstants( material, raw, zone, context );
		return raw;
	}

	bool WriteMaterial( const Material &material, MaterialZone &zone, DumpContext &context )
	{
		const std::string name( RawMaterialName( material ) );
		const std::string_view nameInFile = RawMaterialName( context.NameInMaterialFile( material ) );
		if ( nameInFile != name )
			context.Loss( "material " + name, "the fastfile has several materials with the name " + std::string( nameInFile )
				+ ", but not the names of their files, so this name is made up" );
		const MaterialVariants &variants = zone.VariantsOfMaterial( &material );
		if ( !zone.HasExactStates( variants ) )
			context.Loss( "material " + name, "no blend, depth and stencil settings of a material file give all the render states that the fastfile has" );
		const std::string file = MaterialFile( RestoreMaterial( name, variants, zone, context ) );
		return context.WriteData( "materials/" + name, file.data(), file.size() );
	}
}

DUMP_ASSET( ASSET_TYPE_MATERIAL, Material )
{
	MaterialZone &zone = ZoneMaterials( context );
	if ( IsLayeredMaterial( *asset ) )
	{
		// the linker makes it again when it loads the map
		context.SuppressDefaultCsv();
		if ( LayersOfMaterial( *asset, zone.Map() ).empty() )
			context.Loss( "layers", "the fastfile does not have the map that names the materials of the layers" );
		return true;
	}
	return !zone.IsFirstUse( "materials/" + std::string( RawMaterialName( *asset ) ) ) || WriteMaterial( *asset, zone, context );
}

DUMP_FLUSH( ASSET_TYPE_MATERIAL, LayerMaterials )
{
	MaterialZone &zone = ZoneMaterials( context );
	for ( const LayerMaterial &layer : zone.LayerMaterials() )
	{
		if ( layer.HasUsualStates() )
			context.Loss( "material " + std::string( RawMaterialName( layer.Get() ) ),
				"it is only an upper layer in this map; its sort key, culling, alpha test and depth settings are the usual ones, the fastfile does not have them" );
		if ( !WriteMaterial( layer.Get(), zone, context ) )
			return false;
	}
	return true;
}
