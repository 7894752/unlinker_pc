/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_COLLISION_H
#define MAP_COLLISION_H

#include "map_bsp_writer.h"
#include "map_materials.h"

namespace map_dump
{

// Writes the planes, brushes, nodes, collision meshes and the visibility.
void EmitCollision( const clipMap_t &collision, const MapMaterials &materials, BspWriter &bsp );

}

#endif
