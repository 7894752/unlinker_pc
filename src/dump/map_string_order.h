/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_STRING_ORDER_H
#define MAP_STRING_ORDER_H

#include "core/dump.h"
#include "engine.h"
#include "map_entity_text.h"

#include <string>
#include <vector>

namespace map_dump
{

#ifdef GAME_COD5
/*
The linker numbers the script strings in the order in which it finds them: the bones of the static models, the targetname of every entity, the bones of the other models.
The string table of a fastfile has the strings that its assets use and is sorted by these numbers. So it shows the order of things that the asset list does not have.
*/

// The last model of the asset list that was loaded before a bone came from somewhere else, nullptr when no such bone is known.
const XModel *LastModelBeforeForeignBones( const XModel *lastStaticModel, const DumpContext &context );

// For each removed entity the place between the kept ones, END_OF_TEXT when no name shows one.
std::vector< size_t > PlacesOfNames( const std::vector< MapEntity > &kept, const std::vector< RemovedEntity > &removed, const DumpContext &context );

// Adds entities that only have a name, so that the linker gives all script strings the same numbers as in the original. The dynamic entities have to be the last ones
// in the text.
std::string WithMissingNames( std::string_view text, const DumpContext &context );
#endif

}

#endif
