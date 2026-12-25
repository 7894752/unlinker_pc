/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "material_info.h"
#include "binary_util.h"
#include "material_format.h"
#include "technique_name.h"
#include "core/asset_index.h"
#include "core/text.h"

#include <algorithm>

std::span< const MaterialTextureDef > TexturesOf( const Material &material )
{
	return { material.textureTable, material.textureCount };
}

std::span< const MaterialConstantDef > ConstantsOf( const Material &material )
{
	return { material.constantTable, material.constantCount };
}

std::span< const GfxStateBits > StateBitsOf( const Material &material )
{
	return { material.stateBitsTable, material.stateBitsCount };
}

bool IsModelMaterial( const Material *material )
{
	const std::string_view name = WithoutStubMark( material->info.name );
	return name.starts_with( "m/" ) || name.starts_with( "mc/" );
}

bool IsWorldMaterial( const Material *material )
{
	const std::string_view name = WithoutStubMark( material->info.name );
	return name.starts_with( "w/" ) || name.starts_with( "wc/" );
}

std::string_view RawMaterialName( std::string_view name )
{
	return SplitMaterialName( name ).file;
}

std::string_view RawMaterialName( const Material &material )
{
	return RawMaterialName( WithoutStubMark( material.info.name ) );
}

std::string_view RawTechniqueSetName( const Material &material )
{
	if ( !material.techniqueSet )
		return {};
	const std::string_view techSet = WithoutStubMark( material.techniqueSet->name );
	const std::string_view prefix = GeometryPrefix( techSet );
	const std::string_view name = WithoutStubMark( material.info.name );
	const bool hasSamePrefix = !prefix.empty() && name.starts_with( prefix.substr( 0, prefix.size() - 1 ) ) && name[prefix.size() - 1] == '/';
	return hasSamePrefix ? techSet.substr( prefix.size() ) : techSet;
}

GeometryFlags UsualGeometry( const Material &material, bool hasWorldVariant )
{
	const std::string_view techSet = RawTechniqueSetName( material );
	const auto isOne = [&]( std::initializer_list< std::string_view > kinds ) {
		return std::any_of( kinds.begin(), kinds.end(), [&]( std::string_view kind ) { return IsTechniqueSetKind( techSet, kind ); } );
	};
	if ( isOne( { "l", "unlit" } ) )
	{
		// The names of materials for models start with "mtl_". Most of the others were made for the world, also when a map has them only on models.
		const std::string_view name = RawMaterialName( material );
		bool forWorld = hasWorldVariant || ( IsModelMaterial( &material ) && !name.starts_with( "mtl_" ) );
#ifdef GAME_COD4
		// Most of the weapons have the material type for the world
		forWorld |= name.starts_with( "mtl_weapon" ) && techSet.starts_with( "l_" ) && !IsDecalSortKey( material.info.sortKey );
#endif
		return { !forWorld, forWorld };
	}
	if ( isOne( { "ambient", "treecanopy" } ) || techSet.starts_with( "sky_noncubemap" ) )
		return { true, false };
	if ( isOne( { "water_dynamic" } ) )
		return { true, true };
	if ( isOne( { "2d", "effect", "objective", "particle", "cooktorrance", "cloud", "projected", "rope", "m" } ) )
		return { false, false };
	return { false, true };
}

std::string_view TextureNameStart( const MaterialTextureDef &texture )
{
	return { &texture.nameStart, texture.nameStart ? 1u : 0u };
}

std::string_view TextureNameEnd( const MaterialTextureDef &texture )
{
	return { &texture.nameEnd, texture.nameEnd ? 1u : 0u };
}

std::string_view ConstantNameStart( const MaterialConstantDef &constant )
{
	const std::string_view field( constant.name, sizeof( constant.name ) );
	return field.substr( 0, field.find( '\0' ) );
}
