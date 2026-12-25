/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_SCALE_SEARCH_H
#define DUMP_FX_SCALE_SEARCH_H

#include "dump/fx_graph_fit.h"

/*
Tries scales until the curves of a graph fit. Somebody typed the scale and drew the curves, so the right scale is the one with
which everything needs the fewest digits; mostly it puts the highest point of the curves at the edge of the editor window.
*/
namespace fx_curve
{

class ScaleSearch
{
public:
	ScaleSearch( const GraphSamples &samples, const std::array< RunLayout, 2 > &layouts, GraphFit &fit );

	bool Find();

	// true when all keys that the samples fix are short numbers
	bool IsCertain() const { return m_isCertain; }

private:
	struct RatedScale
	{
		float scale;
		int digits;
		bool onlyShortNumbers;

		// digits of a key; -1 when it needs more than the editor writes
		void Add( int keyDigits );
	};

	struct PreciseEnd								// a first or last sample that is not 0
	{
		double size;
		double rounding;
	};

	void FindEdgeScale();
	Interval HighestPoint( const RunLayout &layout, const SampleIntervals &intervals ) const;

	void ListEnds();
	bool CanHaveShortEnds( float factor ) const;
	int DigitsOfValue( const ValueRange &range ) const;
	int DigitsOfCorner( const RunLines &before, const RunLines &after, const Interval &gap ) const;
	bool RateEnds( const CurveSamples &samples, RatedScale &rated ) const;
	bool RateCorners( const CurveSamples &samples, const RunLayout &layout, RatedScale &rated ) const;
	bool Rate( float scale, int digits );
	bool RateScales();
	size_t BuildCount() const;
	bool Build( float scale );

	const GraphSamples &m_samples;
	GraphFit &m_fit;
	const double m_peak;
	GraphSamples m_ends;							// only the first and the last sample of every curve
	std::vector< PreciseEnd > m_preciseEnds;
	bool m_isCertain = false;
	Interval m_edgeScale = {};						// scales that put the highest point at the edge of the editor window
	std::vector< RatedScale > m_rated;
};

}

#endif
