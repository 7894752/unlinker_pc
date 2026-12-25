/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_LEAFS_H
#define MAP_LEAFS_H

#include "map_assets.h"
#include "map_bsp_writer.h"

namespace map_dump
{

// Writes the leafs of the BSP tree, the lists of the brushes in them and the brush models.
void EmitLeafsAndModels( const MapAssets &map, BspWriter &bsp, DumpContext &context );

}

#endif
