/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_GROUND_H
#define MAP_GROUND_H

#include "map_materials.h"

namespace map_dump
{

#ifdef GAME_COD5
// Writes the height map of the water and the cells of the ground that flamethrowers can burn.
void EmitWaterAndBurnableGround( const ComWorld &ground, const GfxWorld &world, MapMaterials &materials, BspWriter &bsp );
#endif

}

#endif
