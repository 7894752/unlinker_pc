/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_SUN_H
#define MAP_SUN_H

#include "core/dump.h"
#include "engine.h"

namespace map_dump
{

// Writes raw/sun/<map>.sun, the settings of the sun and of its glare.
bool WriteSunFile( const GfxWorld &world, DumpContext &context );

}

#endif
