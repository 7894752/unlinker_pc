/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_cells.h"

#include <algorithm>
#include <array>
#include <bit>
#include <iterator>
#include <limits>
#include <map>

namespace map_dump
{

namespace
{
	// Finds a plane of the map by its numbers. The portals have copies of their planes.
	class PlaneNumbers
	{
	public:
		explicit PlaneNumbers( std::span< const cplane_s > planes )
		{
			for ( size_t i = 0; i < planes.size(); ++i )
				m_numbers.emplace( Bits( planes[i].normal, planes[i].dist ), static_cast< int >( i ) );
		}

		// The number of the plane or -1
		int Find( const DpvsPlane &plane ) const
		{
			const auto found = m_numbers.find( Bits( plane.coeffs, -plane.coeffs[3] ) );
			return found == m_numbers.end() ? -1 : found->second;
		}

	private:
		using PlaneBits = std::array< uint32_t, 4 >;

		static PlaneBits Bits( const float normal[3], float distance )
		{
			return std::bit_cast< PlaneBits >( std::array< float, 4 >{ normal[0], normal[1], normal[2], distance } );
		}

		std::map< PlaneBits, int > m_numbers;
	};

	/*
	The linker hangs the static models into the tree of a cell. For them it adds nodes without surfaces and divides leafs, so that all
	surfaces of a leaf move into a single child. This takes both back.
	*/
	class SurfaceTree
	{
	public:
		explicit SurfaceTree( const GfxCell &cell ) :
			m_nodes( Elements( cell.aabbTree, cell.aabbTreeCount ) ),
			m_isUsed( m_nodes.size() )
		{
		}

		// The children of a node stand together, before the children of the first one.
		void AppendTo( std::vector< DiskGfxAabbTree > &trees )
		{
			if ( m_nodes.empty() )
			{
				trees.push_back( {} );
				return;
			}
			struct Place
			{
				const GfxAabbTree *node;
				size_t index;
			};
			std::vector< Place > open = { { &m_nodes[0], trees.size() } };
			trees.push_back( ToDisk( m_nodes[0] ) );
			while ( !open.empty() )
			{
				const Place place = open.back();
				open.pop_back();
				const std::vector< const GfxAabbTree * > children = OriginalChildren( *place.node );
				trees[place.index].childCount = static_cast< int >( children.size() );
				for ( size_t i = children.size(); i > 0; --i )
					open.push_back( { children[i - 1], trees.size() + i - 1 } );
				std::transform( children.begin(), children.end(), std::back_inserter( trees ), []( const GfxAabbTree *child ) { return ToDisk( *child ); } );
			}
		}

	private:
		static DiskGfxAabbTree ToDisk( const GfxAabbTree &node )
		{
			DiskGfxAabbTree disk = {};
			disk.firstSurface = node.surfaceCount ? node.startSurfIndex : 0;
			disk.surfaceCount = node.surfaceCount;
			return disk;
		}

		std::vector< const GfxAabbTree * > OriginalChildren( const GfxAabbTree &node )
		{
			std::vector< const GfxAabbTree * > children;
			const int first = IndexOf( reinterpret_cast< const GfxAabbTree * >( reinterpret_cast< uintptr_t >( &node ) + node.childrenOffset ), m_nodes );
			if ( first < 0 || node.childCount > m_nodes.size() - first )
				return children;
			for ( size_t i = first; i < static_cast< size_t >( first ) + node.childCount; ++i )
			{
				// In a damaged file a node can be the child of several others.
				if ( m_nodes[i].surfaceCount && !m_isUsed[i] )
					children.push_back( &m_nodes[i] );
				m_isUsed[i] = true;
			}
			if ( children.size() == 1 && children[0]->surfaceCount == node.surfaceCount )
				children.clear();
			return children;
		}

		std::span< const GfxAabbTree > m_nodes;
		std::vector< bool > m_isUsed;
	};

	class CellLumps
	{
	public:
		CellLumps( const GfxWorld &world, const clipMap_t &collision, BspWriter &bsp ) :
			m_bsp( bsp ),
			m_worldCells( Elements( world.cells, world.dpvsPlanes.cellCount ) ),
			m_planes( Elements( collision.planes, collision.planeCount ) )
		{
			for ( const GfxCell &cell : m_worldCells )
				Add( cell );
		}

