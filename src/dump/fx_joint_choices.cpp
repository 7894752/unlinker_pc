/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_joint_choices.h"
#include "dump/fx_rough_chain.h"

namespace fx_curve
{

static constexpr int PLACES = 20;				// for a joint with one free key
static constexpr int PLACES_OF_TWO = 10;		// for each of two free keys
static constexpr size_t CANDIDATES = 8;			// numbers to try for one place

/*
Calls visit for equal parts of an interval and for both ends, which are the times of samples.
*/
template< typename Visitor >
static void VisitWindows( const Interval &interval, int count, Visitor visit )
{
	visit( { interval.low, interval.low } );
	for ( int i = 0; i < count; ++i )
		visit( interval.Part( static_cast< double >( i ) / count, static_cast< double >( i + 1 ) / count ) );
	visit( { interval.high, interval.high } );
}

/*
The first candidate that gives the samples between itself and its neighbors.
*/
const Candidate *JointChoices::FindFitting( const Candidates &candidates, const Key *previous, const Key *next ) const
{
	for ( const Candidate &candidate : candidates )
	{
		if ( previous && ( previous->time >= candidate.key.time || !m_finder.Reproduces( *previous, candidate.key ) ) )
			continue;
		if ( !next || ( next->time > candidate.key.time && m_finder.Reproduces( candidate.key, *next ) ) )
			return &candidate;
	}
	return nullptr;
}

/*
A key between the first or the last sample and a run.
*/
void JointChoices::ListSingleKeys()
{
	VisitWindows( m_gap, PLACES, [&]( const Interval &window )
	{
		Candidates found;
		m_finder.AddKeysOnLine( m_finder.LineBehind( m_joint ), window, CANDIDATES, found );
		if ( const Candidate *key = FindFitting( found, m_previous, m_next ) )
			m_choices.push_back( { key->key } );
	} );
}

void JointChoices::ListMeetings()
{
	VisitWindows( m_gap, PLACES, [&]( const Interval &window )
	{
		Candidates found;
		m_finder.AddMeetings( m_finder.LineBefore( m_joint ), m_finder.LineBehind( m_joint ), window, CANDIDATES, found );
		if ( const Candidate *key = FindFitting( found, m_previous, m_next ) )
			m_choices.push_back( { key->key } );
	} );
}

void JointChoices::ListBridges()
{
	Candidates first, second;
	VisitWindows( m_gap, PLACES_OF_TWO, [&]( const Interval &window )
	{
		Candidates before, behind;
		m_finder.AddKeysOnLine( m_finder.LineBefore( m_joint ), window, CANDIDATES, before );
		m_finder.AddKeysOnLine( m_finder.LineBehind( m_joint ), window, CANDIDATES, behind );
		if ( const Candidate *key = FindFitting( before, m_previous, nullptr ) )
			first.push_back( *key );
		if ( const Candidate *key = FindFitting( behind, nullptr, m_next ) )
			second.push_back( *key );
	} );
	for ( const Candidate &a : first )
	{
		for ( const Candidate &b : second )
		{
			if ( a.key.time < b.key.time )
				m_choices.push_back( { a.key, b.key } );
		}
	}
}

/*
One sample between two keys: every key on the first line fixes the line through the sample and so the place of the second key.
*/
void JointChoices::ListLoneSamples()
{
	const int sample = m_finder.Layout().runs[m_joint].first - 1;
	const float sampleTime = m_finder.Time( sample );
	VisitWindows( { m_gap.low, sampleTime }, PLACES, [&]( const Interval &window )
	{
		Candidates before, behind;
		m_finder.AddKeysOnLine( m_finder.LineBefore( m_joint ), window, CANDIDATES, before );
		const Candidate *first = FindFitting( before, m_previous, nullptr );
		if ( !first || first->key.time >= sampleTime )
			return;
		m_finder.AddMeetings( m_finder.LineThroughSample( first->key, sample ), m_finder.LineBehind( m_joint ), { sampleTime, m_gap.high }, CANDIDATES, behind );
		if ( const Candidate *second = FindFitting( behind, &first->key, m_next ) )
			m_choices.push_back( { first->key, second->key } );
	} );
}

/*
The same with a key at the sample.
*/
void JointChoices::ListLoneKeys()
{
	const int sample = m_finder.Layout().runs[m_joint].first - 1;
	const float sampleTime = m_finder.Time( sample );
	Candidates middle, first, second;
	m_finder.AddSample( sample, middle );
	if ( middle.empty() )
		return;
	VisitWindows( { m_gap.low, sampleTime }, PLACES_OF_TWO, [&]( const Interval &window )
	{
		Candidates before;
		m_finder.AddKeysOnLine( m_finder.LineBefore( m_joint ), window, CANDIDATES, before );
		if ( const Candidate *key = FindFitting( before, m_previous, &middle[0].key ) )
			first.push_back( *key );
	} );
	VisitWindows( { sampleTime, m_gap.high }, PLACES_OF_TWO, [&]( const Interval &window )
	{
		Candidates behind;
		m_finder.AddKeysOnLine( m_finder.LineBehind( m_joint ), window, CANDIDATES, behind );
		if ( const Candidate *key = FindFitting( behind, &middle[0].key, m_next ) )
			second.push_back( *key );
	} );
	for ( const Candidate &a : first )
	{
		for ( const Candidate &b : second )
			m_choices.push_back( { a.key, middle[0].key, b.key } );
	}
}

/*
Two samples between two runs: the first key fixes the line through the first sample, a key on this line the line through the
second sample.
*/
void JointChoices::ListLonePairs()
{
	const int sample = m_finder.Layout().runs[m_joint].first - 2;
	const Interval between = { m_finder.Time( sample ), m_finder.Time( sample + 1 ) };
	VisitWindows( { m_gap.low, between.low }, PLACES_OF_TWO, [&]( const Interval &firstWindow )
	{
		Candidates before;
		m_finder.AddKeysOnLine( m_finder.LineBefore( m_joint ), firstWindow, CANDIDATES, before );
		const Candidate *first = FindFitting( before, m_previous, nullptr );
		if ( !first || first->key.time >= between.low )
			return;
		const RunLines line = m_finder.LineThroughSample( first->key, sample );
		VisitWindows( between, PLACES_OF_TWO, [&]( const Interval &window )
		{
			Candidates middle, behind;
			m_finder.AddKeysOnLine( line, window, CANDIDATES, middle );
			const Candidate *second = FindFitting( middle, &first->key, nullptr );
			if ( !second || second->key.time >= between.high )
				return;
			m_finder.AddMeetings( m_finder.LineThroughSample( second->key, sample + 1 ), m_finder.LineBehind( m_joint ), { between.high, m_gap.high }, CANDIDATES, behind );
			if ( const Candidate *third = FindFitting( behind, &second->key, m_next ) )
				m_choices.push_back( { first->key, second->key, third->key } );
		} );
	} );
}

/*
Two samples before the first or behind the last run, the outer one is a key itself: a key on the line of the run fixes the line
through the inner sample.
*/
void JointChoices::ListPairsAtEnd()
{
	const bool isStart = m_joint == 0;
	const int sample = isStart ? 1 : m_finder.Samples().IntervalCount() - 1;
	const float sampleTime = m_finder.Time( sample );
	const Interval inner = isStart ? Interval{ sampleTime, m_gap.high } : Interval{ m_gap.low, sampleTime };
	const Interval outer = isStart ? Interval{ m_gap.low, sampleTime } : Interval{ sampleTime, m_gap.high };
	VisitWindows( inner, PLACES_OF_TWO, [&]( const Interval &innerWindow )
	{
		Candidates found;
		m_finder.AddKeysOnLine( m_finder.LineBehind( m_joint ), innerWindow, CANDIDATES, found );
		const Candidate *onRun = isStart ? FindFitting( found, nullptr, m_next ) : FindFitting( found, m_previous, nullptr );
		if ( !onRun || onRun->key.time == sampleTime )
			return;
		const RunLines line = m_finder.LineThroughSample( onRun->key, sample );
		VisitWindows( outer, PLACES_OF_TWO, [&]( const Interval &window )
		{
			Candidates free;
			m_finder.AddKeysOnLine( line, window, CANDIDATES, free );
			const Candidate *key = isStart ? FindFitting( free, m_previous, &onRun->key ) : FindFitting( free, &onRun->key, m_next );
			if ( !key || key->key.time == sampleTime )
				return;
			if ( isStart )
				m_choices.push_back( { key->key, onRun->key } );
			else
				m_choices.push_back( { onRun->key, key->key } );
		} );
	} );
}

/*
Every combination of places for the keys of a joint. The values of the keys next to it may change a little.
*/
void JointChoices::ListRoughKeys( Joint kind )
{
	const RoughChain chain( m_finder );
	const bool hasOneKey = kind == Joint::CORNER || ( kind == Joint::LONE_SAMPLE && m_finder.IsEnd( m_joint ) );
	const std::vector< RoughChain::Times > times = chain.ListTimes( m_joint, kind, hasOneKey ? PLACES : PLACES_OF_TWO );
	std::vector< size_t > places( times.size(), 0 );
	size_t changed = 0;
	while ( changed < times.size() )
	{
		std::vector< RoughChain::Times > chosen = { { m_previous->time } };
		for ( size_t i = 0; i < times.size(); ++i )
			chosen.push_back( places[i] < times[i].size() ? RoughChain::Times{ times[i][places[i]] } : RoughChain::Times{} );
		chosen.push_back( { m_next->time } );
		Keys keys;
		if ( chain.Solve( chosen, keys ) )
			m_choices.push_back( { keys.begin() + 1, keys.end() - 1 } );

		for ( changed = 0; changed < times.size() && ++places[changed] >= times[changed].size(); ++changed )
			places[changed] = 0;
	}
}

std::vector< JointChoices::Keys > JointChoices::List( Joint kind, const Key *previous, const Key *next )
{
	m_previous = previous;
	m_next = next;
	m_choices.clear();
	if ( m_finder.HasRoughSamples() )
	{
		ListRoughKeys( kind );
		if ( kind == Joint::CORNER )
			ListRoughKeys( Joint::BRIDGE );
		return std::move( m_choices );
	}
	const bool isEnd = m_finder.IsEnd( m_joint );
	switch ( kind )
	{
	case Joint::NONE:
		break;
	case Joint::CORNER:
		ListMeetings();
		ListBridges();
		break;
	case Joint::BRIDGE:
		ListBridges();
		break;
	case Joint::LONE_SAMPLE:
	case Joint::LONE_KEY:
		if ( isEnd )
		{
			ListSingleKeys();
			break;
		}
		ListLoneSamples();
		ListLoneKeys();
		break;
	case Joint::LONE_PAIR:
		if ( isEnd )
			ListPairsAtEnd();
		else
			ListLonePairs();
		break;
	}
	return std::move( m_choices );
}

}
