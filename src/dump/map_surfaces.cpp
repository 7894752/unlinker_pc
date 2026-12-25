/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_surfaces.h"
#include "material_format.h"
#include "vertex_packing.h"

#include <algorithm>
#include <map>
#include <set>
#include <numeric>
#include <tuple>

namespace map_dump
{

namespace
{
	constexpr unsigned char CASTS_SUN_SHADOW_FLAG = 1;
#ifdef GAME_COD5
	constexpr unsigned char PRIMARY_LIGHT_CONFLICT_FLAG = 2;
#endif
	constexpr int INDICES_PER_TRIANGLE = 3;
	// Without material layers the linker stores four bytes of its stack. They go into the file too, so that the same fastfile comes out.
	constexpr unsigned int SIZE_WITHOUT_LAYERS = 4;
	constexpr unsigned char SKY_GAME_FLAG = 8;
	constexpr unsigned char NO_PRIMARY_LIGHT = 0;

	/*
	The linker sorts the surfaces of the world and keeps the new place of each one. Cells and cull groups refer to the old places. The
	surfaces of the other models are not moved.
	*/
	std::vector< size_t > PlacesOfSurfaces( const GfxWorld &world )
	{
		std::vector< size_t > places( Elements( world.dpvs.surfaces, world.surfaceCount ).size() );
		std::iota( places.begin(), places.end(), size_t( 0 ) );

		const auto sortedPlaces = Elements( world.dpvs.sortedSurfIndex, world.dpvs.staticSurfaceCount );
		if ( sortedPlaces.size() > places.size() )
			return places;
		std::vector< bool > isTaken( sortedPlaces.size() );
		for ( const unsigned short place : sortedPlaces )
		{
			if ( place >= isTaken.size() || isTaken[place] )
				return places;
			isTaken[place] = true;
		}
		std::copy( sortedPlaces.begin(), sortedPlaces.end(), places.begin() );
		return places;
	}

	bool IsHdrPortal( const GfxSurface &surface )
	{
		return surface.material && ( surface.material->info.gameFlags & MTL_GAMEFLAG_HDR_PORTAL );
	}

	auto GroupOf( const GfxSurface &surface )
	{
		return std::tuple( surface.material, surface.reflectionProbeIndex, surface.lightmapIndex );
	}

	/*
	The linker puts the indices of all surfaces with the same material, reflection probe and lightmap together: it takes the first surface that
	has no place yet and all later ones that belong to it. This gives the number of this first surface for every surface.
	A surface that is not the next one without a place can only stand where it does because it belongs to the group before it. That is also true
	when the material is another one: the linker compares some names with the wrong entry of the material list.
	*/
	std::vector< size_t > FirstSurfacesOfGroups( std::span< const GfxSurface > surfaces, const std::vector< size_t > &places )
	{
		const auto surfaceOf = [&]( size_t number ) -> const GfxSurface & { return surfaces[places[number]]; };
		std::vector< size_t > order( places.size() );
		std::iota( order.begin(), order.end(), size_t( 0 ) );
		std::ranges::sort( order, {}, [&]( size_t number ) { return surfaceOf( number ).tris.baseIndex; } );

		std::vector< size_t > firstSurfaces( places.size() );
		std::vector< bool > hasPlace( places.size() );
		size_t next = 0;
		for ( size_t i = 0; i < order.size(); ++i )
		{
			const size_t number = order[i];
			const bool isLikePrevious = i > 0 && order[i - 1] < number && GroupOf( surfaceOf( order[i - 1] ) ) == GroupOf( surfaceOf( number ) );
			const size_t first = i > 0 ? firstSurfaces[order[i - 1]] : number;
			firstSurfaces[number] = ( number != next || isLikePrevious ) && first < number ? first : number;
			hasPlace[number] = true;
			while ( next < hasPlace.size() && hasPlace[next] )
				++next;
		}
		return firstSurfaces;
	}

	// The linker gives the light of the sun to the sky. The map compiler lets no light shine on it.
	unsigned char PrimaryLightOf( const GfxSurface &surface )
	{
		const bool isSky = surface.material && ( surface.material->info.gameFlags & SKY_GAME_FLAG );
		return isSky ? NO_PRIMARY_LIGHT : surface.primaryLightIndex;
	}

