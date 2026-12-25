/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_collision.h"

#include <algorithm>

namespace map_dump
{

namespace
{
	constexpr int AXIAL_SIDE_COUNT = 6;

	// The layout in the file. World at War has its fields in another order in memory.
	struct DiskCollisionAabbTree
	{
		float origin[3];
		float halfSize[3];
		unsigned short materialIndex;
		unsigned short childCount;
		CollisionAabbTreeIndex u;
	};

	void EmitPlanes( const clipMap_t &collision, BspWriter &bsp )
	{
		std::vector< dplane_t > planes;
		for ( const cplane_s &plane : Elements( collision.planes, collision.planeCount ) )
			planes.push_back( { { plane.normal[0], plane.normal[1], plane.normal[2] }, plane.dist } );
		bsp.SetLump( LUMP_PLANES, planes );
	}

	class BrushSides
	{
	public:
		BrushSides( const clipMap_t &collision, BspWriter &bsp ) :
			m_bsp( bsp ),
			m_planes( Elements( collision.planes, collision.planeCount ) ),
			m_sidesOfAllBrushes( Elements( collision.brushsides, collision.numBrushSides ) )
		{
		}

		// Returns the sides of this brush. The result is valid until the next call.
		std::span< const dbrushside_t > Add( const cbrush_t &brush )
		{
			const size_t first = m_sides.size();
			AddAxialSides( brush );
			AddOtherSides( brush );
			return std::span( m_sides ).subspan( first );
		}

		void Emit() const
		{
			m_bsp.SetLump( LUMP_BRUSHSIDES, m_sides );
			m_bsp.SetLump( LUMP_BRUSHSIDEEDGECOUNTS, m_edgeCounts );
		}

	private:
		void AddAxialSides( const cbrush_t &brush )
		{
			for ( int axis = 0; axis < 3; ++axis )
			{
				const float distances[2] = { brush.mins[axis], brush.maxs[axis] };
				for ( int end = 0; end < 2; ++end )
				{
					dbrushside_t side;
					side.u.planeDist = distances[end];
					side.shaderNum = brush.axialMaterialNum[end][axis];
					m_sides.push_back( side );
					m_edgeCounts.push_back( brush.edgeCount[end][axis] );
				}
			}
		}

		void AddOtherSides( const cbrush_t &brush )
		{
			const int first = IndexOf( brush.sides, m_sidesOfAllBrushes );
			if ( first < 0 )
				return;
			const size_t count = std::min< size_t >( brush.numsides, m_sidesOfAllBrushes.size() - first );
			for ( const cbrushside_t &brushSide : m_sidesOfAllBrushes.subspan( first, count ) )
			{
				dbrushside_t side;
				side.u.planeNum = m_bsp.Reference( brushSide.plane, m_planes );
				side.shaderNum = brushSide.materialNum;
				m_sides.push_back( side );
				m_edgeCounts.push_back( brushSide.edgeCount );
			}
		}

		BspWriter &m_bsp;
		std::span< const cplane_s > m_planes;
		std::span< const cbrushside_t > m_sidesOfAllBrushes;
		std::vector< dbrushside_t > m_sides;
		std::vector< uint8_t > m_edgeCounts;
	};

	void EmitBrushes( const clipMap_t &collision, const MapMaterials &materials, BspWriter &bsp )
	{
		std::vector< dbrush_t > brushes;
		BrushSides sides( collision, bsp );
		for ( const cbrush_t &brush : Elements( collision.brushes, collision.numBrushes ) )
		{
			const auto sidesOfBrush = sides.Add( brush );
			brushes.push_back( { static_cast< short >( sidesOfBrush.size() ),
				static_cast< short >( materials.IndexForBrush( brush.contents, sidesOfBrush ) ) } );
		}
		bsp.SetLump( LUMP_BRUSHES, brushes );
		sides.Emit();
		bsp.SetLump( LUMP_BRUSHEDGES, Elements( collision.brushEdges, collision.numBrushEdges ) );

#ifdef GAME_COD5
		std::vector< uint8_t > vertexCounts;
		for ( const cbrush_t &brush : Elements( collision.brushes, collision.numBrushes ) )
			vertexCounts.push_back( static_cast< uint8_t >( brush.numverts ) );
		bsp.SetLump( LUMP_BRUSHVERTSCOUNTS, vertexCounts );
		bsp.SetLump( LUMP_BRUSHVERTS, Elements( collision.brushVerts, collision.numBrushVerts ) );
#endif
	}

