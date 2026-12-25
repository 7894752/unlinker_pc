/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef STATE_SOLVER_H
#define STATE_SOLVER_H

#include "state_map.h"

// What the fastfile says about one pass: this state map made this render state from the unknown reference state.
struct StateConstraint
{
	const StateMap *map;
	StateBits result;

	bool operator==( const StateConstraint &other ) const = default;
};

struct ReferenceState
{
	StateBits bits;
	bool forModel;		// tool flag that keeps the smallest polygon offset
};

/*
Finds the reference state of a raw material from the render states of its passes. Where the state maps leave several possibilities it takes
the one that the asset converter writes for such a material. forModel: the usual flag for this kind of material; isDecal: the sort key puts
it on top of another surface. Returns false when no reference state explains all constraints.
*/
bool SolveReferenceState( const std::vector< StateConstraint > &constraints, bool forModel, bool isDecal, ReferenceState &reference );

#endif
