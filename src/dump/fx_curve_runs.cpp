/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_curve_runs.h"

#include <climits>
#include <iterator>
#include <optional>

namespace fx_curve
{

SampleIntervals IntervalsBeforeRounding( const CurveSamples &samples, double distance )
{
	constexpr double CALCULATION_ERROR = 1e-16;		// a zero can come out as a number of this size
	SampleIntervals intervals;
	for ( int dimension = 0; dimension < samples.dimensions; ++dimension )
	{
		intervals[dimension].reserve( samples.ranges.size() );
		for ( const auto &sample : samples.ranges )
		{
			const ValueRange &range = sample[dimension];
			Interval values = WidenByHalfSteps( { range.low, range.high } );
			values = { values.low - CALCULATION_ERROR, values.high + CALCULATION_ERROR };
			if ( IsRough( range ) && range.low > samples.lowest )
				values.low += distance;
			if ( IsRough( range ) && range.high < samples.highest )
				values.high -= distance;
			intervals[dimension].push_back( values );
		}
	}
	return intervals;
}

RunLines::RunLines( const SampleIntervals &intervals, int dimensions, int first, int last )
	: dimensions( dimensions )
{
	const int intervalCount = static_cast< int >( intervals[0].size() ) - 1;
	for ( int dimension = 0; dimension < dimensions; ++dimension )
	{
		const std::vector< Interval > &values = intervals[dimension];
		LineFan &lines = fan[dimension];
		lines = LineFan( SampleTime( first, intervalCount ), values[first], SampleTime( last, intervalCount ), values[last] );
		for ( int i = first + 1; i < last && !lines.IsEmpty(); ++i )
			lines.Restrict( SampleTime( i, intervalCount ), values[i] );
	}
}

bool RunLines::IsEmpty() const
{
	for ( int dimension = 0; dimension < dimensions; ++dimension )
	{
		if ( fan[dimension].IsEmpty() )
			return true;
	}
	return false;
}

Interval RunLines::MeetingTimes( const RunLines &other, const Interval &times ) const
{
	Interval meeting = times;
	for ( int dimension = 0; dimension < dimensions; ++dimension )
		meeting = Intersect( meeting, fan[dimension].MeetingTimes( other.fan[dimension], times ) );
	return meeting;
}

/*
A run starts at some sample and goes as far as one line reaches, or a little less far when that gives a better joint with the
next run. The search finds the cheapest way from the start of the curve to every possible run and from there to the end.
*/
class LayoutSearch
{
public:
	LayoutSearch( const SampleIntervals &intervals, int dimensions );

	std::vector< RunLayout > Find( size_t maxCount, int additionalKeys );

private:
	static constexpr int SHORTER_RUNS = 3;		// variants of a run: full length, one or two samples less
	static constexpr int KEY_COST = 10000;		// the costs below only decide between equal numbers of keys
	static constexpr int SAMPLE_COST = 20;		// for every sample that does not confirm the line of a run
	static constexpr int UNREACHED = INT_MAX / 2;
	static constexpr int NO_STATE = -1;

	struct State								// one possible run
	{
		int costBefore = UNREACHED;				// keys up to this run
		int previous = NO_STATE;
		Joint joint = Joint::NONE;
		int costBehind = UNREACHED;				// keys behind this run
		int next = NO_STATE;
		Joint nextJoint = Joint::NONE;
		std::optional< RunLines > lines;

		int Cost() const { return costBefore + costBehind; }
	};

	int FirstSample( int state ) const { return state / SHORTER_RUNS; }
	int LastSample( int state ) const { return m_reach[state / SHORTER_RUNS] - state % SHORTER_RUNS; }
	bool IsRun( int state ) const { return FirstSample( state ) < m_intervalCount && LastSample( state ) > FirstSample( state ); }
	double Time( int sample ) const { return SampleTime( sample, m_intervalCount ); }

	int MeasureReach( int first ) const;
	const RunLines &Lines( int state );
	void StartWith( int state, int cost, Joint joint );
	void Connect( int state, int next, int cost, Joint joint );
	void ConnectNextRuns( int state );
	void FinishWith( int state );
	static int CostOfJoint( Joint joint );
	static int CostOfEnd( Joint joint );
	bool PassesLoneSample( const RunLines &before, const RunLines &after, int sample ) const;
	RunLayout LayoutThrough( int state ) const;

	struct Connection
	{
		int from;
		int to;
		int cost;
		Joint joint;
	};

