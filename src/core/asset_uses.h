/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef ASSET_USES_H
#define ASSET_USES_H

#include "asset_index.h"

#include <string_view>
#include <vector>

// all technique sets that a material with this one brings along
std::vector< AssetName > TechniqueSetsOfMaterial( std::string_view techniqueSet );

// assets that the linker looks up by name while it loads this one; a fastfile keeps no pointer to them
std::vector< AssetName > AssetsUsedByName( const LoadedZone &zone, const AssetIndex &index, const ZoneAsset &asset );

#endif
