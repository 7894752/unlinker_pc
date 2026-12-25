/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_graph_samples.h"
#include "dump/fx_sum_bends.h"

#include <cfloat>
#include <optional>

namespace fx_curve
{

static double SlopeBetween( const LineFan &fan, double from, double to )
{
	return ( fan.MiddleAt( to ) - fan.MiddleAt( from ) ) / ( to - from );
}

/*
The bend before a run; none when several pixels are possible for its time.
*/
static std::optional< Bend > FindBend( const SampleIntervals &intervals, const std::vector< Run > &runs, size_t run, double tolerance )
{
	constexpr double TIME_ROUNDING = 1e-7;
	const Run &before = runs[run - 1], &behind = runs[run];
	if ( behind.joint != Joint::CORNER )
		return std::nullopt;
	const int intervalCount = static_cast< int >( intervals[0].size() ) - 1;
	const RunLines lines( intervals, 1, before.first, before.last ), nextLines( intervals, 1, behind.first, behind.last );
	const Interval meeting = lines.MeetingTimes( nextLines, { SampleTime( before.last, intervalCount ), SampleTime( behind.first, intervalCount ) } );
	const std::vector< float > times = EditorWindow::Velocity().times.List( { meeting.low - TIME_ROUNDING, meeting.high + TIME_ROUNDING } );
	if ( times.size() != 1 )
		return std::nullopt;

	const float time = times[0];
	const double start = SampleTime( before.first, intervalCount ), end = SampleTime( behind.last, intervalCount );
	const Interval speeds = Intersect( lines.fan[0].At( time ), nextLines.fan[0].At( time ) );
	Bend bend = { run, time, speeds.Middle() };
	bend.slopeChange = SlopeBetween( nextLines.fan[0], time, end ) - SlopeBetween( lines.fan[0], start, time );
	bend.speedError = std::max( speeds.Length(), 0.0 ) / 2.0 + tolerance;
	bend.slopeError = 4.0 * tolerance / std::min( time - start, end - time );
	return bend;
}

std::vector< SumBends > FindBends( const SpeedSum &sum )
{
	SampleIntervals intervals;
	for ( int i = 0; i <= sum.IntervalCount(); ++i )
		intervals[0].push_back( { sum.At( i ) - sum.Tolerance(), sum.At( i ) + sum.Tolerance() } );

	SumBends all = { sum.At( 0 ), sum.At( sum.IntervalCount() ), sum.Tolerance(), FindRuns( intervals, 1 ), {}, false };
	const std::vector< Run > &runs = all.layout.runs;
	std::vector< Bend > lastBends;		// behind the last one that is not certain
	size_t firstRun = 0;
	for ( size_t run = 1; run < runs.size(); ++run )
	{
		if ( const std::optional< Bend > bend = FindBend( intervals, runs, run, sum.Tolerance() ) )
		{
			all.bends.push_back( *bend );
			lastBends.push_back( *bend );
		}
		else
		{
			lastBends.clear();
			firstRun = run;
		}
	}

	std::vector< SumBends > found = { all };
	if ( !lastBends.empty() && !all.AreAllCertain() && all.layout.end == Joint::NONE )
	{
		const Interval start = RunLines( intervals, 1, runs[firstRun].first, runs[firstRun].last ).fan[0].At( 0.0 );
		found.push_back( { start.Middle(), all.endSpeed, all.tolerance + start.Length() / 2.0, all.layout, std::move( lastBends ), true } );
	}
	return found;
}

std::vector< Interval > FindKeySpeeds( const std::vector< ValueRange > &speeds )
{
	SampleIntervals intervals;
	for ( const ValueRange &speed : speeds )
		intervals[0].push_back( IntervalBeforeRounding( speed ) );
	std::vector< Interval > keys = { intervals[0].front(), intervals[0].back() };
	const std::vector< Run > runs = FindRuns( intervals, 1 ).runs;
	for ( size_t run = 1; run < runs.size(); ++run )
	{
		if ( const std::optional< Bend > bend = FindBend( intervals, runs, run, 0.0 ) )
			keys.push_back( { bend->speed - bend->speedError, bend->speed + bend->speedError } );
	}
	return keys;
}

/*
How far a curve is above the line between its ends when its slope grows by 1 at the time of a bend.
*/
static double DeviationOfBend( double bendTime, double time )
{
	return std::max( time - bendTime, 0.0 ) - time * ( 1.0 - bendTime );
}

// the editor writes six digits, which moves the values at a bend and at both ends a little
static constexpr double DIGITS_ERROR = 5e-4;

double BentGraph::RiseAt( double time, double speed ) const
{
	double deviation = sum->Deviation( time, speed );
	for ( const Bend &bend : otherBends )
		deviation -= bend.slopeChange * DeviationOfBend( bend.time, time );
	return time * rise + deviation * HEIGHT_OF_VELOCITIES / scale;
}

double BentGraph::RiseErrorAt( double time, double speedError ) const
{
	double error = speedError + sum->tolerance;
	for ( const Bend &bend : otherBends )
		error += bend.slopeError * std::fabs( DeviationOfBend( bend.time, time ) );
	return error * HEIGHT_OF_VELOCITIES / scale + DIGITS_ERROR;
}

bool BentGraph::IsOther( const Bend &bend ) const
{
	return std::any_of( otherBends.begin(), otherBends.end(), [&]( const Bend &other ) { return other.run == bend.run; } );
}

bool BentGraph::HasBendBefore( size_t run ) const
{
	const auto bend = std::find_if( sum->bends.begin(), sum->bends.end(), [&]( const Bend &other ) { return other.run == run; } );
	return bend != sum->bends.end() ? !IsOther( *bend ) : !sum->isBehindStart;
}

std::vector< PixelKey > BentGraph::ListKeys() const
{
	std::vector< PixelKey > keys = { { 0.0f, 0 } };
	for ( const Bend &bend : sum->bends )
	{
		if ( HasBendBefore( bend.run ) )
			keys.push_back( { bend.time, static_cast< int >( std::lround( RiseAt( bend.time, bend.speed ) ) ) } );
	}
	keys.push_back( { 1.0f, rise } );
	return keys;
}

static double PartOfPixel( double pixels )
{
	return pixels - std::floor( pixels );
}

static double DistanceToPixel( double pixels )
{
	const double distance = std::fabs( pixels - static_cast< int >( pixels ) );
	return std::min( distance, 1.0 - distance );
}

RiseTable::RiseTable( double time )
	: m_entries( SECTIONS )
	, m_starts( SECTIONS + 1 )
{
	const auto sectionOf = []( double part ) { return std::min( static_cast< int >( part * SECTIONS ), SECTIONS - 1 ); };
	std::array< double, SECTIONS > parts;
	for ( int i = 0; i < SECTIONS; ++i )
	{
		parts[i] = PartOfPixel( ( i - HEIGHT_OF_VELOCITIES ) * time );
		++m_starts[sectionOf( parts[i] ) + 1];
	}
	for ( int section = 0; section < SECTIONS; ++section )
		m_starts[section + 1] += m_starts[section];
	std::vector< int > next = m_starts;
	for ( int i = 0; i < SECTIONS; ++i )
		m_entries[next[sectionOf( parts[i] )]++] = { parts[i], i - HEIGHT_OF_VELOCITIES };
}

/*
The parts go in a circle: a little below 1 is next to 0.
*/
template< typename Visitor >
void RiseTable::Visit( double part, double tolerance, Visitor visit ) const
{
	const int last = static_cast< int >( std::floor( ( part + tolerance ) * SECTIONS ) );
	for ( int i = static_cast< int >( std::floor( ( part - tolerance ) * SECTIONS ) ); i <= last; ++i )
	{
		const int turn = i < 0 ? -1 : i >= SECTIONS ? 1 : 0, section = i - turn * SECTIONS;
		for ( int entry = m_starts[section]; entry < m_starts[section + 1]; ++entry )
		{
			if ( std::fabs( m_entries[entry].part + turn - part ) <= tolerance )
				visit( m_entries[entry].rise );
		}
	}
}

BentGraphSearch::BentGraphSearch( const SumBends &sum )
	: m_sum( sum )
{
	for ( const Bend &bend : sum.bends )
		m_tables.emplace_back( bend.time );
}

/*
Sorts out what all scales have in common.
*/
void BentGraphSearch::Calculate( Combination &combination ) const
{
	const std::vector< size_t > &others = combination.otherBends;
	combination.ownBends.clear();
	combination.largestFactor = DBL_MAX;
	for ( size_t i = 0; i < m_sum.bends.size(); ++i )
	{
		if ( std::find( others.begin(), others.end(), i ) != others.end() )
			continue;
		const Bend &bend = m_sum.bends[i];
		OwnBend own = { i, bend.time, m_sum.Deviation( bend.time, bend.speed ), bend.speedError + m_sum.tolerance };
		for ( const size_t other : others )
		{
			const double deviation = DeviationOfBend( m_sum.bends[other].time, bend.time );
			own.rise -= m_sum.bends[other].slopeChange * deviation;
			own.error += m_sum.bends[other].slopeError * std::fabs( deviation );
		}
		own.rise *= HEIGHT_OF_VELOCITIES;
		own.error *= HEIGHT_OF_VELOCITIES;
		constexpr double MAX_ERROR = 0.1;		// a larger part of a pixel says nothing
		combination.largestFactor = std::min( { combination.largestFactor, ( HEIGHT_OF_VELOCITIES + MAX_ERROR ) / std::fabs( own.rise ), ( MAX_ERROR - DIGITS_ERROR ) / own.error } );
		combination.ownBends.push_back( own );
	}
	const auto mostExact = std::min_element( combination.ownBends.begin(), combination.ownBends.end(), []( const OwnBend &a, const OwnBend &b ) { return a.error < b.error; } );
	std::iter_swap( combination.ownBends.begin(), mostExact );
}

/*
Every rise and every choice of the other bends is another graph, and at every bend a wrong graph has a pixel only by accident.
*/
double BentGraphSearch::CountAccidents( const Combination &combination, double factor ) const
{
	double count = 2.0 * HEIGHT_OF_VELOCITIES + 1.0;
	for ( size_t i = 0; i < combination.otherBends.size(); ++i )
		count *= static_cast< double >( m_sum.bends.size() - i ) / ( i + 1.0 );
	for ( const OwnBend &own : combination.ownBends )
		count *= 2.0 * ( own.error * factor + DIGITS_ERROR );
	return count;
}

/*
First without other bends, and then with some of the later ones.
*/
template< typename Visitor >
void BentGraphSearch::VisitCombinations( size_t maxOtherBends, Combination &combination, Visitor visit ) const
{
	Calculate( combination );
	visit( combination );
	std::vector< size_t > &others = combination.otherBends;
	if ( others.size() == maxOtherBends )
		return;
	for ( size_t next = others.empty() ? 0 : others.back() + 1; next < m_sum.bends.size(); ++next )
	{
		others.push_back( next );
		VisitCombinations( maxOtherBends, combination, visit );
		others.pop_back();
	}
}

/*
The most exact bend leaves few graphs, the others check them.
*/
template< typename Visitor >
void BentGraphSearch::VisitRises( const Combination &combination, double factor, Visitor visit ) const
{
	if ( factor > combination.largestFactor )
		return;
	const OwnBend &first = combination.ownBends.front();
	m_tables[first.bend].Visit( PartOfPixel( -first.rise * factor ), first.error * factor + DIGITS_ERROR, [&]( int rise )
	{
		const auto hasPixel = [&]( const OwnBend &own ) { return DistanceToPixel( own.time * rise + own.rise * factor ) <= own.error * factor + DIGITS_ERROR; };
		if ( std::all_of( combination.ownBends.begin() + 1, combination.ownBends.end(), hasPixel ) )
			visit( rise );
	} );
}

/*
Sums with too many bends have no graphs.
*/
size_t BentGraphSearch::MaxOtherBends( size_t minBends ) const
{
	constexpr size_t MAX_OTHER_BENDS = 3;
	return std::min( MAX_OTHER_BENDS, m_sum.bends.size() - std::min( minBends, m_sum.bends.size() ) );
}

static bool IsUsefulBendCount( size_t count )
{
	constexpr size_t MAX_BENDS = 20;
	return count > 0 && count <= MAX_BENDS;
}

std::vector< BentGraph > BentGraphSearch::Find( float scale, size_t minBends ) const
{
	std::vector< BentGraph > graphs;
	if ( !IsUsefulBendCount( BendCount() ) )
		return graphs;
	const double factor = 1.0 / scale;
	Combination first;
	VisitCombinations( MaxOtherBends( minBends ), first, [&]( const Combination &combination )
	{
		VisitRises( combination, factor, [&]( int rise )
		{
			BentGraph &graph = graphs.emplace_back( BentGraph{ &m_sum, scale, rise, CountAccidents( combination, factor ), {} } );
			for ( const size_t other : combination.otherBends )
				graph.otherBends.push_back( m_sum.bends[other] );
		} );
	} );
	return graphs;
}

void BentGraphSearch::CountAccidents( size_t minBends, std::vector< double > &accidents ) const
{
	if ( !IsUsefulBendCount( BendCount() ) )
		return;
	Combination first;
	VisitCombinations( MaxOtherBends( minBends ), first, [&]( const Combination &combination )
	{
		for ( size_t i = 0; i < accidents.size(); ++i )
		{
			const double factor = 1.0 / CommonScales()[i];
			bool hasGraph = false;
			VisitRises( combination, factor, [&]( int ) { hasGraph = true; } );
			if ( hasGraph )
				accidents[i] = std::min( accidents[i], CountAccidents( combination, factor ) );
		}
	} );
}

}
