/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_ground.h"

#ifdef GAME_COD5

#include <algorithm>
#include <iterator>

namespace map_dump
{

namespace
{
	constexpr unsigned short NO_WATER_MATERIAL = 0xFFFF;

	// The linker reads the header of every map, even without water.
	void EmitWater( const ComWorld &ground, const Material *material, MapMaterials &materials, BspWriter &bsp )
	{
		DiskWaterHeader header = {};
		header.minx = ground.waterHeader.minx;
		header.miny = ground.waterHeader.miny;
		header.maxx = ground.waterHeader.maxx;
		header.maxy = ground.waterHeader.maxy;
		header.materialIndex = material ? materials.IndexForName( AssetName( material ) ) : NO_WATER_MATERIAL;

		std::vector< DiskWaterCell > cells;
		for ( const ComWaterCell &cell : Elements( ground.waterCells, ground.numWaterCells ) )
		{
			DiskWaterCell &disk = cells.emplace_back();
			disk.waterheight = cell.waterheight;
			disk.flooroffset = cell.flooroffset;
			disk.shoreDist = cell.shoredist;
			std::copy_n( cell.color, 4, disk.color );
		}
		bsp.SetLump( LUMP_WATERHEADER, &header, sizeof( header ) );
		bsp.SetLump( LUMP_WATERCELLS, cells );
	}

	void EmitBurnableGround( const ComWorld &ground, BspWriter &bsp )
	{
		// Null only if the .d3dbsp file has no header. The header can come without cells.
		if ( !ground.burnableCells )
			return;
		std::vector< DiskBurnableCell > cells;
		std::vector< DiskBurnableBlock > blocks;
		for ( const ComBurnableCell &cell : Elements( ground.burnableCells, ground.numBurnableCells ) )
		{
			DiskBurnableCell &disk = cells.emplace_back();
			disk.x = cell.x;
			disk.y = cell.y;
			disk.dataIndex = static_cast< int >( blocks.size() );
			DiskBurnableBlock &block = blocks.emplace_back();
			const auto samples = Elements( cell.data, std::size( block.data ) );
			for ( size_t i = 0; i < samples.size(); ++i )
				block.data[i].state = samples[i];
		}
		static_assert( sizeof( ground.burnableHeader ) == sizeof( DiskBurnableHeader ) );
		bsp.SetLump( LUMP_BURNABLEHEADER, &ground.burnableHeader, sizeof( ground.burnableHeader ) );
		bsp.SetLump( LUMP_BURNABLECELLS, cells );
		bsp.SetLump( LUMP_BURNABLECELLDATA, blocks );
	}
}

void EmitWaterAndBurnableGround( const ComWorld &ground, const GfxWorld &world, MapMaterials &materials, BspWriter &bsp )
{
	EmitWater( ground, world.waterMaterial, materials, bsp );
	EmitBurnableGround( ground, bsp );
}

}

#endif
