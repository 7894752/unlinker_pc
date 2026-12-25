/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef IGNORE_LIST_H
#define IGNORE_LIST_H

#include "asset_index.h"
#include "output_folder.h"

#include <string>
#include <vector>

/*
A fastfile leaves out what the fastfiles have that the game loads before it, such as common_mp. For the linker these assets stand in ignore
lists. The asset list of another fastfile serves as one, so unlink those into the same folder first. Without them only the assets are
known that this fastfile names.
*/
struct IgnoreLists
{
	std::vector< std::string > lines;			// "ignore,common_mp" for the zone list
	std::vector< std::string > missingZones;	// fastfiles whose asset lists were not in the folder, empty when nothing is missing
	size_t foreignAssets = 0;
};

// assetList: the lines of the asset list of this zone
bool WriteIgnoreLists( OutputFolder &out, const LoadedZone &zone, const AssetIndex &index, const std::vector< std::string > &assetList, IgnoreLists &outLists );

#endif