	// The linker does not read the bounds of the nodes.
	void EmitNodes( const clipMap_t &collision, BspWriter &bsp )
	{
		const auto planes = Elements( collision.planes, collision.planeCount );
		std::vector< dnode_t > nodes;
		for ( const cNode_t &node : Elements( collision.nodes, collision.numNodes ) )
		{
			dnode_t &out = nodes.emplace_back();
			out.planeNum = bsp.Reference( node.plane, planes );
			std::copy_n( node.children, 2, out.children );
		}
		bsp.SetLump( LUMP_NODES, nodes );
	}

	void EmitPartitions( const clipMap_t &collision, BspWriter &bsp )
	{
		const auto borders = Elements( collision.borders, collision.borderCount );
		static_assert( sizeof( CollisionBorder ) == sizeof( dcollisionBorder_t ) );
		bsp.SetLump( LUMP_COLLISIONBORDERS, borders );

		std::vector< dcollisionPartition_t > partitions;
		int nextBorder = 0;
		for ( const CollisionPartition &partition : Elements( collision.partitions, collision.partitionCount ) )
		{
			dcollisionPartition_t &out = partitions.emplace_back();
			out.triCount = partition.triCount;
			out.borderCount = partition.borderCount;
			out.firstTri = partition.firstTri;
			// A partition without borders has the place where they would stand, which can be behind the last border of the map.
			if ( partition.borderCount )
				nextBorder = bsp.Reference( partition.borders, borders );
			out.firstBorder = nextBorder;
			nextBorder += partition.borderCount;
#ifdef GAME_COD5
			out.nuinds = partition.firstVertSegment;
			out.fuind = partition.firstTriSegment;
#endif
		}
		bsp.SetLump( LUMP_COLLISIONPARTITIONS, partitions );
	}

	void EmitAabbTrees( const clipMap_t &collision, BspWriter &bsp )
	{
		std::vector< DiskCollisionAabbTree > trees;
		for ( const CollisionAabbTree &tree : Elements( collision.aabbTrees, collision.aabbTreeCount ) )
		{
			DiskCollisionAabbTree &out = trees.emplace_back();
			std::copy_n( tree.origin, 3, out.origin );
			std::copy_n( tree.halfSize, 3, out.halfSize );
			out.materialIndex = tree.materialIndex;
			out.childCount = tree.childCount;
			out.u = tree.u;
		}
		bsp.SetLump( LUMP_COLLISIONAABBS, trees );
	}

	void EmitMeshes( const clipMap_t &collision, BspWriter &bsp )
	{
		const unsigned int indexCount = 3u * collision.triCount;
		const unsigned int edgeBitWords = ( indexCount + 31 ) / 32;		// one bit for every edge of a triangle
		bsp.SetLump( LUMP_LEAFSURFACES, Elements( collision.leafsurfaces, collision.numLeafSurfaces ) );
		bsp.SetLump( LUMP_COLLISIONVERTS, Elements( collision.verts, collision.vertCount ) );
#ifdef GAME_COD5
		bsp.SetLump( LUMP_UINDS, Elements( collision.uinds, collision.nuinds ) );
#endif
		bsp.SetLump( LUMP_COLLISIONTRIS, Elements( collision.triIndices, indexCount ) );
		bsp.SetLump( LUMP_COLLISIONEDGEWALKABLE, Elements( collision.triEdgeIsWalkable, 4 * edgeBitWords ) );
		EmitPartitions( collision, bsp );
		EmitAabbTrees( collision, bsp );
	}

	// A map without this data has one cluster that sees everything. The linker makes it itself.
	void EmitVisibility( const clipMap_t &collision, BspWriter &bsp )
	{
		if ( !collision.vised )
			return;
		std::vector< uint8_t > visibility;
		AppendPod( visibility, collision.numClusters );
		AppendPod( visibility, collision.clusterBytes );
		AppendBytes( visibility, collision.visibility, static_cast< size_t >( collision.numClusters ) * collision.clusterBytes );
		bsp.SetLump( LUMP_VISIBILITY, std::move( visibility ) );
	}
}

void EmitCollision( const clipMap_t &collision, const MapMaterials &materials, BspWriter &bsp )
{
	EmitPlanes( collision, bsp );
	EmitBrushes( collision, materials, bsp );
	EmitNodes( collision, bsp );
	EmitMeshes( collision, bsp );
	EmitVisibility( collision, bsp );
}

}
