/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef XMODEL_COLLISION_H
#define XMODEL_COLLISION_H

#include <string_view>

struct PhysGeomList;
class DumpContext;

// Writes the collision of a model as a .map file: phys_collmaps/<model>.map, and collmaps/<model>.map in World at War.
bool DumpXModelCollision( const PhysGeomList &geomList, std::string_view folder, std::string_view modelName, DumpContext &context );

#endif
