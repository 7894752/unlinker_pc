/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_REFLECTIONS_H
#define MAP_REFLECTIONS_H

#include "core/dump.h"
#include "map_assets.h"
#include "map_bsp_writer.h"

namespace map_dump
{

// Writes the pictures of the reflection probes, and raw/reflections/reflections.csv which the linker needs for them.
bool EmitReflectionProbes( const GfxWorld &world, BspWriter &bsp, DumpContext &context );

}

#endif
