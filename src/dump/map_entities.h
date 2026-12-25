/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_ENTITIES_H
#define MAP_ENTITIES_H

#include "core/dump.h"
#include "map_assets.h"

#include <string>

namespace map_dump
{

// All entities of the map: the text that the linker kept and the entities that it turned into other data.
std::string EntityText( const MapAssets &map, DumpContext &context );

}

#endif
