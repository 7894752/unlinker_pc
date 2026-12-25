/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_PATHS_H
#define MAP_PATHS_H

#include "core/dump.h"
#include "engine.h"
#include "map_bsp_writer.h"

namespace map_dump
{

// The links between the path nodes and the nodes that can see each other. The nodes themselves are entities.
void EmitPaths( const PathData &paths, BspWriter &bsp, DumpContext &context );

}

#endif
