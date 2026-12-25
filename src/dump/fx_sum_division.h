/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_SUM_DIVISION_H
#define DUMP_FX_SUM_DIVISION_H

#include "dump/fx_scaled_curve.h"
#include "dump/fx_sum_bends.h"

/*
Divides the sum of two graphs. The bends say what the curve of the bent graph looks like, but not where it lies in the editor
window. For most places the rest is no possible curve: every step of the linker rounds to float, and a wrong place gives other
rounding errors.
*/
namespace fx_curve
{

/*
What one of the graphs can look like. Often it can also be a straight line, so that all bends belong to the other graph.
*/
struct BentGraphs
{
	std::vector< BentGraph > graphs;	// the most probable ones first
	bool canBeStraight = false;

	bool IsEmpty() const { return graphs.empty() && !canBeStraight; }
	double FewestAccidents() const;
};

struct Division
{
	float scale;						// of the bent graph
	double accidents;					// the same as that of the graph
	Curve curve;
	std::vector< ValueRange > rest;		// for the samples of the other graph
	PossibleScales scalesOfRest;		// for its keys as far as their times are certain
};

class SumDivider
{
public:
	SumDivider( const SpeedSamples &samples, bool isSecondCurve );

	const SpeedSum &Speeds() const { return m_speeds; }
	const SumBends &Bends() const { return m_bends.front(); }

	// The fewest accidents of the bent graphs with every common scale; there are none with some bends for a scale without a number.
	std::vector< double > CountAccidents( size_t minBends ) const;

	// the possible bent graphs with at least so many bends, or all when the sum has fewer
	BentGraphs FindBentGraphs( float scale, size_t minBends ) const;

	// The ways to divide the sum when graph 0 or graph 1 is one of these graphs, the most probable ones first. The last argument is
	// the number of accidents of the other sum with the same scale, which says how probable that scale is.
	std::vector< Division > Divide( const BentGraphs &graphs, float scale, int bentIndex, double otherAccidents ) const;

private:
	// Where a sample lies between two keys.
	struct Place
	{
		size_t key;						// before the sample
		double elapsed;
		double duration;
	};

	/*
	The keys of a bent graph without their place in the editor window, and the parts in which the other graph is a straight line.
	*/
	struct Shape
	{
		std::vector< PixelKey > keys;
		std::vector< Run > linesOfOther;
		std::vector< Place > samples;
	};

	// The values of the keys are the numbers that the editor writes for their pixels.
	struct PlacedShape
	{
		const Shape &shape;
		std::vector< float > values;
		float factor;
		int bentIndex;

		float At( int sample ) const;
	};

	int IntervalCount() const { return m_speeds.IntervalCount(); }
	float Time( int sample ) const { return SampleTime( sample, IntervalCount() ); }

	std::vector< PixelKey > FindKeys( const BentGraph &graph ) const;
	Shape MakeShape( std::vector< PixelKey > keys, std::vector< Run > linesOfOther ) const;
	Shape MakeShape( const BentGraph &graph ) const;

	bool FindRest( const PlacedShape &graph, int sample, ValueRange &rest ) const;
	bool CanLeaveLine( const PlacedShape &graph, const Run &line ) const;
	bool LeavesLine( const PlacedShape &graph, const Run &line ) const;
	bool FindAllRests( const PlacedShape &graph, std::vector< ValueRange > &rest ) const;
	void AddDivisions( const Shape &shape, float scale, double accidents, int bentIndex, const std::vector< int > &places, std::vector< Division > &divisions ) const;

	const SpeedSum m_speeds;
	const std::vector< SumBends > m_bends;
	std::vector< BentGraphSearch > m_graphs;		// for each list of bends
	const ScaleRule m_scaleRule;
};

}

#endif