		void Emit() const
		{
			m_bsp.SetLump( LUMP_CELLS, m_cells );
			m_bsp.SetLump( LUMP_AABBTREES, m_trees );
			m_bsp.SetLump( LUMP_PORTALS, m_portals );
			m_bsp.SetLump( LUMP_PORTALVERTS, m_portalVertices );
			m_bsp.SetLump( LUMP_CULLGROUPINDICES, m_cullGroups );
		}

	private:
		void Add( const GfxCell &cell )
		{
			DiskGfxCell &disk = m_cells.emplace_back();
			std::copy_n( cell.mins, 3, disk.mins );
			std::copy_n( cell.maxs, 3, disk.maxs );
			if ( m_trees.size() > std::numeric_limits< unsigned short >::max() )
				m_bsp.AddBrokenReference();
			std::fill_n( disk.aabbTreeIndex, 2, static_cast< unsigned short >( m_trees.size() ) );
			SurfaceTree( cell ).AppendTo( m_trees );

			const auto portals = Elements( cell.portals, cell.portalCount );
			disk.firstPortal = static_cast< int >( m_portals.size() );
			disk.portalCount = static_cast< int >( portals.size() );
			for ( const GfxPortal &portal : portals )
				Add( portal );

			const auto cullGroups = Elements( cell.cullGroups, cell.cullGroupCount );
			disk.firstCullGroup = static_cast< int >( m_cullGroups.size() );
			disk.cullGroupCount = static_cast< int >( cullGroups.size() );
			m_cullGroups.insert( m_cullGroups.end(), cullGroups.begin(), cullGroups.end() );

			// The linker gives a cell without probes the first one, which it makes itself.
			auto probes = Elements( cell.reflectionProbes, cell.reflectionProbeCount );
			if ( probes.size() == 1 && probes[0] == 0 )
				probes = {};
			disk.reflectionProbeCount = static_cast< byte >( std::min( probes.size(), std::size( disk.reflectionProbes ) ) );
			std::copy_n( probes.begin(), disk.reflectionProbeCount, disk.reflectionProbes );
		}

		void Add( const GfxPortal &portal )
		{
			const auto vertices = Elements( portal.vertices, portal.vertexCount );
			DiskGfxPortal &disk = m_portals.emplace_back();
			disk.planeIndex = m_planes.Find( portal.plane );
			if ( disk.planeIndex < 0 )
			{
				m_bsp.AddBrokenReference();
				disk.planeIndex = 0;
			}
			disk.cellIndex = m_bsp.Reference( portal.cell, m_worldCells );
			disk.firstPortalVertex = static_cast< int >( m_portalVertices.size() );
			disk.portalVertexCount = static_cast< int >( vertices.size() );
			for ( const auto &vertex : vertices )
				m_portalVertices.push_back( { vertex[0], vertex[1], vertex[2] } );
		}

		BspWriter &m_bsp;
		std::span< const GfxCell > m_worldCells;
		PlaneNumbers m_planes;
		std::vector< DiskGfxCell > m_cells;
		std::vector< DiskGfxAabbTree > m_trees;
		std::vector< DiskGfxPortal > m_portals;
		std::vector< std::array< float, 3 > > m_portalVertices;
		std::vector< int > m_cullGroups;
	};

	void EmitCullGroups( const GfxWorld &world, BspWriter &bsp )
	{
		std::vector< DiskGfxCullGroup > cullGroups;
		for ( const GfxCullGroup &cullGroup : Elements( world.dpvs.cullGroups, world.cullGroupCount ) )
		{
			DiskGfxCullGroup &disk = cullGroups.emplace_back();
			std::copy_n( cullGroup.mins, 3, disk.mins );
			std::copy_n( cullGroup.maxs, 3, disk.maxs );
			disk.firstSurface = cullGroup.surfaceCount ? cullGroup.startSurfIndex : 0;
			disk.surfaceCount = cullGroup.surfaceCount;
		}
		bsp.SetLump( LUMP_CULLGROUPS, cullGroups );
	}
}

void EmitCells( const GfxWorld &world, const clipMap_t &collision, BspWriter &bsp )
{
	EmitCullGroups( world, bsp );
	CellLumps( world, collision, bsp ).Emit();
}

}
