/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_GRAPH_FIT_H
#define DUMP_FX_GRAPH_FIT_H

#include "dump/fx_curve_keys.h"
#include "dump/fx_graph_samples.h"

/*
Finds the scale and the curves of an editor graph from its stored samples.
*/
namespace fx_curve
{

struct GraphFit
{
	float scale = 0.0f;
	int curveCount = 0;
	CurveFit curve[2];

	size_t KeyCount() const;

	// length of all numbers; those of the editor window have the length 0
	int CountDigits( const EditorWindow &window ) const;

	Graph MakeGraph() const { return { scale, { curve[0].curve, curve[1].curve } }; }
};

/*
Null only when the numbers cannot come from a graph at all.
*/
const GraphFit *FitGraph( const GraphSamples &samples );

/*
The same graph with keys at the samples only.
*/
bool FitGraphAtSamples( const GraphSamples &samples, GraphFit &fit );

}

#endif
