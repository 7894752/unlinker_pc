/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_BRUSH_TREES_H
#define MAP_BRUSH_TREES_H

#include "engine.h"

#include <cstdint>
#include <span>
#include <vector>

namespace map_dump
{

/*
The linker sorts the brushes of every leaf and of every brush model into a tree of its own, inside the list that the map compiler made. This
finds the lists again.

A flat brush in the plane of a split belongs to both sides, but the linker makes no room for the second one. The list becomes longer, and its
end overwrites the first brushes of the next leaf before these are sorted. The new fastfile only gets the same trees when every list has the
length and the order that it had before.
*/
class BrushTrees
{
public:
	explicit BrushTrees( const clipMap_t &collision );

	// The brushes of a brush model, sorted by number
	std::vector< uint16_t > BrushesOfModel( int root );

	// The lists of all leafs. The world has the first brushes of the map.
	std::vector< std::vector< uint16_t > > BrushesOfLeafs( std::span< const cLeaf_t > leafs, unsigned int worldBrushCount );

	// Number of brushes that the linker overwrote. Another one stands in their place.
	size_t OverwrittenBrushes() const { return m_overwrittenBrushes; }

private:
	using List = std::vector< uint16_t >;

	struct Tree
	{
		int root = 0;
		size_t start = 0;		// place of its list in the lists of all leafs
		List brushes;			// as the linker left them
	};

	Tree ReadTree( int root );
	void SortAsMapCompiler( List &brushes, unsigned int worldBrushCount ) const;
	List ListBefore( List brushes, const List &overwritten, size_t count, unsigned int worldBrushCount ) const;
	bool SortIntoTree( const List &list, const Tree &tree, List &outBrushes ) const;

	std::span< const cLeafBrushNode_s > m_nodes;
	std::span< const cbrush_t > m_brushes;
	std::span< const uint16_t > m_leafBrushes;
	std::vector< bool > m_visited;		// a node belongs to one tree only
	size_t m_brushesLeft;				// a damaged file could list the same brushes again and again
	size_t m_overwrittenBrushes = 0;
};

}

#endif
