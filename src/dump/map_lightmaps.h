/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_LIGHTMAPS_H
#define MAP_LIGHTMAPS_H

#include "core/dump.h"
#include "map_assets.h"
#include "map_bsp_writer.h"

#include <set>
#include <vector>

namespace map_dump
{

constexpr uint8_t NO_LIGHTMAP = 31;

// The linker joins up to four lightmaps to one image, as tiles beside and below each other.
struct LightmapTile
{
	size_t image;
	int column;
	int row;
	int columns;
	int rows;

	// From the coordinates in the image to those in the lightmap
	void ToLightmap( const float inImage[2], float inLightmap[2] ) const;
};

class MapLightmaps
{
public:
	explicit MapLightmaps( const GfxWorld &world );

	// The number of the lightmap at a place of an image, NO_LIGHTMAP if there is none
	uint8_t FindLightmap( size_t image, const float coordinates[2] ) const;
	// The first lightmap of an image that is not taken, the last one when all are, NO_LIGHTMAP if there is none
	uint8_t FreeLightmapOfImage( size_t image, const std::set< uint8_t > &taken ) const;
	const LightmapTile &Tile( uint8_t lightmap ) const { return m_tiles[lightmap]; }

	void Emit( BspWriter &bsp, DumpContext &context ) const;

private:
	std::span< const GfxLightmapArray > m_images;
	std::vector< LightmapTile > m_tiles;		// one for every lightmap of the .d3dbsp file
};

}

#endif
