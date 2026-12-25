/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_leafs.h"
#include "map_brush_trees.h"

#include <algorithm>
#include <utility>
#include <vector>

namespace map_dump
{

namespace
{
	constexpr int OUTSIDE = -1;

	struct BrushRange
	{
		unsigned int first;
		unsigned int count;
	};

	// The brushes of a model have consecutive numbers. The world has the first ones.
	std::vector< BrushRange > BrushesOfModels( const clipMap_t &collision, BrushTrees &trees )
	{
		const auto models = Elements( collision.cmodels, collision.numSubModels );
		std::vector< BrushRange > ranges( models.size() );
		unsigned int worldBrushCount = collision.numBrushes;
		unsigned int end = 0;
		for ( size_t i = 1; i < models.size(); ++i )
		{
			const std::vector< uint16_t > brushes = trees.BrushesOfModel( models[i].leaf.leafBrushNode );
			ranges[i] = { end, static_cast< unsigned int >( brushes.size() ) };
			if ( brushes.empty() )
				continue;
			ranges[i].first = brushes.front();
			end = ranges[i].first + ranges[i].count;
			worldBrushCount = std::min( worldBrushCount, ranges[i].first );
		}
		if ( !ranges.empty() )
			ranges[0] = { 0, worldBrushCount };
		return ranges;
	}

	// A place in the BSP tree of the collision and in the shorter one of the renderer
	struct TreePosition
	{
		int node;			// negative for a leaf
		size_t entry;
		bool isCellKnown;
		int cell;
	};

	struct LeafPlace
	{
		bool isInWorld = false;		// the other leafs belong to brush models; the map compiler leaves their cell and their cluster at zero
		int cell = 0;
	};

	// The renderer does not store the leafs. Where all leafs below a node lie in the same cell, its tree ends with the number of that cell.
	std::vector< LeafPlace > PlacesOfLeafs( const clipMap_t &collision, const GfxWorld &world )
	{
		const auto nodes = Elements( collision.nodes, collision.numNodes );
		const auto entries = Elements( world.dpvsPlanes.nodes, world.nodeCount );
		std::vector< LeafPlace > places( Elements( collision.leafs, collision.numLeafs ).size() );
		std::vector< bool > visited( nodes.size() );
		std::vector< TreePosition > open = { { 0, 0, false, 0 } };
		while ( !open.empty() )
		{
			TreePosition position = open.back();
			open.pop_back();
			if ( !position.isCellKnown )
			{
				if ( position.entry >= entries.size() )
					continue;
				position.isCellKnown = entries[position.entry] <= world.dpvsPlanes.cellCount;
				position.cell = entries[position.entry] - 1;
			}
			if ( position.node < 0 )
			{
				const size_t leaf = -( position.node + 1 );
				if ( position.isCellKnown && leaf < places.size() )
					places[leaf] = { true, position.cell };
				continue;
			}
			const size_t index = position.node;
			if ( index >= nodes.size() || visited[index] )
				continue;
			visited[index] = true;
			size_t children[2] = {};
			if ( !position.isCellKnown )
			{
				if ( position.entry + 1 >= entries.size() )
					continue;
				children[0] = position.entry + 2;
				children[1] = position.entry + entries[position.entry + 1];
			}
			for ( int side = 0; side < 2; ++side )
				open.push_back( { nodes[index].children[side], children[side], position.isCellKnown, position.cell } );
		}
		return places;
	}

#ifdef GAME_COD4
	// The linker does not store the clusters of a singleplayer map. The map compiler counts the leafs of the world that are not outside.
	void NumberClusters( const std::vector< LeafPlace > &places, std::vector< DiskLeaf > &leafs )
	{
		int count = 0;
		for ( size_t i = 0; i < places.size(); ++i )
		{
			if ( places[i].isInWorld )
				leafs[i].cluster = places[i].cell == OUTSIDE ? OUTSIDE : count++;
		}
	}
#endif

