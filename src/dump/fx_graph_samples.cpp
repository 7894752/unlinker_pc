/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_graph_samples.h"

#include <bit>
#include <cfloat>

namespace fx_curve
{

GraphSamples::GraphSamples( const ScaleRule &scaleRule, const EditorWindow &window )
	: scaleRule( scaleRule )
	, lowest( window.values.All().front() )
	, highest( window.values.All().back() )
	, window( &window )
{
}

/*
The next float; std::nextafter is much slower.
*/
static float NextUp( float value )
{
	return value == 0.0f ? FLT_TRUE_MIN : std::bit_cast< float >( std::bit_cast< int >( value ) + ( value > 0.0f ? 1 : -1 ) );
}

static float NextDown( float value )
{
	return -NextUp( -value );
}

bool IsNegativeZero( float value )
{
	return value == 0.0f && std::signbit( value );
}

bool FindSecondEnds( float first, const ValueRange &difference, ValueRange &ends )
{
	constexpr int MAX_STEPS = 4;		// rounding to float may leave the range by a step
	const auto differenceOf = [&]( float end ) { return static_cast< float >( static_cast< double >( end ) - first ); };
	ends.low = static_cast< float >( first + static_cast< double >( difference.low ) - HalfStep( difference.low ) );
	ends.high = static_cast< float >( first + static_cast< double >( difference.high ) + HalfStep( difference.high ) );
	for ( int i = 0; i < MAX_STEPS && differenceOf( ends.low ) < difference.low; ++i )
		ends.low = NextUp( ends.low );
	for ( int i = 0; i < MAX_STEPS && differenceOf( ends.high ) > difference.high; ++i )
		ends.high = NextDown( ends.high );
	return ends.low <= ends.high;
}

ValueRange SecondEnd( float first, float difference )
{
	if ( IsNegativeZero( difference ) )
		return { -0.0f, -0.0f };
	ValueRange ends;
	if ( difference == 0.0f || !FindSecondEnds( first, { difference, difference }, ends ) )
	{
		const float nearest = static_cast< float >( static_cast< double >( first ) + difference );
		return { nearest, nearest };
	}
	return ends;
}

/*
The curve values that give a stored number when they are multiplied with the factor and rounded. For many factors there is no
such float, which already excludes most wrong scales.
*/
static bool FindValueRange( const ValueRange &stored, float factor, ValueRange &range )
{
	constexpr int MAX_STEPS = 6;
	if ( stored.low == 0.0f && stored.high == 0.0f )
	{
		range = { 0.0f, 0.0f };
		return true;
	}
	const auto sample = [&]( float value ) { return static_cast< float >( static_cast< double >( value ) * factor ); };
	range = { static_cast< float >( stored.low / static_cast< double >( factor ) ), static_cast< float >( stored.high / static_cast< double >( factor ) ) };
	for ( int i = 0; i < MAX_STEPS && sample( range.low ) >= stored.low; ++i )
		range.low = NextDown( range.low );
	for ( int i = 0; i < 2 * MAX_STEPS && sample( range.low ) < stored.low; ++i )
		range.low = NextUp( range.low );
	for ( int i = 0; i < MAX_STEPS && sample( range.high ) <= stored.high; ++i )
		range.high = NextUp( range.high );
	for ( int i = 0; i < 2 * MAX_STEPS && sample( range.high ) > stored.high; ++i )
		range.high = NextDown( range.high );
	return range.low <= range.high;
}

bool ConvertSamples( const GraphSamples &graph, float scale, int curve, CurveSamples &samples )
{
	const float factor = graph.scaleRule.Apply( scale );
	if ( !( factor > 0.0f ) || !std::isfinite( factor ) )
		return false;

	samples.dimensions = 1;
	samples.lowest = graph.lowest;
	samples.highest = graph.highest;
	samples.window = graph.window;
	samples.ranges.clear();
	samples.ranges.reserve( graph.curve[curve].size() );
	for ( const ValueRange &stored : graph.curve[curve] )
	{
		ValueRange range;
		if ( !FindValueRange( stored, factor, range ) || range.high < samples.lowest || range.low > samples.highest )
			return false;
		samples.ranges.push_back( { range } );
	}
	return true;
}

double FindPeak( const GraphSamples &samples )
{
	double peak = 0.0;
	for ( int curve = 0; curve < samples.CurveCount(); ++curve )
	{
		for ( const ValueRange &range : samples.curve[curve] )
		{
			if ( range.low > 0.0f || range.high < 0.0f )
				peak = std::max( peak, static_cast< double >( std::min( std::fabs( range.low ), std::fabs( range.high ) ) ) );
		}
	}
	return peak;
}

Interval IntervalBeforeRounding( const ValueRange &stored )
{
	constexpr double VALUE_ROUNDING = 1.0 / ( 1 << 24 );
	return WidenByHalfSteps( { stored.low - std::fabs( stored.low ) * VALUE_ROUNDING, stored.high + std::fabs( stored.high ) * VALUE_ROUNDING } );
}

SampleIntervals IntervalsWithoutScale( const std::vector< ValueRange > &stored, double peak )
{
	constexpr double CALCULATION_ERROR = 1e-15;
	SampleIntervals intervals;
	for ( const ValueRange &range : stored )
	{
		const Interval widened = IntervalBeforeRounding( range );
		intervals[0].push_back( { widened.low / peak - CALCULATION_ERROR, widened.high / peak + CALCULATION_ERROR } );
	}
	return intervals;
}

}
