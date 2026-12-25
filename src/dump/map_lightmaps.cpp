/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_lightmaps.h"

#include <algorithm>

namespace map_dump
{

namespace
{
	constexpr int PRIMARY_SIZE = 1024;		// one byte per pixel
	constexpr int SECONDARY_SIZE = 512;		// four bytes per pixel, two layers
	constexpr size_t LIGHTMAP_BYTES = 3 * PRIMARY_SIZE * PRIMARY_SIZE;

	int TilesInLength( const GfxImage *image, unsigned short GfxImage::*length )
	{
		return image ? std::clamp( image->*length / PRIMARY_SIZE, 1, 2 ) : 1;
	}

	int TileOfCoordinate( float coordinate, int tileCount )
	{
		return coordinate * tileCount >= 1.0f ? tileCount - 1 : 0;
	}

	const uint8_t *Pixels( const GfxImage *image, size_t neededBytes )
	{
		const GfxImageLoadDef *loadDef = image ? image->texture.loadDef : nullptr;
		return loadDef && loadDef->resourceSize >= 0 && static_cast< size_t >( loadDef->resourceSize ) >= neededBytes ? loadDef->data : nullptr;
	}

	void AppendTile( std::vector< uint8_t > &out, const uint8_t *image, size_t rowBytes, int height, const LightmapTile &tile, int row )
	{
		const size_t stride = rowBytes * tile.columns;
		const uint8_t *from = image + row * height * stride + tile.column * rowBytes;
		for ( int y = 0; y < height; ++y )
			AppendBytes( out, from + y * stride, rowBytes );
	}
}

void LightmapTile::ToLightmap( const float inImage[2], float inLightmap[2] ) const
{
	inLightmap[0] = ( inImage[0] - static_cast< float >( column ) / columns ) * columns;
	inLightmap[1] = ( inImage[1] - static_cast< float >( row ) / rows ) * rows;
}

MapLightmaps::MapLightmaps( const GfxWorld &world ) :
	m_images( Elements( world.lightmaps, world.lightmapCount ) )
{
	for ( size_t image = 0; image < m_images.size(); ++image )
	{
		const int columns = TilesInLength( m_images[image].primary, &GfxImage::width );
		const int rows = TilesInLength( m_images[image].primary, &GfxImage::height );
		const int count = columns * rows;
		if ( m_tiles.size() + count > NO_LIGHTMAP )
			return;
		for ( int i = 0; i < count; ++i )
		{
			// The linker puts the second lightmap of a group first.
			const int place = count > 1 && i < 2 ? 1 - i : i;
			m_tiles.push_back( { image, place % columns, place / columns, columns, rows } );
		}
	}
}

uint8_t MapLightmaps::FindLightmap( size_t image, const float coordinates[2] ) const
{
	for ( size_t i = 0; i < m_tiles.size(); ++i )
	{
		const LightmapTile &tile = m_tiles[i];
		if ( tile.image == image && tile.column == TileOfCoordinate( coordinates[0], tile.columns ) && tile.row == TileOfCoordinate( coordinates[1], tile.rows ) )
			return static_cast< uint8_t >( i );
	}
	return NO_LIGHTMAP;
}

uint8_t MapLightmaps::FreeLightmapOfImage( size_t image, const std::set< uint8_t > &taken ) const
{
	uint8_t lightmap = NO_LIGHTMAP;
	for ( size_t i = 0; i < m_tiles.size(); ++i )
	{
		if ( m_tiles[i].image != image )
			continue;
		lightmap = static_cast< uint8_t >( i );
		if ( !taken.contains( lightmap ) )
			break;
	}
	return lightmap;
}

void MapLightmaps::Emit( BspWriter &bsp, DumpContext &context ) const
{
	std::vector< uint8_t > lump;
	lump.reserve( m_tiles.size() * LIGHTMAP_BYTES );
	for ( const LightmapTile &tile : m_tiles )
	{
		const size_t imageBytes = static_cast< size_t >( tile.columns ) * tile.rows * PRIMARY_SIZE * PRIMARY_SIZE;
		const uint8_t *primary = Pixels( m_images[tile.image].primary, imageBytes );
		const uint8_t *secondary = Pixels( m_images[tile.image].secondary, 2 * imageBytes );
		if ( !primary || !secondary )
		{
			context.Loss( "lightmaps", "an image has no pixels in the fastfile; the lightmap is white" );
			lump.resize( lump.size() + LIGHTMAP_BYTES, 0xFF );
			continue;
		}
		AppendTile( lump, secondary, 4 * SECONDARY_SIZE, SECONDARY_SIZE, tile, tile.row );
		AppendTile( lump, secondary, 4 * SECONDARY_SIZE, SECONDARY_SIZE, tile, tile.rows + tile.row );
		AppendTile( lump, primary, PRIMARY_SIZE, PRIMARY_SIZE, tile, tile.row );
	}
	bsp.SetLump( LUMP_LIGHTBYTES, std::move( lump ) );
}

}
