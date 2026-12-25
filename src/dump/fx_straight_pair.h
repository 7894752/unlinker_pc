/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_STRAIGHT_PAIR_H
#define DUMP_FX_STRAIGHT_PAIR_H

#include "dump/fx_sum_bends.h"

/*
A sum with fewer than two bends says nearly nothing about the scales of its graphs. But people type short numbers for them, and
nearly all curves start and end in the middle or at the border of the editor window. Few such pairs give exactly the samples.
*/
namespace fx_curve
{

struct ScalePair
{
	std::array< int, 2 > places;		// in the list of common scales
	double divisor;						// the largest number of which both scales are multiples
};

struct CurvePair
{
	std::array< float, 2 > scales;
	std::array< Curve, 2 > curves;
};

// pairs of common scales, those with the fewest digits first
const std::vector< ScalePair > &CommonScalePairs();

// the values that people typed in older effects and that are no pixels
const std::vector< float > &TypedVelocities();

/*
Finds the first or the second curves of both graphs when one of them is a straight line.
*/
class StraightPairSearch
{
public:
	StraightPairSearch( const SpeedSum &speeds, const SumBends &bends );

	// the scales of the curves can also be negative ones
	std::vector< CurvePair > Find( const ScalePair &scales );

private:
	static constexpr int NO_VALUE = -1;
	static constexpr int COMMON_VALUES = 3;

	// Places in the list of values, one for each graph.
	using ValuePair = std::array< int, 2 >;

	// The sum at the start or at the end.
	struct End
	{
		double speed;
		std::vector< int > valuesAlone;		// for every common scale the value with which a graph has the whole speed
	};

	struct ListedKey
	{
		float time;
		int value;
	};

	double Scale( int graph ) const { return m_scales[graph]; }
	int FindValue( double speed, double speedError, int graph ) const;
	void ListCommonValues( const End &end, std::vector< ValuePair > &pairs ) const;
	bool CanHaveValues( const End &end, double divisor ) const;
	void ListAllValues( const End &end, std::vector< ValuePair > &pairs ) const;
	void AddWithBends( const ValuePair &start, const ValuePair &end, int bentGraph );
	void AddWithSigns();
	bool HasSamples( const std::array< bool, 2 > &isMirrored ) const;

	const SpeedSum &m_speeds;
	const SumBends &m_bends;
	End m_start;
	End m_end;

	// for the scales of the current pair
	std::array< int, 2 > m_places = {};
	std::array< double, 2 > m_scales = {};
	std::vector< ValuePair > m_commonStarts;
	std::vector< ValuePair > m_commonEnds;
	std::vector< ValuePair > m_allValues;
	std::array< std::vector< ListedKey >, 2 > m_curves;
	std::vector< CurvePair > m_found;
};

}

#endif
