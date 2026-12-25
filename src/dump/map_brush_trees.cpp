/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_brush_trees.h"
#include "map_assets.h"

#include <algorithm>
#include <utility>

namespace map_dump
{

BrushTrees::BrushTrees( const clipMap_t &collision ) :
	m_nodes( Elements( collision.leafbrushNodes, collision.leafbrushNodesCount ) ),
	m_brushes( Elements( collision.brushes, collision.numBrushes ) ),
	m_leafBrushes( Elements( collision.leafbrushes, collision.numLeafBrushes ) ),
	m_visited( m_nodes.size() ),
	m_brushesLeft( 2 * ( size_t( collision.numLeafBrushes ) + collision.numBrushes ) )
{
}

BrushTrees::Tree BrushTrees::ReadTree( int root )
{
	Tree tree;
	tree.root = root;
	std::vector< size_t > open;
	if ( root > 0 )
		open.push_back( root );
	while ( !open.empty() )
	{
		const size_t index = open.back();
		open.pop_back();
		if ( index >= m_nodes.size() || m_visited[index] )
			continue;
		m_visited[index] = true;
		const cLeafBrushNode_s &node = m_nodes[index];
		if ( node.leafBrushCount <= 0 )
		{
			// the linker sorts the brushes on both sides of the plane first, then those in front of it and those behind it
			open.push_back( index + node.data.children.childOffset[1] );
			open.push_back( index + node.data.children.childOffset[0] );
			if ( node.leafBrushCount < 0 )
				open.push_back( index + 1 );
			continue;
		}
		if ( tree.brushes.empty() )
			tree.start = std::max( IndexOf( node.data.leaf.brushes, m_leafBrushes ), 0 );
		for ( const uint16_t brush : Elements( node.data.leaf.brushes, node.leafBrushCount ) )
		{
			if ( brush >= m_brushes.size() || m_brushesLeft == 0 )
				continue;
			--m_brushesLeft;
			tree.brushes.push_back( brush );
		}
	}
	return tree;
}

std::vector< uint16_t > BrushTrees::BrushesOfModel( int root )
{
	List brushes = ReadTree( root ).brushes;
	std::sort( brushes.begin(), brushes.end() );
	brushes.erase( std::unique( brushes.begin(), brushes.end() ), brushes.end() );
	return brushes;
}

/*
The map compiler puts every brush at the front of the lists of its leafs: first the structural brushes of the world, then the detail brushes.
The brushes of other models are not divided. The linker prefers the first of several equally good ways to split a leaf, so its trees depend on
this order.
*/
void BrushTrees::SortAsMapCompiler( List &brushes, unsigned int worldBrushCount ) const
{
	constexpr int DETAIL_CONTENTS = CONTENTS_DETAIL | CONTENTS_MISSILECLIP | CONTENTS_VEHICLECLIP | CONTENTS_AI_NOSIGHT |
		CONTENTS_CLIPSHOT | CONTENTS_PLAYERCLIP | CONTENTS_MONSTERCLIP;
	const auto isDetail = [&]( uint16_t brush )
	{
		return brush < worldBrushCount && ( m_brushes[brush].contents & DETAIL_CONTENTS ) != 0;
	};
	std::sort( brushes.begin(), brushes.end(), [&]( uint16_t a, uint16_t b )
	{
		return std::pair( isDetail( a ), a ) > std::pair( isDetail( b ), b );
	} );
}

// The list of a leaf before it was sorted into the tree with these brushes. The leaf before had written over its first brushes.
BrushTrees::List BrushTrees::ListBefore( List brushes, const List &overwritten, size_t count, unsigned int worldBrushCount ) const
{
	for ( const uint16_t brush : overwritten )
	{
		if ( const auto place = std::ranges::find( brushes, brush ); place != brushes.end() )
			brushes.erase( place );
	}
	SortAsMapCompiler( brushes, worldBrushCount );
	brushes.erase( std::unique( brushes.begin(), brushes.end() ), brushes.end() );
	if ( overwritten.size() + brushes.size() > count )	// a flat brush among the first ones is there twice, too
		std::erase_if( brushes, [&]( uint16_t brush ) { return std::ranges::find( overwritten, brush ) != overwritten.end(); } );
	brushes.insert( brushes.begin(), overwritten.begin(), overwritten.end() );
	return brushes;
}

// Divides a list like the linker, with the planes of the tree. False if the lists of the tree have other lengths.
bool BrushTrees::SortIntoTree( const List &list, const Tree &tree, List &outBrushes ) const
{
	struct Part
	{
		size_t node;
		List brushes;
	};
	outBrushes.clear();
	std::vector< Part > open = { { static_cast< size_t >( tree.root ), list } };
	while ( !open.empty() )
	{
		const Part part = std::move( open.back() );
		open.pop_back();
		if ( part.node >= m_nodes.size() || part.brushes.empty() || open.size() + outBrushes.size() + part.brushes.size() > tree.brushes.size() )
			return false;
		const cLeafBrushNode_s &node = m_nodes[part.node];
		if ( node.leafBrushCount > 0 )
		{
			if ( part.brushes.size() != static_cast< size_t >( node.leafBrushCount ) )
				return false;
			outBrushes.insert( outBrushes.end(), part.brushes.begin(), part.brushes.end() );
			continue;
		}
		if ( node.axis > 2 )
			return false;
		Part middle{ part.node + 1, {} };
		Part front{ part.node + node.data.children.childOffset[0], {} };
		Part back{ part.node + node.data.children.childOffset[1], {} };
		for ( const uint16_t brush : part.brushes )
		{
			const bool isInFront = m_brushes[brush].mins[node.axis] >= node.data.children.dist;
			const bool isBehind = m_brushes[brush].maxs[node.axis] <= node.data.children.dist;
			if ( isInFront )
				front.brushes.push_back( brush );
			if ( isBehind )
				back.brushes.push_back( brush );
			if ( !isInFront && !isBehind )
				middle.brushes.push_back( brush );
		}
		if ( middle.brushes.empty() != ( node.leafBrushCount == 0 ) )
			return false;
		open.push_back( std::move( back ) );
		open.push_back( std::move( front ) );
		if ( !middle.brushes.empty() )
			open.push_back( std::move( middle ) );
	}
	return outBrushes.size() == tree.brushes.size();
}

std::vector< std::vector< uint16_t > > BrushTrees::BrushesOfLeafs( std::span< const cLeaf_t > leafs, unsigned int worldBrushCount )
{
	std::vector< Tree > trees;
	for ( const cLeaf_t &leaf : leafs )
		trees.push_back( ReadTree( leaf.leafBrushNode ) );

	std::vector< List > lists( trees.size() );
	List overwritten;	// what the leafs before left at the start of the next list
	for ( size_t i = 0; i < trees.size(); ++i )
	{
		const Tree &tree = trees[i];
		if ( tree.brushes.empty() )
			continue;
		const auto next = std::find_if( trees.begin() + i + 1, trees.end(), []( const Tree &other ) { return !other.brushes.empty(); } );
		const size_t end = next != trees.end() ? next->start : m_leafBrushes.size();
		const size_t count = end > tree.start ? std::min( end - tree.start, tree.brushes.size() ) : tree.brushes.size();
		const List first( overwritten.begin(), overwritten.begin() + std::min( overwritten.size(), count ) );
		overwritten.erase( overwritten.begin(), overwritten.begin() + first.size() );
		m_overwrittenBrushes += first.size();
		lists[i] = ListBefore( tree.brushes, first, count, worldBrushCount );
		if ( count == tree.brushes.size() )
			continue;

		// The next leaf sorted its list after this one, so that the last brush of this list can have another place there.
		List last( tree.brushes.begin() + count, tree.brushes.end() );
		std::vector< List > possible = { last };
		if ( last.size() == 1 && next != trees.end() )
		{
			for ( const uint16_t brush : next->brushes )
				possible.push_back( { brush } );
		}
		for ( const List &ending : possible )
		{
			List brushes( tree.brushes.begin(), tree.brushes.begin() + count );
			brushes.insert( brushes.end(), ending.begin(), ending.end() );
			const List list = ListBefore( brushes, first, count, worldBrushCount );
			List sorted;
			if ( list.size() == count && SortIntoTree( list, tree, sorted ) && sorted == brushes )
			{
				lists[i] = list;
				last = ending;
				break;
			}
		}
		overwritten.resize( std::max( overwritten.size(), last.size() ) );
		std::copy( last.begin(), last.end(), overwritten.begin() );
	}
	return lists;
}

}
