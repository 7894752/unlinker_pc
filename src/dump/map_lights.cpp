/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_lights.h"
#include "core/text.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <unordered_set>

namespace map_dump
{

namespace
{
	DiskPrimaryLight ToDisk( const ComPrimaryLight &light )
	{
		DiskPrimaryLight disk = {};
		disk.type = light.type;
		disk.canUseShadowMap = light.canUseShadowMap;
#ifdef GAME_COD5
		disk.cullDist = light.primaryLightIndex;
		disk.priority = static_cast< signed char >( light.unused );
#endif
		std::copy_n( light.color, 3, disk.color );
		std::copy_n( light.dir, 3, disk.dir );
		std::copy_n( light.origin, 3, disk.origin );
		disk.radius = light.radius;
		disk.cosHalfFovOuter = light.cosHalfFovOuter;
		disk.cosHalfFovInner = light.cosHalfFovInner;
		disk.exponent = light.exponent;
		disk.rotationLimit = light.rotationLimit;
		disk.translationLimit = light.translationLimit;
		const std::string_view definition = WithoutStubMark( light.defName );
		definition.copy( disk.defName, sizeof( disk.defName ) - 1 );
		return disk;
	}

	// The distance does not matter, except for a light without a cone in the map file: the map compiler makes one that is 64 units wide at the target.
	float DistanceOfTarget( const ComPrimaryLight &light, const MapEntity &entity )
	{
		const double cosine = light.cosHalfFovOuter;
		if ( std::atof( std::string( entity.Value( "fov_outer" ) ).c_str() ) != 0.0 || cosine <= 0.0 || cosine >= 1.0 )
			return light.radius;
		return static_cast< float >( 64.0 * cosine / std::sqrt( 1.0 - cosine * cosine ) );
	}

	void EmitPrimaryLights( const ComWorld &lights, BspWriter &bsp )
	{
		std::vector< DiskPrimaryLight > disk;
		for ( const ComPrimaryLight &light : Elements( lights.primaryLights, lights.primaryLightCount ) )
			disk.push_back( ToDisk( light ) );
		bsp.SetLump( LUMP_PRIMARY_LIGHTS, disk );
	}

	// The space that a primary light reaches: hulls of nine fixed axes and some more
	void EmitLightRegions( const GfxWorld &world, BspWriter &bsp )
	{
		if ( !world.lightGrid.hasLightRegions )
			return;
		std::vector< uint8_t > hullCounts;
		std::vector< DiskLightRegionHull > hulls;
		std::vector< GfxLightRegionAxis > axes;
		static_assert( sizeof( GfxLightRegionAxis ) == sizeof( DiskLightRegionAxis ) );
		for ( const GfxLightRegion &region : Elements( world.lightRegion, world.primaryLightCount ) )
		{
			const auto regionHulls = Elements( region.hulls, region.hullCount );
			hullCounts.push_back( static_cast< uint8_t >( regionHulls.size() ) );
			for ( const GfxLightRegionHull &hull : regionHulls )
			{
				const auto hullAxes = Elements( hull.axis, hull.axisCount );
				DiskLightRegionHull &disk = hulls.emplace_back();
				std::copy_n( hull.kdopMidPoint, 9, disk.kdopMidPoint );
				std::copy_n( hull.kdopHalfSize, 9, disk.kdopHalfSize );
				disk.axisCount = static_cast< unsigned int >( hullAxes.size() );
				axes.insert( axes.end(), hullAxes.begin(), hullAxes.end() );
			}
		}
		bsp.SetLump( LUMP_LIGHTREGIONS, hullCounts );
		bsp.SetLump( LUMP_LIGHTREGION_HULLS, hulls );
		bsp.SetLump( LUMP_LIGHTREGION_AXES, axes );
	}

	// Every map has a header, the one of an empty grid has a single row.
	void EmitLightGrid( const GfxLightGrid &grid, BspWriter &bsp, DumpContext &context )
	{
		if ( grid.rowAxis > 2 || grid.maxs[grid.rowAxis] < grid.mins[grid.rowAxis] || !grid.rowDataStart )
		{
			context.Loss( "lightGrid", "the light grid in the fastfile is damaged and was left out" );
			return;
		}
		const int rowCount = grid.maxs[grid.rowAxis] - grid.mins[grid.rowAxis] + 1;
		std::vector< uint8_t > header;
		AppendPod( header, grid.mins );
		AppendPod( header, grid.maxs );
		AppendPod( header, grid.rowAxis );
		AppendPod( header, grid.colAxis );
		AppendBytes( header, grid.rowDataStart, rowCount * sizeof( *grid.rowDataStart ) );
		bsp.SetLump( LUMP_LIGHTGRIDHEADER, std::move( header ) );
		bsp.SetLump( LUMP_LIGHTGRIDROWS, Elements( grid.rawRowData, grid.rawRowDataSize ) );
		bsp.SetLump( LUMP_LIGHTGRIDENTRIES, Elements( grid.entries, grid.entryCount ) );
		// The linker itself adds the last colors, for places outside of the grid.
		bsp.SetLump( LUMP_LIGHTGRIDCOLORS, Elements( grid.colors, static_cast< int >( grid.colorCount ) - 1 ) );
	}
}

std::vector< RemovedEntity > LightTargets( const ComWorld &lights, const std::vector< MapEntity > &entities )
{
	std::unordered_set< std::string > names;
	for ( const MapEntity &entity : entities )
		names.insert( ToLower( entity.Value( "targetname" ) ) );

	std::vector< RemovedEntity > targets;
	const auto primaryLights = Elements( lights.primaryLights, lights.primaryLightCount );
	for ( const MapEntity &entity : entities )
	{
		const std::string_view target = entity.Value( "target" );
		const size_t number = std::strtoul( std::string( entity.Value( "pl#" ) ).c_str(), nullptr, 10 );
		if ( !IsClass( entity, "light" ) || number >= primaryLights.size() || target.empty() || !names.insert( ToLower( target ) ).second )
			continue;
		const ComPrimaryLight &light = primaryLights[number];
		const float distance = DistanceOfTarget( light, entity );
		float origin[3];
		for ( int i = 0; i < 3; ++i )
			origin[i] = light.origin[i] - light.dir[i] * distance;
		RemovedEntity &info = targets.emplace_back( "info_null" );
		info.Add( "targetname", target );
		info.AddVector( "origin", origin );
	}
	return targets;
}

void EmitLights( const ComWorld &lights, const GfxWorld &world, BspWriter &bsp, DumpContext &context )
{
	EmitPrimaryLights( lights, bsp );
	EmitLightRegions( world, bsp );
	EmitLightGrid( world.lightGrid, bsp, context );
#ifdef GAME_COD5
	static_assert( sizeof( GfxCorona ) == sizeof( DiskGfxLightCorona ) );
	bsp.SetLump( LUMP_LIGHT_CORONAS, Elements( world.coronas, world.coronaCount ) );
#endif
}

}