	DiskGfxVertex ToDisk( const GfxWorldVertex &vertex )
	{
		DiskGfxVertex disk;
		std::copy_n( vertex.xyz, 3, disk.xyz );
		std::copy_n( vertex.color.array, 4, disk.color );
		std::copy_n( vertex.texCoord, 2, disk.texCoord );
		std::copy_n( vertex.lmapCoord, 2, disk.lmapCoord );
		UnpackOrthogonalNormalTangent( vertex.normal.packed, vertex.tangent.packed, vertex.binormalSign, disk.normal, disk.tangent, disk.binormal );
		return disk;
	}

	class SurfaceLumps
	{
	public:
		explicit SurfaceLumps( const GfxWorld &world ) :
			m_vertices( Elements( world.vd.vertices, world.vertexCount ) ),
			m_indices( Elements( world.indices, world.indexCount ) )
		{
			for ( const GfxWorldVertex &vertex : m_vertices )
				m_diskVertices.push_back( ToDisk( vertex ) );
		}

		// The linker puts the indices of surfaces with the same material together. In the file they are in the order of the surfaces.
		void Add( const GfxSurface &surface, const MapLightmaps &lightmaps, MapMaterials &materials )
		{
			const std::span< const unsigned short > indices = IndicesOf( surface.tris );
			DiskTriangleSoup disk = {};
			disk.materialIndex = materials.IndexForSurface( surface.material );
			disk.lightmapIndex = IsHdrPortal( surface ) ? NO_LIGHTMAP : MoveToLightmap( VerticesOf( surface.tris, indices ), surface.lightmapIndex, lightmaps );
			disk.reflectionProbeIndex = surface.reflectionProbeIndex;
			disk.primaryLightIndex = PrimaryLightOf( surface );
			disk.castsSunShadow = ( surface.flags & CASTS_SUN_SHADOW_FLAG ) != 0;
#ifdef GAME_COD5
			disk.hasPrimaryLightConflict = ( surface.flags & PRIMARY_LIGHT_CONFLICT_FLAG ) != 0;
#endif
			disk.firstVertexLayerData = surface.tris.vertexLayerData;
			disk.firstVertex = surface.tris.firstVertex;
			disk.vertexCount = surface.tris.vertexCount;
			disk.indexCount = static_cast< unsigned short >( indices.size() );
			disk.firstIndex = static_cast< int >( m_diskIndices.size() );
			m_surfaces.push_back( disk );
			m_diskIndices.insert( m_diskIndices.end(), indices.begin(), indices.end() );
		}

		/*
		The linker puts the middle of an HDR portal into its texture and lightmap coordinates. They do not show any more which of the lightmaps in
		the joined image the portal had, but all surfaces of a group have the same one. Groups that differ only in the lightmap get one after
		the other.
		*/
		void SetLightmapsOfPortals( std::span< const GfxSurface > surfaces, const std::vector< size_t > &places, const MapLightmaps &lightmaps )
		{
			const auto isPortal = [&]( size_t number ) { return IsHdrPortal( surfaces[places[number]] ) && surfaces[places[number]].lightmapIndex != NO_LIGHTMAP; };
			const std::vector< size_t > firstSurfaces = FirstSurfacesOfGroups( surfaces, places );
			std::map< decltype( GroupOf( surfaces[0] ) ), std::set< uint8_t > > takenLightmaps;
			for ( const bool isFirstPortal : { false, true } )		// the groups whose lightmap is known come first
			{
				for ( size_t number = 0; number < places.size(); ++number )
				{
					const size_t first = firstSurfaces[number];
					if ( !isPortal( number ) || isPortal( first ) != isFirstPortal )
						continue;
					std::set< uint8_t > &taken = takenLightmaps[GroupOf( surfaces[places[number]] )];
					uint8_t &lightmap = m_surfaces[number].lightmapIndex;
					lightmap = first == number ? lightmaps.FreeLightmapOfImage( surfaces[places[number]].lightmapIndex, taken ) : m_surfaces[first].lightmapIndex;
					taken.insert( lightmap );
				}
			}
		}

		void Emit( BspWriter &bsp ) const
		{
			bsp.SetLump( LUMP_TRIANGLES, m_surfaces );
			bsp.SetLump( LUMP_DRAWVERTS, m_diskVertices );
			bsp.SetLump( LUMP_DRAWINDICES, m_diskIndices );
		}

