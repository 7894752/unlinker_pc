/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_VISUAL_GRAPHS_H
#define DUMP_FX_VISUAL_GRAPHS_H

#include "dump/fx_graph_fit.h"

struct FxElemDef;

/*
The graphs of the effects editor for the look of an element: color, size, scale and rotation over its life.
*/
namespace fx_curve
{

struct RandomGraph
{
	Graph graph;
	bool isUsed = false;		// the type of the element has samples for this graph
	bool isRandom = false;		// the second curve is the other end of a random range
};

struct VisualGraphs
{
	RandomGraph color;			// three dimensions, always with scale 1
	RandomGraph alpha;			// always with scale 1
	RandomGraph size[2];
	RandomGraph scale;
	RandomGraph rotation;
	bool isColorTimesAlpha = false;		// the linker multiplies the color with alpha
};

VisualGraphs RecoverVisualGraphs( const FxElemDef &elem );

}

#endif
