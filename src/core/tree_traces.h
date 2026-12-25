/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef TREE_TRACES_H
#define TREE_TRACES_H

#include "list_roles.h"

#include <vector>

/*
linker_pc divides the triangles of a rigid surface into a tree of boxes. The search for the best place to divide them (PickAabbSplitPlane)
reads a value that nobody has set when no triangle lies flat on an axis, so it sees what an earlier function has left on the stack. Loading
a map leaves a color there that is not a number when it is read as one (R_CreateDefaultProbe), and with that the linker does not divide
the triangles at all. The first tree that it does divide replaces the color by a number.

The place on the stack depends on how the model is loaded. A model with an undivided tree was therefore loaded before all models with a
divided one that were loaded in the same way, and this tells something about the zone file that the asset list alone does not show:

	- The effects of effects are loaded too deep for the color. When one of them has such a model, the zone file had a line for this effect
	- A tree cannot stay undivided directly behind the line of a model that was divided, and the first undivided one cannot stand behind any
	  such line. When it does, the lines of the divided models came from another file ("include"), which the linker reads one call deeper
*/

// effects that need a line, although the next asset with a line brings them along
std::vector< int > FindEffectsWithLine( const LoadedZone &zone, const std::vector< ListRole > &roles );

// a part of LoadedZone::allAssets, empty when first is not smaller than end
struct AssetRange
{
	int first = 0;
	int end = 0;
};

// the assets with lines that came from another file
AssetRange FindIncludedAssets( const LoadedZone &zone, const std::vector< ListRole > &roles );

#endif
