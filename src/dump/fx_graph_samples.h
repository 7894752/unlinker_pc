/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_GRAPH_SAMPLES_H
#define DUMP_FX_GRAPH_SAMPLES_H

#include "dump/fx_curve_runs.h"

/*
What the numbers of a fastfile say about the values of the curves they come from.
*/
namespace fx_curve
{

struct GraphSamples
{
	ScaleRule scaleRule;
	float lowest = 0.0f;						// values the editor allows
	float highest = 1.0f;
	const EditorWindow *window = &EditorWindow::None();
	std::vector< ValueRange > curve[2];			// stored numbers; the second list is empty when the graph is not random
	bool isDoubtful = false;					// perhaps no single graph has these samples because they are sums

	GraphSamples() = default;
	GraphSamples( const ScaleRule &scaleRule, const EditorWindow &window );

	int CurveCount() const { return curve[1].empty() ? 1 : 2; }
};

/*
The samples as values of a curve; false when the scale is impossible.
*/
bool ConvertSamples( const GraphSamples &graph, float scale, int curve, CurveSamples &samples );

// the largest stored number
double FindPeak( const GraphSamples &samples );

/*
The runs of a curve do not depend on the scale: they can be found with the stored numbers, which were rounded twice.
*/
SampleIntervals IntervalsWithoutScale( const std::vector< ValueRange > &stored, double peak );
Interval IntervalBeforeRounding( const ValueRange &stored );

bool IsNegativeZero( float value );

/*
Every second end of a random range with one of the given differences to the first end; false when there is none.
*/
bool FindSecondEnds( float first, const ValueRange &difference, ValueRange &ends );

// the same for a stored difference that surely comes from two ends
ValueRange SecondEnd( float first, float difference );

}

#endif
