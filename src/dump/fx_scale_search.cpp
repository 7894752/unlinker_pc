/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_scale_search.h"

#include <algorithm>
#include <cfloat>

namespace fx_curve
{

ScaleSearch::ScaleSearch( const GraphSamples &samples, const std::array< RunLayout, 2 > &layouts, GraphFit &fit )
	: m_samples( samples )
	, m_fit( fit )
	, m_peak( FindPeak( samples ) )
{
	m_fit.curveCount = samples.CurveCount();
	for ( int curve = 0; curve < m_fit.curveCount; ++curve )
		m_fit.curve[curve].layout = layouts[curve];
	ListEnds();
	FindEdgeScale();
}

void ScaleSearch::FindEdgeScale()
{
	constexpr double ROUNDING = 1.5e-7;
	const double limit = std::max( std::fabs( m_samples.lowest ), std::fabs( m_samples.highest ) );
	const ScaleRule &rule = m_samples.scaleRule;
	Interval peak = { m_peak, m_peak };
	for ( int curve = 0; curve < m_fit.curveCount; ++curve )
	{
		const Interval corner = HighestPoint( m_fit.curve[curve].layout, IntervalsWithoutScale( m_samples.curve[curve], m_peak ) );
		peak.low = std::max( peak.low, corner.low * m_peak );
		peak.high = std::max( peak.high, corner.high * m_peak );
	}
	m_edgeScale = { peak.low / limit * rule.divisor / rule.factor * ( 1.0 - ROUNDING ), peak.high / limit * rule.divisor / rule.factor * ( 1.0 + ROUNDING ) };
}

/*
Corners between the samples can be higher than every sample.
*/
Interval ScaleSearch::HighestPoint( const RunLayout &layout, const SampleIntervals &intervals ) const
{
	Interval highest = { 0.0, 0.0 };
	const int intervalCount = static_cast< int >( intervals[0].size() ) - 1;
	for ( size_t i = 1; i < layout.runs.size(); ++i )
	{
		const Run &before = layout.runs[i - 1], &after = layout.runs[i];
		if ( after.joint != Joint::CORNER )
			continue;
		const RunLines lines[2] = { { intervals, 1, before.first, before.last }, { intervals, 1, after.first, after.last } };
		const Interval times = lines[0].MeetingTimes( lines[1], { SampleTime( before.last, intervalCount ), SampleTime( after.first, intervalCount ) } );
		if ( times.IsEmpty() )
			continue;
		Interval size = { DBL_MAX, 0.0 };
		for ( const RunLines &line : lines )
		{
			for ( const double time : { times.low, times.high } )
			{
				const Interval value = line.fan[0].At( time );
				size.low = std::min( { size.low, std::fabs( value.low ), std::fabs( value.high ) } );
				size.high = std::max( { size.high, std::fabs( value.low ), std::fabs( value.high ) } );
			}
		}
		highest.low = std::max( highest.low, size.low );
		highest.high = std::max( highest.high, size.high );
	}
	return highest;
}

void ScaleSearch::ListEnds()
{
	constexpr double ROUNDING = 1.5e-7;
	constexpr double ROUNDING_OF_DIFFERENCE = 2.4e-7;		// the second ends are only known as differences
	m_ends = m_samples;
	for ( int curve = 0; curve < m_fit.curveCount; ++curve )
	{
		const std::vector< ValueRange > &samples = m_samples.curve[curve];
		m_ends.curve[curve] = { samples.front(), samples.back() };
		for ( const ValueRange &stored : m_ends.curve[curve] )
		{
			if ( stored.low != 0.0f && stored.high - stored.low <= std::fabs( stored.low ) * FLT_EPSILON )
				m_preciseEnds.push_back( { std::fabs( static_cast< double >( stored.low ) + stored.high ) * 0.5, stored.low == stored.high ? ROUNDING : ROUNDING_OF_DIFFERENCE } );
		}
	}
}

/*
Is a value as close to a number with six digits as rounding to float allows?
*/
static bool IsNearShortNumber( double value, double rounding )
{
	constexpr double LOWEST = 1e5, HIGHEST = 1e6;		// numbers with six digits
	double number = value * HIGHEST;
	while ( number < LOWEST )
		number *= 10.0;
	while ( number >= HIGHEST )
		number /= 10.0;
	return std::fabs( number - static_cast< int >( number + 0.5 ) ) <= number * rounding;
}

/*
A quick test for the first and the last key that excludes nearly every wrong scale.
*/
bool ScaleSearch::CanHaveShortEnds( float factor ) const
{
	if ( !( factor > 0.0f ) || !std::isfinite( factor ) )
		return false;
	return std::all_of( m_preciseEnds.begin(), m_preciseEnds.end(), [&]( const PreciseEnd &end ) { return IsNearShortNumber( end.size / factor, end.rounding ); } );
}

/*
Digits of the shortest value; -1 when it needs more digits than the editor writes.
*/
int ScaleSearch::DigitsOfValue( const ValueRange &range ) const
{
	if ( m_samples.window->values.FindNearest( { range.low, range.high } ) )
		return 0;
	int shortest = -1;
	int remaining = 8;
	VisitDecimals( WidenByHalfSteps( { range.low, range.high } ), 1, EDITOR_DIGITS, [&]( float value, int digits )
	{
		if ( value >= range.low && value <= range.high )
			shortest = digits;
		return shortest < 0 && --remaining > 0;
	} );
	return shortest;
}

/*
Digits of the shortest key where two lines meet; -1 as above.
*/
int ScaleSearch::DigitsOfCorner( const RunLines &before, const RunLines &after, const Interval &gap ) const
{
	const auto valuesAt = [&]( double time ) { return Intersect( WidenByHalfSteps( before.fan[0].At( time ) ), WidenByHalfSteps( after.fan[0].At( time ) ) ); };
	const Interval times = WidenByHalfSteps( before.MeetingTimes( after, gap ) );
	const float *pixel = m_samples.window->times.FindNearest( times );
	if ( pixel && m_samples.window->values.FindNearest( valuesAt( *pixel ) ) )
		return 0;

	int shortest = -1;
	int remaining = 400;
	VisitDecimals( times, 1, EDITOR_DIGITS, [&]( float time, int timeDigits )
	{
		VisitDecimals( valuesAt( time ), 1, EDITOR_DIGITS, [&]( float, int digits ) { shortest = timeDigits + digits; return false; } );
		return shortest < 0 && --remaining > 0;
	} );
	return shortest;
}

/*
A key without a short number is unusual.
*/
void ScaleSearch::RatedScale::Add( int keyDigits )
{
	constexpr int LONG_NUMBER = 14;
	digits += keyDigits < 0 ? LONG_NUMBER : keyDigits;
	onlyShortNumbers = onlyShortNumbers && keyDigits >= 0;
}

bool ScaleSearch::RateEnds( const CurveSamples &samples, RatedScale &rated ) const
{
	for ( const auto &end : { samples.ranges.front(), samples.ranges.back() } )
	{
		const int digits = DigitsOfValue( end[0] );
		if ( digits < 0 )
			return false;
		rated.Add( digits );
	}
	return true;
}

bool ScaleSearch::RateCorners( const CurveSamples &samples, const RunLayout &layout, RatedScale &rated ) const
{
	const SampleIntervals intervals = IntervalsBeforeRounding( samples );
	std::vector< RunLines > lines;
	for ( const Run &run : layout.runs )
	{
		lines.emplace_back( intervals, 1, run.first, run.last );
		if ( lines.back().IsEmpty() )
			return false;
	}
	for ( size_t i = 1; i < layout.runs.size(); ++i )
	{
		if ( layout.runs[i].joint != Joint::CORNER )
			continue;
		const Interval gap = { SampleTime( layout.runs[i - 1].last, samples.IntervalCount() ), SampleTime( layout.runs[i].first, samples.IntervalCount() ) };
		const int digits = DigitsOfCorner( lines[i - 1], lines[i], gap );
		rated.Add( digits );
		if ( digits < 0 )
			rated.Add( digits );			// time and value
	}
	return true;
}

/*
Counts the digits of the scale and of the keys that the samples fix: both ends and the corners between two lines. Returns
true when all of them lie on the pixels of the editor window.
*/
bool ScaleSearch::Rate( float scale, int digits )
{
	constexpr double DIGITS_PER_DECADE = 6.0;		// curves that fill only a small part of the editor window are unusual
	if ( !CanHaveShortEnds( m_samples.scaleRule.Apply( scale ) ) )
		return false;

	const int scaleDigits = digits + static_cast< int >( DIGITS_PER_DECADE * std::log10( std::max( 1.0, scale / m_edgeScale.high ) ) );
	RatedScale rated = { scale, scaleDigits, true };
	CurveSamples samples[2];
	for ( int curve = 0; curve < m_fit.curveCount; ++curve )
	{
		if ( !ConvertSamples( m_ends, scale, curve, samples[curve] ) || !RateEnds( samples[curve], rated ) )
			return false;
	}
	for ( int curve = 0; curve < m_fit.curveCount; ++curve )
	{
		if ( !ConvertSamples( m_samples, scale, curve, samples[curve] ) || !RateCorners( samples[curve], m_fit.curve[curve].layout, rated ) )
			return false;
	}
	m_rated.push_back( rated );
	return rated.digits == scaleDigits;
}

bool ScaleSearch::Build( float scale )
{
	for ( int curve = 0; curve < m_fit.curveCount; ++curve )
	{
		CurveFit &fit = m_fit.curve[curve];
		if ( !ConvertSamples( m_samples, scale, curve, fit.samples ) || !KeySearch( fit.samples, fit.layout ).Solve( fit.curve ) )
			return false;
	}
	m_fit.scale = scale;
	return true;
}

/*
Rates the scales that somebody could have typed, those first that put the highest point at the edge of the editor window. Stops
when all known keys lie on the pixels of the window.
*/
bool ScaleSearch::RateScales()
{
	constexpr int SHORT_DIGITS = 3;
	constexpr double DECADE = 10.0;
	int remaining = 0;
	bool hasFound = false;
	const auto rate = [&]( float scale, int digits )
	{
		hasFound = Rate( scale, digits );
		return !hasFound && --remaining > 0;
	};

	remaining = 1000;
	VisitDecimals( m_edgeScale, 1, SHORT_DIGITS, rate );
	if ( !hasFound )
		VisitDecimals( { m_edgeScale.low, m_edgeScale.low * DECADE }, 1, SHORT_DIGITS, rate );
	if ( hasFound )
		return true;

	remaining = 200;
	VisitDecimals( m_edgeScale, SHORT_DIGITS + 1, EDITOR_DIGITS, rate );
	const double edge = std::max( std::fabs( m_samples.lowest ), std::fabs( m_samples.highest ) );
	std::vector< float > highestPoints = m_samples.window->values.List( { edge / DECADE, edge } );
	highestPoints.push_back( static_cast< float >( 0.75 * edge ) );			// used by effects that were converted from an older format
	for ( const float highest : highestPoints )
	{
		remaining = 8;
		if ( !hasFound )
			VisitDecimals( { m_edgeScale.low * edge / highest, m_edgeScale.high * edge / highest }, SHORT_DIGITS + 1, EDITOR_DIGITS, rate );
	}
	return hasFound;
}

/*
How many scales are worth a try. Joints whose keys the samples do not fix make every try slow, and with several of them only a scale
that gives short numbers has a chance.
*/
size_t ScaleSearch::BuildCount() const
{
	constexpr size_t MAX_BUILDS = 12;
	const auto isSlow = []( const Run &run ) { return run.joint == Joint::LONE_KEY || run.joint == Joint::LONE_PAIR; };
	size_t slowJoints = 0;
	for ( int curve = 0; curve < m_fit.curveCount; ++curve )
	{
		const std::vector< Run > &runs = m_fit.curve[curve].layout.runs;
		slowJoints += std::count_if( runs.begin(), runs.end(), isSlow );
	}
	const size_t shortScales = std::count_if( m_rated.begin(), m_rated.end(), []( const RatedScale &rated ) { return rated.onlyShortNumbers; } );
	return std::min( { m_rated.size(), MAX_BUILDS, std::max( shortScales, MAX_BUILDS / ( 1 + slowJoints ) ) } );
}

bool ScaleSearch::Find()
{
	RateScales();
	if ( std::none_of( m_rated.begin(), m_rated.end(), []( const RatedScale &rated ) { return rated.onlyShortNumbers; } ) )
		VisitDecimals( { m_edgeScale.low, m_edgeScale.low * 3.0 }, 4, 4, [&]( float scale, int digits ) { return !Rate( scale, digits ); } );

	std::stable_sort( m_rated.begin(), m_rated.end(), []( const RatedScale &a, const RatedScale &b ) { return a.digits < b.digits; } );
	const size_t buildCount = BuildCount();
	for ( size_t i = 0; i < buildCount; ++i )
	{
		if ( Build( m_rated[i].scale ) )
		{
			m_isCertain = m_rated[i].onlyShortNumbers;
			return true;
		}
	}
	return false;
}

}
