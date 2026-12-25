/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_LIGHTS_H
#define MAP_LIGHTS_H

#include "core/dump.h"
#include "map_assets.h"
#include "map_bsp_writer.h"
#include "map_entity_text.h"

#include <vector>

namespace map_dump
{

// Writes the primary lights, the regions they reach, the light grid and the coronas.
void EmitLights( const ComWorld &lights, const GfxWorld &world, BspWriter &bsp, DumpContext &context );

// The entities at which the primary lights point, as far as the linker has removed them. `entities` are the ones that it kept.
std::vector< RemovedEntity > LightTargets( const ComWorld &lights, const std::vector< MapEntity > &entities );

}

#endif
