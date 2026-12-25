/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef LIST_ROLES_H
#define LIST_ROLES_H

#include "asset_index.h"

#include <vector>

/*
What linker_pc does on its own when it loads an asset. The zone list of a fastfile names only a few assets, everything else comes
along because one of them uses it.
*/

struct ListRole
{
	bool needsLine = false;			// no other asset brings this one along
	bool isCharacterList = false;	// a character script that was loaded with its list, not as a plain raw file
};

class EffectOrder;

/*
The linker does not list an asset that an "ignore" line names, except materials and what they and effects bring along. So when the asset list
has another asset of another fastfile, this one was loaded before the "ignore" lines were read. The same goes for an effect of another fastfile
that nothing uses. Returns the places of these assets in the asset list.
*/
std::vector< int > FindEarlyAssets( const LoadedZone &zone, const AssetIndex &index );

// The role of every entry of LoadedZone::allAssets in the zone list. Finds the order of the elements of all effects on the way.
// earlyAssets: assets of other fastfiles that need a line, too
std::vector< ListRole > FindListRoles( const LoadedZone &zone, const AssetIndex &index, EffectOrder &effectOrder, const std::vector< int > &earlyAssets );

#endif
