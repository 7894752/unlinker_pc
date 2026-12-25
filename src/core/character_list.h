/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef CHARACTER_LIST_H
#define CHARACTER_LIST_H

#include "asset_index.h"

#include <vector>

/*
The scripts in raw/aitype, raw/character, raw/mptype and raw/xmodelalias were written by a tool together with an asset list of the same
name. A fastfile has only the script, but the script names everything that stood in the list.
*/
struct CharacterList
{
	AssetName listedAs;					// the zone list line that loads the list, such as "character,char_ger_ansel"
	std::vector< AssetName > assets;	// the lines of the list
};

// false when the asset is not such a script
bool ReadCharacterList( const ZoneAsset &asset, CharacterList &outList );

#endif
