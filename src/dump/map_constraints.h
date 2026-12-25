/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_CONSTRAINTS_H
#define MAP_CONSTRAINTS_H

#include "core/dump.h"
#include "engine.h"
#include "map_entity_text.h"

#include <string_view>
#include <vector>

namespace map_dump
{

#ifdef GAME_COD5
struct ConstraintEntities
{
	// Point and hinge constraints with the number of ropes that come before them. Ropes stay in the entity text.
	struct Constraint
	{
		int ropesBefore;
		RemovedEntity entity;
	};
	std::vector< Constraint > constraints;
	std::vector< RemovedEntity > ends;		// info_null entities
};

/*
The ends of ropes and constraints that hang on a dynamic entity. The linker calculates their positions from its angles.
*/
class ConstraintEnds
{
public:
	ConstraintEnds( const clipMap_t &collision, std::string_view dynamicEntity, const DumpContext &context );

	// Whether all positions come out exactly when the entity has these angles
	bool Fit( const float origin[3], const float angles[3] ) const;

private:
	std::vector< const float * > m_positions;
};

// The entities of the physics constraints that the linker has removed. `entities` are all other entities of the map.
ConstraintEntities FindConstraintEntities( const clipMap_t &collision, const std::vector< MapEntity > &entities, const DumpContext &context );
#endif

}

#endif
