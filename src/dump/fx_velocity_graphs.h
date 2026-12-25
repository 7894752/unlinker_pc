/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_VELOCITY_GRAPHS_H
#define DUMP_FX_VELOCITY_GRAPHS_H

#include "dump/fx_graph_fit.h"

struct FxElemDef;

namespace fx_curve
{

struct VelocityGraph
{
	Graph axis[3];
	bool isWorld = false;				// speed in the space of the world, otherwise in that of the effect
	bool isRandom = false;
};

/*
An element has two velocity graphs. Their speeds are added when they belong to the same space.
*/
struct VelocityGraphs
{
	VelocityGraph graph[2];
	bool isBackCompatible = false;		// the second curves of graph 1 are not the other end of its random range but the range itself
};

VelocityGraphs RecoverVelocityGraphs( const FxElemDef &elem );

}

#endif
