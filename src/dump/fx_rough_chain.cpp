/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_rough_chain.h"

#include <climits>

namespace fx_curve
{

/*
The place where the lines of two runs meet. The samples next to it often go with both lines, so it can be a little outside of the
gap between the runs.
*/
Interval RoughChain::CornerTimes( size_t joint ) const
{
	const Run &before = m_finder.Layout().runs[joint - 1], &behind = m_finder.Layout().runs[joint];
	const Interval times = { m_finder.Time( std::max( before.last - 1, before.first ) ), m_finder.Time( std::min( behind.first + 1, behind.last ) ) };
	return m_finder.LineBefore( joint ).MeetingTimes( m_finder.LineBehind( joint ), times );
}

/*
Where the keys of a joint can lie: no more than one of them between two samples, except when no sample separates the runs.
*/
std::vector< Interval > RoughChain::KeyIntervals( size_t joint, Joint kind ) const
{
	const Interval gap = m_finder.Gap( joint );
	if ( kind == Joint::NONE )
		return {};
	if ( kind == Joint::CORNER )
		return { CornerTimes( joint ) };
	if ( kind == Joint::BRIDGE )
		return { gap, gap };

	// the first and the last sample are keys themselves
	const std::vector< Run > &runs = m_finder.Layout().runs;
	const int firstLone = joint == 0 ? 1 : runs[joint - 1].last + 1;
	const int lastLone = joint == runs.size() ? m_finder.Samples().IntervalCount() - 1 : runs[joint].first - 1;
	std::vector< Interval > intervals;
	double start = gap.low;
	for ( int sample = firstLone; sample <= lastLone; ++sample )
	{
		const double time = m_finder.Time( sample );
		intervals.push_back( { start, time } );
		if ( kind == Joint::LONE_KEY )
			intervals.push_back( { time, time } );
		start = time;
	}
	intervals.push_back( { start, gap.high } );
	return intervals;
}

/*
Both ends, which are often samples, and times between them: those of the editor window if possible, otherwise short numbers.
*/
RoughChain::Times RoughChain::SpreadTimes( const Interval &interval, int count ) const
{
	Times times;
	const auto add = [&]( float time )
	{
		if ( time > 0.0f && time < 1.0f && ( times.empty() || times.back() < time ) )
			times.push_back( time );
	};
	if ( interval.IsEmpty() )
		return times;
	add( static_cast< float >( interval.low ) );
	for ( int i = 0; i < count && interval.low < interval.high; ++i )
	{
		const Interval part = interval.Part( static_cast< double >( i ) / count, static_cast< double >( i + 1 ) / count );
		if ( const float *pixel = m_finder.Samples().window->times.FindNearest( part ) )
			add( *pixel );
		else
			VisitDecimals( part, 1, FLOAT_DIGITS, [&]( float time, int ) { add( time ); return false; } );
	}
	add( static_cast< float >( interval.high ) );
	return times;
}

std::vector< RoughChain::Times > RoughChain::ListTimes( size_t joint, Joint kind, int count ) const
{
	std::vector< Times > times;
	for ( const Interval &interval : KeyIntervals( joint, kind ) )
		times.push_back( SpreadTimes( interval, count ) );
	return times;
}

/*
What a key may be without looking at its neighbors.
*/
RoughChain::Values RoughChain::AllowedValues( float time ) const
{
	const CurveSamples &samples = m_finder.Samples();
	const int sample = static_cast< int >( std::lround( time * samples.IntervalCount() ) );
	Values values;
	for ( int dimension = 0; dimension < samples.dimensions; ++dimension )
	{
		values[dimension] = { samples.lowest, samples.highest };
		if ( m_finder.Time( sample ) == time )
			values[dimension] = Intersect( values[dimension], m_finder.Intervals()[dimension][sample] );
	}
	return values;
}

/*
All lines from a key through the samples behind it to the next key.
*/
LineFan RoughChain::LinesBetween( float time, const Interval &values, const Step &next, int dimension ) const
{
	LineFan lines( time, values, next.time, next.values[dimension] );
	for ( int sample = m_finder.FirstSampleBehind( time ); m_finder.Time( sample ) < next.time && !lines.IsEmpty(); ++sample )
		lines.Restrict( m_finder.Time( sample ), m_finder.Intervals()[dimension][sample] );
	return lines;
}

void RoughChain::FindSampleLines( int firstSample, const Step &next, SampleLines &lines ) const
{
	lines.firstSample = firstSample;
	const float time = m_finder.Time( firstSample );
	for ( int dimension = 0; dimension < m_finder.Samples().dimensions; ++dimension )
		lines.lines[dimension] = LinesBetween( time, m_finder.Intervals()[dimension][firstSample], next, dimension );
}

/*
Narrows the values at a time to those from which a line through all samples reaches the next key.
*/
bool RoughChain::ValuesBefore( const Step &next, float time, SampleLines &lines, Values &values ) const
{
	const int firstSample = m_finder.FirstSampleBehind( time );
	const bool isSampleBetween = m_finder.Time( firstSample ) < next.time;
	if ( isSampleBetween && lines.firstSample != firstSample )
		FindSampleLines( firstSample, next, lines );
	for ( int dimension = 0; dimension < m_finder.Samples().dimensions; ++dimension )
	{
		if ( isSampleBetween )
			values[dimension] = Intersect( values[dimension], lines.lines[dimension].At( time ) );		// without any line this is empty
		if ( values[dimension].IsEmpty() )
			return false;
	}
	return true;
}

/*
Narrow ranges need numbers with more digits, and a detour over the whole range of values is worth many of them.
*/
int RoughChain::CostOf( const Values &values, const Values &next ) const
{
	constexpr double SMALLEST_LENGTH = 1e-9;
	int digits = 0;
	double change = 0.0;
	for ( int dimension = 0; dimension < m_finder.Samples().dimensions; ++dimension )
	{
		digits += 1 - DecadeOf( std::max( values[dimension].Length(), SMALLEST_LENGTH ) );
		change = std::max( change, std::fabs( values[dimension].Middle() - next[dimension].Middle() ) );
	}
	return digits + static_cast< int >( COST_OF_DETOUR * change );
}

bool RoughChain::FindSteps( const Times &times, const Steps &next, Steps &steps ) const
{
	std::vector< SampleLines > lines( next.size() );
	for ( const float time : times )
	{
		Step best = { time, {}, INT_MAX, -1 };
		const Values allowed = AllowedValues( time );
		for ( size_t i = 0; i < next.size(); ++i )
		{
			Values values = allowed;
			if ( next[i].time <= time || !ValuesBefore( next[i], time, lines[i], values ) )
				continue;
			const int cost = next[i].cost + CostOf( values, next[i].values ) + m_finder.TimeDigits( time );
			if ( cost < best.cost )
				best = { time, values, cost, static_cast< int >( i ) };
		}
		if ( best.next >= 0 )
			steps.push_back( best );
	}
	return !steps.empty();
}

/*
A number of the editor window if possible, otherwise a short one near the middle.
*/
float RoughChain::ChooseValue( const Interval &values ) const
{
	if ( values.low <= 0.0 )
		return 0.0f;
	if ( const float *pixel = m_finder.Samples().window->values.FindNearest( values ) )
		return *pixel;
	return ShortestNumber( values.Part( 0.25, 0.75 ) );
}

/*
A short number that leaves much room for the next key.
*/
float RoughChain::ChooseMiddleValue( const Interval &values, float time, const Step *next, int dimension ) const
{
	const LineFan lines = next ? LinesBetween( time, values, *next, dimension ) : LineFan();
	const double middle = lines.IsEmpty() ? values.Middle() : lines.MiddleAt( time );
	return ShortestNumber( { middle + ( values.low - middle ) * 0.25, middle + ( values.high - middle ) * 0.25 } );
}

/*
Chooses the values from the first to the last key. A nice number at the edge of the allowed values can leave no float for the
next key; then the search goes back and takes a number closer to the middle.
*/
bool RoughChain::FollowSteps( const std::vector< Steps > &steps, std::vector< Key > &keys ) const
{
	const auto isCheaper = []( const Step &a, const Step &b ) { return a.cost < b.cost; };
	std::vector< const Step * > path = { &*std::min_element( steps[0].begin(), steps[0].end(), isCheaper ) };
	for ( size_t i = 1; i < steps.size(); ++i )
		path.push_back( &steps[i][path.back()->next] );

	std::vector< std::array< bool, MAX_DIMENSIONS > > isMiddle( path.size(), { false, false, false } );
	keys.clear();
	while ( keys.size() < path.size() )
	{
		const size_t index = keys.size();
		const Step &step = *path[index];
		const Step *next = index + 1 < path.size() ? path[index + 1] : nullptr;
		Values values = step.values;
		if ( index > 0 )
			m_finder.NarrowValuesBehind( keys.back(), step.time, values );

		Key key = { step.time, {} };
		int dimension = 0;
		for ( ; dimension < m_finder.Samples().dimensions; ++dimension )
		{
			if ( values[dimension].IsEmpty() )
				break;
			key.value[dimension] = isMiddle[index][dimension] ? ChooseMiddleValue( values[dimension], step.time, next, dimension ) : ChooseValue( values[dimension] );
			if ( index > 0 && !m_finder.Reproduces( keys.back(), key, dimension ) )
				break;
		}
		if ( dimension == m_finder.Samples().dimensions )
		{
			keys.push_back( key );
			continue;
		}

		size_t changed = index;
		while ( isMiddle[changed][dimension] )
		{
			if ( changed-- == 0 )
				return false;
		}
		isMiddle[changed][dimension] = true;
		keys.resize( changed );
	}
	return true;
}

bool RoughChain::Solve( const std::vector< Times > &times, std::vector< Key > &keys ) const
{
	std::vector< Steps > steps( times.size() );
	steps.back() = { { times.back()[0], AllowedValues( times.back()[0] ), 0, -1 } };
	for ( size_t i = times.size() - 1; i-- > 0; )
	{
		if ( !FindSteps( times[i], steps[i + 1], steps[i] ) )
			return false;
	}
	return FollowSteps( steps, keys );
}

}