	private:
		// Every index belongs to one surface. A damaged file could use the same ones again and again.
		std::span< const unsigned short > IndicesOf( const srfTriangles_t &triangles ) const
		{
			const size_t first = triangles.baseIndex;
			const size_t count = static_cast< size_t >( triangles.triCount ) * INDICES_PER_TRIANGLE;
			if ( first > m_indices.size() || count > m_indices.size() - first || count > m_indices.size() - m_diskIndices.size() )
				return {};
			return m_indices.subspan( first, count );
		}

		std::vector< size_t > VerticesOf( const srfTriangles_t &triangles, std::span< const unsigned short > indices ) const
		{
			std::vector< size_t > vertices;
			for ( const unsigned short index : indices )
			{
				const size_t vertex = static_cast< size_t >( triangles.firstVertex ) + index;
				if ( vertex < m_vertices.size() )
					vertices.push_back( vertex );
			}
			return vertices;
		}

		// Finds the lightmap of a surface in the joined image and gives its vertices the coordinates in this lightmap.
		uint8_t MoveToLightmap( const std::vector< size_t > &vertices, size_t image, const MapLightmaps &lightmaps )
		{
			if ( vertices.empty() || image == NO_LIGHTMAP )
				return NO_LIGHTMAP;
			float middle[2];
			for ( int axis = 0; axis < 2; ++axis )
			{
				const auto [least, greatest] = std::minmax_element( vertices.begin(), vertices.end(), [&]( size_t a, size_t b )
				{
					return m_vertices[a].lmapCoord[axis] < m_vertices[b].lmapCoord[axis];
				} );
				middle[axis] = 0.5f * ( m_vertices[*least].lmapCoord[axis] + m_vertices[*greatest].lmapCoord[axis] );
			}
			const uint8_t lightmap = lightmaps.FindLightmap( image, middle );
			if ( lightmap == NO_LIGHTMAP )
				return NO_LIGHTMAP;
			for ( const size_t vertex : vertices )
				lightmaps.Tile( lightmap ).ToLightmap( m_vertices[vertex].lmapCoord, m_diskVertices[vertex].lmapCoord );
			return lightmap;
		}

		std::span< const GfxWorldVertex > m_vertices;
		std::span< const unsigned short > m_indices;
		std::vector< DiskGfxVertex > m_diskVertices;
		std::vector< unsigned short > m_diskIndices;
		std::vector< DiskTriangleSoup > m_surfaces;
	};

#ifdef GAME_COD5
	// Surfaces that replace each other when the player comes nearer
	void EmitLevelsOfDetail( const GfxWorld &world, BspWriter &bsp )
	{
		std::vector< DiskLodChain > chains;
		for ( const GfxWorldLodChain &chain : Elements( world.worldLodChains, world.worldLodChainCount ) )
			chains.push_back( { { chain.origin[0], chain.origin[1], chain.origin[2] }, chain.lastDist, chain.firstLodInfo, chain.lodInfoCount } );
		std::vector< DiskLodInfo > levels;
		for ( const GfxWorldLodInfo &level : Elements( world.worldLodInfos, world.worldLodInfoCount ) )
			levels.push_back( { level.dist, level.firstSurf, level.surfCount } );
		bsp.SetLump( LUMP_LODCHAINS, chains );
		bsp.SetLump( LUMP_LODINFOS, levels );
		bsp.SetLump( LUMP_LODSURFACES, Elements( world.worldLodSurfaces, world.worldLodSurfaceCount ) );
	}
#endif
}

bool HasMaterialLayers( const GfxWorld &world )
{
	return world.vertexLayerDataSize > SIZE_WITHOUT_LAYERS;
}

void EmitSurfaces( const GfxWorld &world, const MapLightmaps &lightmaps, MapMaterials &materials, BspWriter &bsp )
{
	SurfaceLumps lumps( world );
	const std::vector< size_t > places = PlacesOfSurfaces( world );
	const auto surfaces = Elements( world.dpvs.surfaces, world.surfaceCount );
	for ( const size_t place : places )
		lumps.Add( surfaces[place], lightmaps, materials );
	lumps.SetLightmapsOfPortals( surfaces, places, lightmaps );
	lumps.Emit( bsp );
	bsp.SetLump( LUMP_VERTEX_LAYER_DATA, Elements( world.vld.data, world.vertexLayerDataSize ) );
#ifdef GAME_COD5
	EmitLevelsOfDetail( world, bsp );
#endif
}

}
