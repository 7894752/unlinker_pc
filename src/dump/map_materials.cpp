/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_materials.h"
#include "core/text.h"

#include <algorithm>
#include <climits>

namespace map_dump
{

namespace
{
	/*
	The linker removes CONTENTS_TRANSLUCENT. The light compiler needs it: the light grid stays dark inside of all other brushes. The map
	compiler makes every translucent brush a detail brush, and nearly all invisible materials of the editor are translucent.
	*/
	bool IsTranslucent( const dmaterial_t &material )
	{
		constexpr int MATTER = CONTENTS_SOLID | CONTENTS_FOLIAGE | CONTENTS_GLASS | CONTENTS_WATER | CONTENTS_SKY;
		constexpr int WALL_WITH_WEAPON_CLIP = CONTENTS_CLIPSHOT | CONTENTS_MISSILECLIP;
		if ( !( material.contentFlags & MATTER ) )
			return material.contentFlags != WALL_WITH_WEAPON_CLIP;
		const bool isDetail = ( material.contentFlags & ( CONTENTS_DETAIL | CONTENTS_STRUCTURAL ) ) != 0;
		const bool isDrawn = ( material.surfaceFlags & SURF_NODRAW ) == 0;
		const bool isCaulk = ( material.surfaceFlags & ( SURF_NOMARKS | SURF_NONSOLID | SURF_NOPENETRATE ) ) == SURF_NOMARKS;
		return isDetail && !isDrawn && !isCaulk;
	}
}

MapMaterials::MapMaterials( const clipMap_t &collision )
{
	const auto materials = Elements( collision.materials, collision.numMaterials );
	m_list.assign( materials.begin(), materials.end() );
	const size_t indexedCount = std::min< size_t >( m_list.size(), USHRT_MAX );
	for ( size_t i = 0; i < indexedCount; ++i )
	{
		char *const name = m_list[i].material;
		name[sizeof( m_list[i].material ) - 1] = '\0';
		m_firstIndexes.emplace( ToLower( name ), static_cast< unsigned short >( i ) );
	}
}

/*
The map compiler takes the material of the first side in the .map file. The order of that file is lost, but all sides of a brush refer to
entries with its contents. An opaque material goes first, because a brush of an invisible one gets its contents only from that.
*/
unsigned short MapMaterials::IndexForBrush( int contents, std::span< const dbrushside_t > sides ) const
{
	const auto hasContents = [&]( const dmaterial_t &material )
	{
		return material.contentFlags == contents;
	};
	auto best = m_list.end();
	for ( const dbrushside_t &side : sides )
	{
		const size_t index = static_cast< unsigned short >( side.shaderNum );
		if ( index >= m_list.size() || !hasContents( m_list[index] ) )
			continue;
		const bool isTranslucent = IsTranslucent( m_list[index] );
		if ( best == m_list.end() || !isTranslucent )
			best = m_list.begin() + index;
		if ( !isTranslucent )
			break;
	}
	if ( best == m_list.end() )
		best = std::find_if( m_list.begin(), m_list.end(), hasContents );
	return best == m_list.end() ? 0 : static_cast< unsigned short >( best - m_list.begin() );
}

/*
The map compiler lists the materials of the drawn surfaces first and those of the brushes after them. A name can come again there with other
contents, but the first entry is the one of the surfaces.
*/
unsigned short MapMaterials::IndexForSurface( const Material *material )
{
	constexpr std::string_view WORLD_PREFIX = "wc/";
	std::string_view name = AssetName( material );
	if ( StartsWithNoCase( name, WORLD_PREFIX ) )
		name.remove_prefix( WORLD_PREFIX.size() );
	return IndexForName( name == "$default3d" ? "$default" : name );
}

unsigned short MapMaterials::IndexForName( std::string_view name )
{
	std::string key = ToLower( name );
	const auto known = m_firstIndexes.find( key );
	if ( known != m_firstIndexes.end() )
		return known->second;
	if ( m_list.size() >= USHRT_MAX )
		return 0;
	const unsigned short index = static_cast< unsigned short >( m_list.size() );
	dmaterial_t material = {};
	material.contentFlags = CONTENTS_SOLID;
	name.copy( material.material, sizeof( material.material ) - 1 );
	m_list.push_back( material );
	m_firstIndexes.emplace( std::move( key ), index );
	return index;
}

void MapMaterials::Emit( BspWriter &bsp )
{
	for ( dmaterial_t &material : m_list )
	{
		if ( IsTranslucent( material ) )
			material.contentFlags |= CONTENTS_TRANSLUCENT;
	}
	bsp.SetLump( LUMP_MATERIALS, m_list );
}

}
