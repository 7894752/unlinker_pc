/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_DYN_ENTITIES_H
#define MAP_DYN_ENTITIES_H

#include "core/dump.h"
#include "engine.h"
#include "map_entity_text.h"

#include <vector>

namespace map_dump
{

// The dyn_model and dyn_brushmodel entities of a map, in an order that the linker sorts back into the stored one.
std::vector< RemovedEntity > DynamicEntities( const clipMap_t &collision, const DumpContext &context );

}

#endif
