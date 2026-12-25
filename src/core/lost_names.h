/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef LOST_NAMES_H
#define LOST_NAMES_H

#include "asset_index.h"

#include <string>
#include <vector>

// Names that a fastfile does not have, as far as something else in it shows them

// "mp" or "sp": the folder below raw/weapons that a weapon was loaded from
std::string WeaponFolder( const LoadedZone &zone, const WeaponDef &weapon );

/*
The zone list line "ui_map,maps/mp_dome.csv" of a load screen names a file with the materials of three pictures. The linker stores a copy
of each material under the name "$" + key, so the name that stood in the file is lost.
*/
struct LoadScreenPicture
{
	int asset;				// the copy, index into LoadedZone::allAssets
	std::string key;		// "levelBriefing"
	std::string material;	// a name for the original material
};

std::vector< LoadScreenPicture > FindLoadScreenPictures( const LoadedZone &zone );

#endif