	void EmitLeafs( const MapAssets &map, unsigned int worldBrushCount, BrushTrees &trees, BspWriter &bsp )
	{
		const clipMap_t &collision = *map.collision;
		const std::vector< LeafPlace > places = PlacesOfLeafs( collision, *map.world );
		const auto collisionLeafs = Elements( collision.leafs, collision.numLeafs );
		const std::vector< std::vector< uint16_t > > brushesOfLeafs = trees.BrushesOfLeafs( collisionLeafs, worldBrushCount );
		std::vector< DiskLeaf > leafs;
		std::vector< int > leafBrushes;
		for ( const cLeaf_t &leaf : collisionLeafs )
		{
			const std::vector< uint16_t > &brushes = brushesOfLeafs[leafs.size()];
			const int cell = places[leafs.size()].cell;
			leafs.push_back( { static_cast< unsigned int >( leaf.cluster ), leaf.firstCollAabbIndex, leaf.collAabbCount,
				static_cast< unsigned int >( leafBrushes.size() ), static_cast< unsigned int >( brushes.size() ), static_cast< unsigned int >( cell ) } );
			leafBrushes.insert( leafBrushes.end(), brushes.begin(), brushes.end() );
		}
#ifdef GAME_COD4
		if ( !map.isMultiplayer )
			NumberClusters( places, leafs );
#endif
		bsp.SetLump( LUMP_LEAFS, leafs );
		bsp.SetLump( LUMP_LEAFBRUSHES, leafBrushes );
	}

	void EmitModels( const MapAssets &map, const std::vector< BrushRange > &brushes, BspWriter &bsp )
	{
		const auto collisionModels = Elements( map.collision->cmodels, map.collision->numSubModels );
		const auto leafs = Elements( map.collision->leafs, map.collision->numLeafs );
		std::vector< DiskModel > models;
		unsigned short surfaceEnd = 0;
		for ( const GfxBrushModel &model : Elements( map.world->models, map.world->modelCount ) )
		{
			const size_t index = models.size();
			DiskModel &out = models.emplace_back();
			std::copy_n( model.bounds[0], 3, out.mins );
			std::copy_n( model.bounds[1], 3, out.maxs );
			const unsigned short firstSurface = model.surfaceCount ? static_cast< unsigned short >( model.startSurfIndex ) : surfaceEnd;
			const unsigned short surfaceCount = static_cast< unsigned short >( model.surfaceCount );
			surfaceEnd = static_cast< unsigned short >( firstSurface + surfaceCount );
			// The second value of each pair belongs to the surfaces without material layers
			std::fill_n( out.firstTriSoup, 2, firstSurface );
			std::fill_n( out.triSoupCount, 2, surfaceCount );
			if ( index >= collisionModels.size() )
				continue;
			out.firstBrush = brushes[index].first;
			out.numBrushes = brushes[index].count;
			// The world has the values of its first leaf, which is the second one of the file. Nothing reads them.
			const cLeaf_t *leaf = index > 0 ? &collisionModels[index].leaf : leafs.size() > 1 ? &leafs[1] : nullptr;
			if ( !leaf )
				continue;
			out.firstSurface = leaf->firstCollAabbIndex;
			out.numSurfaces = leaf->collAabbCount;
		}
		bsp.SetLump( LUMP_MODELS, models );
	}
}

void EmitLeafsAndModels( const MapAssets &map, BspWriter &bsp, DumpContext &context )
{
	BrushTrees trees( *map.collision );
	const std::vector< BrushRange > brushesOfModels = BrushesOfModels( *map.collision, trees );
	const unsigned int worldBrushCount = brushesOfModels.empty() ? map.collision->numBrushes : brushesOfModels[0].count;
	EmitLeafs( map, worldBrushCount, trees, bsp );
	EmitModels( map, brushesOfModels, bsp );
	if ( trees.OverwrittenBrushes() > 0 )
	{
		context.Loss( "leafs", "a fault of the linker replaced " + std::to_string( trees.OverwrittenBrushes() ) +
			" brushes in the lists of the leafs by flat brushes of other leafs; the numbers of these brushes are unknown" );
	}
}

}
