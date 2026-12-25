/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_cells.h"
#include "map_collision.h"
#include "map_entities.h"
#include "map_ground.h"
#include "map_leafs.h"
#include "map_lightmaps.h"
#include "map_lights.h"
#include "map_paths.h"
#include "map_reflections.h"
#include "map_sun.h"
#include "map_surfaces.h"

#include <string>

namespace map_dump
{

namespace
{
	template< typename Asset >
	const Asset *FindPart( const clipMap_t &collision, XAssetType type, const DumpContext &context )
	{
		return static_cast< const Asset * >( context.FindAsset( type, AssetName( &collision ) ) );
	}

	const PathData *FindPaths( const clipMap_t &collision, bool isMultiplayer, const DumpContext &context )
	{
		if ( isMultiplayer )
		{
#ifdef GAME_COD5
			const GameWorldMp *game = FindPart< GameWorldMp >( collision, ASSET_TYPE_GAMEWORLD_MP, context );
			return game ? &game->path : nullptr;
#else
			return nullptr;
#endif
		}
		const GameWorldSp *game = FindPart< GameWorldSp >( collision, ASSET_TYPE_GAMEWORLD_SP, context );
		return game ? &game->path : nullptr;
	}

	// The map compiler writes the surfaces a second time without material layers. Nothing reads them. Without layers they are the same.
	void CopySurfacesWithoutLayers( BspWriter &bsp )
	{
		bsp.CopyLump( LUMP_TRIANGLES, LUMP_UNLAYERED_TRIANGLES );
		bsp.CopyLump( LUMP_DRAWVERTS, LUMP_UNLAYERED_DRAWVERTS );
		bsp.CopyLump( LUMP_DRAWINDICES, LUMP_UNLAYERED_DRAWINDICES );
		bsp.CopyLump( LUMP_CULLGROUPS, LUMP_UNLAYERED_CULLGROUPS );
		bsp.CopyLump( LUMP_AABBTREES, LUMP_UNLAYERED_AABBTREES );
	}

	void EmitWorld( const MapAssets &map, const std::string &entityText, BspWriter &bsp, DumpContext &context )
	{
		MapMaterials materials( *map.collision );
		const MapLightmaps lightmaps( *map.world );
		EmitCollision( *map.collision, materials, bsp );
		EmitLeafsAndModels( map, bsp, context );
		EmitSurfaces( *map.world, lightmaps, materials, bsp );
		EmitCells( *map.world, *map.collision, bsp );
		if ( !HasMaterialLayers( *map.world ) )
			CopySurfacesWithoutLayers( bsp );
		EmitLights( *map.lights, *map.world, bsp, context );
		lightmaps.Emit( bsp, context );
#ifdef GAME_COD5
		EmitWaterAndBurnableGround( *map.lights, *map.world, materials, bsp );
#endif
		if ( map.paths )
			EmitPaths( *map.paths, bsp, context );
		bsp.SetLump( LUMP_ENTITIES, entityText.c_str(), entityText.size() + 1 );
		materials.Emit( bsp );
		if ( bsp.BrokenReferences() )
			context.Loss( "map", std::to_string( bsp.BrokenReferences() ) + " references inside the map are damaged; planes, cells or borders can be wrong there" );
	}

	// Writes the .d3dbsp file, which contains all parts of the map, and its entities once more as text.
	bool DumpMap( const clipMap_t &collision, bool isMultiplayer, DumpContext &context )
	{
		MapAssets map;
		map.name = AssetName( &collision );
		map.isMultiplayer = isMultiplayer;
		map.collision = &collision;
		map.world = FindPart< GfxWorld >( collision, ASSET_TYPE_GFXWORLD, context );
		map.lights = FindPart< ComWorld >( collision, ASSET_TYPE_COMWORLD, context );
		map.entities = FindPart< MapEnts >( collision, ASSET_TYPE_MAP_ENTS, context );
		map.paths = FindPaths( collision, isMultiplayer, context );
		if ( !map.world || !map.lights || !map.entities )
		{
			context.Loss( "map", "the fastfile does not contain all parts of the map" );
			return true;
		}

		const std::string entityText = EntityText( map, context );
		BspWriter bsp;
		EmitWorld( map, entityText, bsp, context );
		if ( !EmitReflectionProbes( *map.world, bsp, context ) || !WriteSunFile( *map.world, context ) )
			return false;
		const std::vector< uint8_t > file = bsp.Serialize();
		return context.WriteData( map.name, file.data(), file.size() ) && context.WriteText( std::string( map.name ) + ".ents", entityText );
	}

	// The linker makes all parts of a map together. They are dumped with the collision map.
	bool CheckMapPart( std::string_view name, DumpContext &context )
	{
		if ( !context.FindAsset( ASSET_TYPE_CLIPMAP, name ) && !context.FindAsset( ASSET_TYPE_CLIPMAP_PVS, name ) )
			context.Loss( "map", "the fastfile does not contain all parts of the map" );
		return true;
	}
}

}

using clipMap_pvs_t = clipMap_t;

DUMP_ASSET( ASSET_TYPE_CLIPMAP, clipMap_t )
{
	return map_dump::DumpMap( *asset, false, context );
}

DUMP_ASSET( ASSET_TYPE_CLIPMAP_PVS, clipMap_pvs_t )
{
	return map_dump::DumpMap( *asset, true, context );
}

DUMP_ASSET( ASSET_TYPE_COMWORLD, ComWorld )
{
	return map_dump::CheckMapPart( AssetName( asset ), context );
}

DUMP_ASSET( ASSET_TYPE_GAMEWORLD_SP, GameWorldSp )
{
	return map_dump::CheckMapPart( AssetName( asset ), context );
}

DUMP_ASSET( ASSET_TYPE_GAMEWORLD_MP, GameWorldMp )
{
	return map_dump::CheckMapPart( AssetName( asset ), context );
}

DUMP_ASSET( ASSET_TYPE_GFXWORLD, GfxWorld )
{
	return map_dump::CheckMapPart( AssetName( asset ), context );
}

DUMP_ASSET( ASSET_TYPE_MAP_ENTS, MapEnts )
{
	return map_dump::CheckMapPart( AssetName( asset ), context );
}
