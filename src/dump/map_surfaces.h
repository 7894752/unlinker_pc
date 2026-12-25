/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_SURFACES_H
#define MAP_SURFACES_H

#include "map_lightmaps.h"
#include "map_materials.h"

namespace map_dump
{

// False when all surfaces of the map have simple materials, which do not mix several ones.
bool HasMaterialLayers( const GfxWorld &world );

// Writes the drawn surfaces of the world and of the brush models with their vertices.
void EmitSurfaces( const GfxWorld &world, const MapLightmaps &lightmaps, MapMaterials &materials, BspWriter &bsp );

}

#endif
