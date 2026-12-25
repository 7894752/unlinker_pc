/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_CELLS_H
#define MAP_CELLS_H

#include "map_assets.h"
#include "map_bsp_writer.h"

namespace map_dump
{

// Writes the cells between the portals with their portals, cull groups and trees of surfaces.
void EmitCells( const GfxWorld &world, const clipMap_t &collision, BspWriter &bsp );

}

#endif