	const SampleIntervals &m_intervals;
	const int m_dimensions;
	const int m_intervalCount;
	std::vector< int > m_reach;					// last sample a line starting at each sample can include
	std::vector< State > m_states;
	std::vector< Connection > m_connections;
};

LayoutSearch::LayoutSearch( const SampleIntervals &intervals, int dimensions )
	: m_intervals( intervals )
	, m_dimensions( dimensions )
	, m_intervalCount( static_cast< int >( intervals[0].size() ) - 1 )
	, m_reach( m_intervalCount + 1, m_intervalCount )
	, m_states( m_intervalCount * SHORTER_RUNS )
{
}

int LayoutSearch::MeasureReach( int first ) const
{
	RunLines lines( m_intervals, m_dimensions, first, first + 1 );
	int last = first + 1;
	for ( ; last < m_intervalCount; ++last )
	{
		for ( int dimension = 0; dimension < m_dimensions; ++dimension )
			lines.fan[dimension].Restrict( Time( last + 1 ), m_intervals[dimension][last + 1] );
		if ( lines.IsEmpty() )
			break;
	}
	return last;
}

const RunLines &LayoutSearch::Lines( int state )
{
	std::optional< RunLines > &lines = m_states[state].lines;
	if ( !lines )
		lines.emplace( m_intervals, m_dimensions, FirstSample( state ), LastSample( state ) );
	return *lines;
}

void LayoutSearch::StartWith( int state, int cost, Joint joint )
{
	if ( IsRun( state ) )
	{
		m_states[state].costBefore = cost;
		m_states[state].joint = joint;
	}
}

void LayoutSearch::Connect( int state, int next, int cost, Joint joint )
{
	m_connections.push_back( { state, next, cost, joint } );
	State &target = m_states[next];
	if ( m_states[state].costBefore + cost < target.costBefore )
	{
		target.costBefore = m_states[state].costBefore + cost;
		target.previous = state;
		target.joint = joint;
	}
}

/*
Can a line through one sample touch the line before it and the line behind it, both before their next samples?
*/
bool LayoutSearch::PassesLoneSample( const RunLines &before, const RunLines &after, int sample ) const
{
	const double time = Time( sample ), left = Time( sample - 1 ), right = Time( sample + 1 );
	for ( int dimension = 0; dimension < m_dimensions; ++dimension )
	{
		const LineFan &a = before.fan[dimension], &b = after.fan[dimension];
		const double value = m_intervals[dimension][sample].Middle();
		const bool isAbove = value > a.At( time ).Middle();
		const bool isBelow = b.At( time ).Middle() > value;
		if ( isAbove == isBelow )
			continue;
		const double leftSlope = ( value - a.At( left ).Middle() ) / ( time - left );
		const double rightSlope = ( b.At( right ).Middle() - value ) / ( right - time );
		if ( isAbove ? leftSlope > rightSlope : leftSlope < rightSlope )
			return false;
	}
	return true;
}

/*
Costs of the keys between two runs and of the second run. Any two samples lie on a line; only the others make it probable that
the curve was straight there.
*/
int LayoutSearch::CostOfJoint( Joint joint )
{
	constexpr int UNCONFIRMED_SAMPLES = 2;
	return static_cast< int >( JointKeyCount( joint ) ) * KEY_COST + ( LoneSamples( joint ) + UNCONFIRMED_SAMPLES ) * SAMPLE_COST;
}

/*
Costs of the first or the last sample and of the keys between it and the next run.
*/
int LayoutSearch::CostOfEnd( Joint joint )
{
	const int samples = LoneSamples( joint );
	return ( samples + 1 ) * KEY_COST + samples * SAMPLE_COST;
}

void LayoutSearch::ConnectNextRuns( int state )
{
	const int last = LastSample( state );
	for ( int first = last + 1; first <= last + 3 && first < m_intervalCount; ++first )
	{
		for ( int shorter = 0; shorter < SHORTER_RUNS; ++shorter )
		{
			const int next = first * SHORTER_RUNS + shorter;
			if ( !IsRun( next ) )
				continue;
			Joint joint = Joint::LONE_PAIR;
			if ( first == last + 1 )
				joint = Lines( state ).MeetingTimes( Lines( next ), { Time( last ), Time( first ) } ).IsEmpty() ? Joint::BRIDGE : Joint::CORNER;
			else if ( first == last + 2 )
				joint = PassesLoneSample( Lines( state ), Lines( next ), last + 1 ) ? Joint::LONE_SAMPLE : Joint::LONE_KEY;
			Connect( state, next, shorter + CostOfJoint( joint ), joint );
		}
	}
}

void LayoutSearch::FinishWith( int state )
{
	static constexpr Joint ENDS[] = { Joint::NONE, Joint::LONE_SAMPLE, Joint::LONE_PAIR };
	const int missing = m_intervalCount - LastSample( state );
	if ( missing < static_cast< int >( std::size( ENDS ) ) )
	{
		m_states[state].costBehind = CostOfEnd( ENDS[missing] );
		m_states[state].nextJoint = ENDS[missing];
	}
}

/*
The cheapest layout that contains one of the possible runs.
*/
RunLayout LayoutSearch::LayoutThrough( int state ) const
{
	RunLayout layout;
	for ( int before = state; before != NO_STATE; before = m_states[before].previous )
		layout.runs.push_back( { FirstSample( before ), LastSample( before ), m_states[before].joint } );
	std::reverse( layout.runs.begin(), layout.runs.end() );
	for ( ; m_states[state].next != NO_STATE; state = m_states[state].next )
		layout.runs.push_back( { FirstSample( m_states[state].next ), LastSample( m_states[state].next ), m_states[state].nextJoint } );
	layout.end = m_states[state].nextJoint;
	return layout;
}

std::vector< RunLayout > LayoutSearch::Find( size_t maxCount, int additionalKeys )
{
	m_reach[0] = MeasureReach( 0 );
	if ( additionalKeys == 0 && m_reach[0] == m_intervalCount )
		return { { { { 0, m_intervalCount, Joint::NONE } } } };
	for ( int first = 1; first < m_intervalCount; ++first )
		m_reach[first] = MeasureReach( first );

	for ( int shorter = 0; shorter < SHORTER_RUNS; ++shorter )
	{
		StartWith( shorter, CostOfEnd( Joint::NONE ) + shorter, Joint::NONE );
		if ( m_intervalCount > 1 )
			StartWith( SHORTER_RUNS + shorter, CostOfEnd( Joint::LONE_SAMPLE ) + shorter, Joint::LONE_SAMPLE );
		if ( m_intervalCount > 2 )
			StartWith( 2 * SHORTER_RUNS + shorter, CostOfEnd( Joint::LONE_PAIR ) + shorter, Joint::LONE_PAIR );
	}
	std::vector< int > reached;
	for ( int state = 0; state < static_cast< int >( m_states.size() ); ++state )
	{
		if ( m_states[state].costBefore == UNREACHED )
			continue;
		reached.push_back( state );
		FinishWith( state );
		ConnectNextRuns( state );
	}
	for ( auto connection = m_connections.rbegin(); connection != m_connections.rend(); ++connection )
	{
		State &from = m_states[connection->from];
		const int cost = connection->cost + m_states[connection->to].costBehind;
		if ( cost < from.costBehind )
		{
			from.costBehind = cost;
			from.next = connection->to;
			from.nextJoint = connection->joint;
		}
	}

	std::stable_sort( reached.begin(), reached.end(), [&]( int a, int b ) { return m_states[a].Cost() < m_states[b].Cost(); } );
	const int highestCost = m_states[reached[0]].Cost() + additionalKeys * KEY_COST + KEY_COST / 2;
	std::vector< RunLayout > layouts;
	for ( const int state : reached )
	{
		if ( m_states[state].Cost() > highestCost || layouts.size() == maxCount )
			break;
		RunLayout layout = LayoutThrough( state );
		if ( std::find( layouts.begin(), layouts.end(), layout ) == layouts.end() )
			layouts.push_back( std::move( layout ) );
	}
	return layouts;
}

size_t RunLayout::KeyCount() const
{
	size_t count = 2 + LoneSamples( runs.front().joint ) + LoneSamples( end );
	for ( size_t i = 1; i < runs.size(); ++i )
		count += JointKeyCount( runs[i].joint );
	return count;
}

RunLayout FindRuns( const SampleIntervals &intervals, int dimensions )
{
	return FindSimplestLayouts( intervals, dimensions, 1 )[0];
}

std::vector< RunLayout > FindSimplestLayouts( const SampleIntervals &intervals, int dimensions, size_t maxCount )
{
	return LayoutSearch( intervals, dimensions ).Find( maxCount, 0 );
}

std::vector< RunLayout > FindMoreLayouts( const SampleIntervals &intervals, int dimensions, size_t maxCount )
{
	return LayoutSearch( intervals, dimensions ).Find( maxCount, 1 );
}

}
