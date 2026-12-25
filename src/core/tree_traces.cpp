/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "tree_traces.h"

#include <unordered_set>

namespace
{
	// so many leafs, which are single triangles or pairs, stay together without a search
	constexpr unsigned int MAX_NODE_LEAFS = 16;

	// Kinds of trees that a model has, apart from small ones. A model can have both, then the undivided ones are its first trees
	struct Trees
	{
		bool hasUndivided = false;
		bool hasDivided = false;
		bool isShared = false;		// it has trees, but the linker built all of them for an earlier model
	};

	// The linker builds the trees of a file once, for the first model that uses it
	Trees CollisionTrees( const XModel &model, std::unordered_set< const void * > &seen )
	{
		Trees trees;
		for ( int i = 0; model.surfs && i < model.numsurfs; ++i )
		{
			const XSurface &surface = model.surfs[i];
			for ( unsigned int j = 0; surface.vertList && j < surface.vertListCount; ++j )
			{
				const auto *tree = static_cast< const XSurfaceCollisionTree * >( surface.vertList[j].collisionTree );
				if ( !tree || tree->leafCount <= MAX_NODE_LEAFS )
					continue;
				if ( !seen.insert( tree ).second )
					trees.isShared = true;
				else if ( tree->nodeCount == 1 )
					trees.hasUndivided = true;
				else
					trees.hasDivided = true;
			}
		}
		trees.isShared &= !trees.hasUndivided && !trees.hasDivided;
		return trees;
	}

	bool IsInList( const LoadedZone &zone, int asset )
	{
		return asset < static_cast< int >( zone.allAssets.size() ) && zone.allAssets[asset].topLevel;
	}

	// the place of the first model behind the map
	int BehindMap( const LoadedZone &zone )
	{
		int asset = 0;
		while ( IsInList( zone, asset ) && ( zone.allAssets[asset].type != ASSET_TYPE_GFXWORLD || IsStub( zone.allAssets[asset] ) ) )
			++asset;
		return asset + 1;
	}

	std::vector< Trees > TreesOfAssets( const LoadedZone &zone )
	{
		std::vector< Trees > trees( zone.allAssets.size() );
		std::unordered_set< const void * > seen;
		for ( size_t i = 0; i < zone.allAssets.size(); ++i )
		{
			if ( zone.allAssets[i].type == ASSET_TYPE_XMODEL && !IsStub( zone.allAssets[i] ) )
				trees[i] = CollisionTrees( *zone.allAssets[i].header.model, seen );
		}
		return trees;
	}
}

std::vector< int > FindEffectsWithLine( const LoadedZone &zone, const std::vector< ListRole > &roles )
{
	const std::vector< Trees > trees = TreesOfAssets( zone );
	std::vector< int > effects;
	std::unordered_set< int > loaded;	// the first asset that uses a model has loaded it
	const int behindMap = BehindMap( zone );
	int root = behindMap;				// the next asset with a line, it brings the assets before it along
	for ( int asset = behindMap; IsInList( zone, asset ); ++asset )
	{
		while ( IsInList( zone, root ) && ( root < asset || !roles[root].needsLine ) )
			++root;
		if ( !IsInList( zone, root ) )
			break;

		bool hasUndividedTree = false;
		for ( int used : zone.allAssets[asset].uses )
		{
			if ( used >= behindMap && used < asset && !roles[used].needsLine && loaded.insert( used ).second )
				hasUndividedTree |= trees[used].hasUndivided;
		}
		if ( hasUndividedTree && asset != root && zone.allAssets[asset].type == ASSET_TYPE_FX && zone.allAssets[root].type == ASSET_TYPE_FX )
			effects.push_back( asset );
	}
	return effects;
}

AssetRange FindIncludedAssets( const LoadedZone &zone, const std::vector< ListRole > &roles )
{
	const std::vector< Trees > treesOfAssets = TreesOfAssets( zone );
	AssetRange divided;		// models with lines since the map or since the last undivided tree
	Trees previousLine;
	bool isFirst = true;	// nothing has used up what the map left on the stack
	for ( int asset = BehindMap( zone ); IsInList( zone, asset ); ++asset )
	{
		if ( !roles[asset].needsLine )
			continue;
		const Trees &trees = treesOfAssets[asset];
		if ( trees.isShared )
			continue;
		if ( trees.hasUndivided )
		{
			// later on, other assets between the two models can leave something on the stack themselves
			if ( previousLine.hasDivided || ( isFirst && divided.end > 0 ) )
				return divided;
			isFirst = false;
			divided = {};
		}
		if ( trees.hasDivided )
		{
			if ( divided.end == 0 )
				divided.first = asset;
			divided.end = asset + 1;
		}
		previousLine = trees;
	}
	return {};
}
