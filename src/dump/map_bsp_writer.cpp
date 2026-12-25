/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_bsp_writer.h"

#include <iterator>

namespace map_dump
{

namespace
{
	// The order of the lumps in the files of the map compiler. The game appends the paths later.
	constexpr LumpType LUMP_ORDER[] =
	{
		LUMP_MATERIALS,
		LUMP_LIGHTBYTES,
		LUMP_LIGHTGRIDHEADER,
		LUMP_LIGHTGRIDROWS,
		LUMP_LIGHTGRIDENTRIES,
		LUMP_LIGHTGRIDCOLORS,
		LUMP_PLANES,
		LUMP_BRUSHSIDES,
		LUMP_BRUSHSIDEEDGECOUNTS,
		LUMP_BRUSHEDGES,
#ifdef GAME_COD5
		LUMP_BRUSHVERTS,
		LUMP_BRUSHVERTSCOUNTS,
#endif
		LUMP_BRUSHES,
#ifdef GAME_COD5
		LUMP_UINDS,
#endif
		LUMP_TRIANGLES,
		LUMP_DRAWVERTS,
		LUMP_VERTEX_LAYER_DATA,
		LUMP_DRAWINDICES,
		LUMP_CULLGROUPS,
		LUMP_CULLGROUPINDICES,
		LUMP_PORTALVERTS,
		LUMP_AABBTREES,
		LUMP_CELLS,
		LUMP_PORTALS,
		LUMP_NODES,
		LUMP_LEAFS,
		LUMP_LEAFBRUSHES,
		LUMP_LEAFSURFACES,
		LUMP_COLLISIONVERTS,
		LUMP_COLLISIONTRIS,
		LUMP_COLLISIONEDGEWALKABLE,
		LUMP_COLLISIONBORDERS,
		LUMP_COLLISIONPARTITIONS,
		LUMP_COLLISIONAABBS,
		LUMP_MODELS,
		LUMP_VISIBILITY,
		LUMP_ENTITIES,
		LUMP_PRIMARY_LIGHTS,
		LUMP_LIGHTREGIONS,
		LUMP_LIGHTREGION_HULLS,
		LUMP_LIGHTREGION_AXES,
		LUMP_UNLAYERED_TRIANGLES,
		LUMP_UNLAYERED_DRAWVERTS,
		LUMP_UNLAYERED_DRAWINDICES,
		LUMP_UNLAYERED_CULLGROUPS,
		LUMP_UNLAYERED_AABBTREES,
		LUMP_REFLECTION_PROBES,
#ifdef GAME_COD5
		LUMP_WATERHEADER,
		LUMP_WATERCELLS,
		LUMP_BURNABLEHEADER,
		LUMP_BURNABLECELLS,
		LUMP_BURNABLECELLDATA,
		LUMP_LODCHAINS,
		LUMP_LODINFOS,
		LUMP_LODSURFACES,
		LUMP_LIGHT_CORONAS,
#endif
		LUMP_PATHCONNECTIONS,
	};
	static_assert( std::size( LUMP_ORDER ) <= BSP_CHUNK_LIMIT );
}

void BspWriter::SetLump( LumpType type, const void *data, size_t size )
{
	std::vector< uint8_t > bytes;
	AppendBytes( bytes, data, size );
	SetLump( type, std::move( bytes ) );
}

void BspWriter::SetLump( LumpType type, std::vector< uint8_t > data )
{
	m_lumps[type] = std::move( data );
}

void BspWriter::CopyLump( LumpType from, LumpType to )
{
	SetLump( to, std::vector< uint8_t >( m_lumps[from] ) );
}

std::vector< uint8_t > BspWriter::Serialize() const
{
	std::vector< BspLump > table;
	std::vector< uint8_t > contents;
	for ( const LumpType type : LUMP_ORDER )
	{
		const auto lump = m_lumps.find( type );
		if ( lump == m_lumps.end() || lump->second.empty() )
			continue;
		table.push_back( { type, static_cast< unsigned int >( lump->second.size() ) } );
		AppendBytes( contents, lump->second.data(), lump->second.size() );
		contents.resize( ( contents.size() + 3 ) & ~size_t( 3 ) );
	}

	std::vector< uint8_t > file;
	file.reserve( contents.size() + sizeof( BspHeader ) );
	AppendPod( file, static_cast< uint32_t >( BSP_IDENT ) );
	AppendPod( file, static_cast< uint32_t >( BSP_VERSION ) );
	AppendPod( file, static_cast< uint32_t >( table.size() ) );
	AppendBytes( file, table.data(), table.size() * sizeof( BspLump ) );
	AppendBytes( file, contents.data(), contents.size() );
	return file;
}

}
