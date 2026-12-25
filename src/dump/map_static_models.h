/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_STATIC_MODELS_H
#define MAP_STATIC_MODELS_H

#include "core/dump.h"
#include "engine.h"
#include "map_entity_text.h"

#include <vector>

namespace map_dump
{

// The misc_model entities of a map. The linker makes a static model of each and removes them from the entity text. With --exact there can be two
// entities for one model.
std::vector< RemovedEntity > StaticModelEntities( const clipMap_t &collision, const GfxWorld &world, DumpContext &context );

}

#endif
