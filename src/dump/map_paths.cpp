/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_paths.h"

#include <algorithm>

namespace map_dump
{

namespace
{
	constexpr int32_t PATH_CONNECTION_VERSION = 8;
	constexpr size_t LONGEST_RUN = 127;

	void AppendLinks( std::vector< uint8_t > &lump, const PathData &paths )
	{
		for ( unsigned int i = 0; i < paths.nodeCount; ++i )
		{
			const pathnode_constant_t &node = paths.nodes[i].constant;
			const uint16_t linkCount = node.Links ? node.totalLinkCount : 0;
			AppendPod( lump, linkCount );
			for ( unsigned int k = 0; k < linkCount; ++k )
			{
				AppendPod( lump, node.Links[k].nodeNum );
				AppendPod( lump, node.Links[k].fDist );
			}
		}
	}

	size_t ZerosAt( const uint8_t *bytes, size_t size )
	{
		const size_t limit = std::min( size, LONGEST_RUN );
		return std::find_if( bytes, bytes + limit, []( uint8_t byte ) { return byte != 0; } ) - bytes;
	}

	// The bytes before the next two zeros in a row.
	size_t OtherBytesAt( const uint8_t *bytes, size_t size )
	{
		const size_t limit = std::min( size, LONGEST_RUN );
		size_t count = 1;
		while ( count < limit && ZerosAt( bytes + count, std::min< size_t >( size - count, 2 ) ) < 2 )
			++count;
		return count;
	}

	// A number below 128 stands for so many zeros and one other byte after them, a number above 127 is the complement of the count of bytes that follow.
	void AppendPacked( std::vector< uint8_t > &lump, const uint8_t *bytes, size_t size )
	{
		while ( size )
		{
			const size_t zeros = std::min( ZerosAt( bytes, size ), size - 1 );
			const size_t count = zeros ? zeros + 1 : OtherBytesAt( bytes, size );
			lump.push_back( static_cast< uint8_t >( zeros ? zeros : ~count ) );
			if ( zeros )
				lump.push_back( bytes[zeros] );
			else
				AppendBytes( lump, bytes, count );
			bytes += count;
			size -= count;
		}
	}
}

void EmitPaths( const PathData &paths, BspWriter &bsp, DumpContext &context )
{
	// Without this lump the linker keeps the nodes but makes no visibility for them.
	if ( !paths.nodes || !paths.nodeCount || !paths.pathVis )
		return;

	const size_t visibilitySize = ( static_cast< size_t >( paths.nodeCount ) * ( paths.nodeCount - 1 ) + 7 ) >> 3;
	if ( paths.nodeCount > UINT16_MAX || paths.visBytes < 0 || static_cast< size_t >( paths.visBytes ) < visibilitySize )
	{
		context.Loss( "paths", "the visibility of the path nodes is damaged; the game has to calculate the paths again (g_connectpaths 2)" );
		return;
	}

	std::vector< uint8_t > lump;
	AppendPod( lump, PATH_CONNECTION_VERSION );
	AppendPod( lump, static_cast< uint16_t >( paths.nodeCount ) );
	AppendLinks( lump, paths );
	AppendPacked( lump, paths.pathVis, visibilitySize );
	bsp.SetLump( LUMP_PATHCONNECTIONS, std::move( lump ) );
}

}
