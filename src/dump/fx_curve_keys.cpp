/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_curve_keys.h"

#include "dump/fx_joint_choices.h"
#include "dump/fx_known_results.h"
#include "dump/fx_rough_chain.h"

#include <cfloat>
#include <climits>
#include <iterator>
#include <optional>

namespace fx_curve
{

static constexpr size_t NO_JOINT = SIZE_MAX;		// first and last key of a curve

/*
Two keys in a gap without a sample: close to the place where the lines meet, or anywhere in the two halves of the gap when they
do not. The ends of the gap are the only choice where a line leaves the allowed values right behind its last sample.
*/
void KeySearch::FillBridge( size_t joint )
{
	constexpr size_t LIMIT = 64;
	const Interval gap = m_finder.Gap( joint );
	const RunLines &lineBefore = m_finder.LineBefore( joint ), &lineBehind = m_finder.LineBehind( joint );
	const LineFan &before = lineBefore.fan[0], &after = lineBehind.fan[0];
	const double left = before.At( gap.low ).Middle() - after.At( gap.low ).Middle();
	const double right = before.At( gap.high ).Middle() - after.At( gap.high ).Middle();
	const bool meet = ( left < 0.0 ) != ( right < 0.0 );
	const double middle = gap.low + gap.Length() * ( meet ? left / ( left - right ) : 0.5 );
	const double reach = gap.Length() * ( meet ? 0.2 : 1.0 );

	Slot first = { joint, {} }, second = first;
	m_finder.AddPixelsOnLine( lineBefore, gap, first.candidates );
	m_finder.AddPixelsOnLine( lineBehind, gap, second.candidates );
	m_finder.AddKeysOnLine( lineBefore, { std::max( gap.low, middle - reach ), middle }, LIMIT, first.candidates );
	m_finder.AddKeyOnLine( lineBefore, static_cast< float >( gap.low ), first.candidates );
	m_finder.AddKeysOnLine( lineBehind, { middle, std::min( gap.high, middle + reach ) }, LIMIT, second.candidates );
	m_finder.AddKeyOnLine( lineBehind, static_cast< float >( gap.high ), second.candidates );
	m_slots.push_back( std::move( first ) );
	m_slots.push_back( std::move( second ) );
}

/*
One sample between two keys: every key on the first line fixes the line through the sample and so the place of the second key.
*/
void KeySearch::FillLoneSample( size_t joint )
{
	constexpr size_t LIMIT = 200;
	const Interval gap = m_finder.Gap( joint );
	const int sample = m_finder.Layout().runs[joint].first - 1;
	const float sampleTime = m_finder.Time( sample );
	Slot first = { joint, {} }, second = first;
	m_finder.AddKeysOnLine( m_finder.LineBefore( joint ), { gap.low, sampleTime }, LIMIT, first.candidates );
	m_finder.AddKeyOnLine( m_finder.LineBefore( joint ), static_cast< float >( gap.low ), first.candidates );
	for ( const Candidate &candidate : first.candidates )
	{
		if ( candidate.key.time >= sampleTime || second.candidates.size() > LIMIT )
			continue;
		Candidates found;
		m_finder.AddMeetings( m_finder.LineThroughSample( candidate.key, sample ), m_finder.LineBehind( joint ), { sampleTime, gap.high }, 8, found );
		second.candidates.insert( second.candidates.end(), found.begin(), found.end() );
	}
	m_slots.push_back( std::move( first ) );
	m_slots.push_back( std::move( second ) );
}

void KeySearch::FillLoneKey( size_t joint )
{
	constexpr size_t LIMIT = 64;
	const Interval gap = m_finder.Gap( joint );
	const int sample = m_finder.Layout().runs[joint].first - 1;
	const float sampleTime = m_finder.Time( sample );
	Slot slots[3] = { { joint, {} }, { joint, {} }, { joint, {} } };
	m_finder.AddKeysOnLine( m_finder.LineBefore( joint ), { gap.low, sampleTime }, LIMIT, slots[0].candidates );
	m_finder.AddKeyOnLine( m_finder.LineBefore( joint ), static_cast< float >( gap.low ), slots[0].candidates );
	m_finder.AddSample( sample, slots[1].candidates );
	m_finder.AddKeysOnLine( m_finder.LineBehind( joint ), { sampleTime, gap.high }, LIMIT, slots[2].candidates );
	m_finder.AddKeyOnLine( m_finder.LineBehind( joint ), static_cast< float >( gap.high ), slots[2].candidates );
	for ( Slot &slot : slots )
		m_slots.push_back( std::move( slot ) );
}

/*
Joints with so much freedom that a few places for every key must do.
*/
void KeySearch::FillWithChoices( size_t joint )
{
	std::vector< Slot > slots;
	for ( const std::vector< Key > &keys : JointChoices( m_finder, joint ).List( m_joints.At( joint ), nullptr, nullptr ) )
	{
		slots.resize( keys.size(), { joint, {} } );
		for ( size_t i = 0; i < keys.size(); ++i )
		{
			const Key &key = keys[i];
			Candidates &candidates = slots[i].candidates;
			const auto isSame = [&]( const Candidate &other ) { return other.key.time == key.time && other.key.value[0] == key.value[0]; };
			if ( std::none_of( candidates.begin(), candidates.end(), isSame ) )
				candidates.push_back( { key, m_finder.KeyDigits( key ) } );
		}
	}
	if ( slots.empty() )
		slots.push_back( { joint, {} } );
	std::move( slots.begin(), slots.end(), std::back_inserter( m_slots ) );
}

/*
The key between a lone sample at the end of the curve and the next run. Very close to the sample it would look like a mistake.
*/
void KeySearch::FillEnd( size_t joint )
{
	constexpr size_t LIMIT = 200;
	const bool isStart = joint == 0;
	const RunLines &line = m_finder.LineBehind( joint );
	const Interval gap = m_finder.Gap( joint );
	Slot slot = { joint, {} };
	m_finder.AddKeysOnLine( line, isStart ? gap.Part( 0.05, 1.0 ) : gap.Part( 0.0, 0.95 ), LIMIT, slot.candidates );
	m_finder.AddKeyOnLine( line, static_cast< float >( isStart ? gap.high : gap.low ), slot.candidates );
	m_slots.push_back( std::move( slot ) );
}

void KeySearch::FillJoint( size_t joint )
{
	switch ( m_joints.At( joint ) )
	{
	case Joint::NONE:
		break;
	case Joint::CORNER:
		m_slots.push_back( { joint, {} } );
		m_finder.AddMeetings( m_finder.LineBefore( joint ), m_finder.LineBehind( joint ), m_finder.Gap( joint ), 64, m_slots.back().candidates );
		break;
	case Joint::BRIDGE:
		FillBridge( joint );
		break;
	case Joint::LONE_SAMPLE:
		if ( m_finder.IsEnd( joint ) )
			FillEnd( joint );
		else
			FillLoneSample( joint );
		break;
	case Joint::LONE_KEY:
		FillLoneKey( joint );
		break;
	case Joint::LONE_PAIR:
		FillWithChoices( joint );
		break;
	}
}

/*
The values of rough samples are chosen later, together with those of all other keys.
*/
void KeySearch::FillWithTimes( size_t joint )
{
	constexpr int PLACES = 16;
	for ( const RoughChain::Times &times : RoughChain( m_finder ).ListTimes( joint, m_joints.At( joint ), PLACES ) )
	{
		m_slots.push_back( { joint, {} } );
		for ( const float time : times )
			m_slots.back().candidates.push_back( { { time, {} }, 0 } );
	}
}

void KeySearch::FillSlots()
{
	m_slots.assign( 1, { NO_JOINT, {} } );
	m_finder.AddSample( 0, m_slots.back().candidates );
	for ( size_t joint = 0; joint < m_finder.JointCount(); ++joint )
	{
		if ( m_finder.HasRoughSamples() )
			FillWithTimes( joint );
		else
			FillJoint( joint );
	}
	m_slots.push_back( { NO_JOINT, {} } );
	m_finder.AddSample( m_finder.Samples().IntervalCount(), m_slots.back().candidates );
}

/*
A detour over the whole range of values is worth many digits.
*/
int KeySearch::CostOfChange( const Key &from, const Key &to ) const
{
	const CurveSamples &samples = m_finder.Samples();
	float change = 0.0f;
	for ( int dimension = 0; dimension < samples.dimensions; ++dimension )
		change = std::max( change, std::fabs( to.value[dimension] - from.value[dimension] ) );
	return static_cast< int >( COST_OF_DETOUR * change / samples.highest );
}

/*
Connects a candidate with the best key before it.
*/
void KeySearch::AddState( const Candidate &candidate, const States &previous, States &states ) const
{
	State state = { candidate.key, INT_MAX, -1 };
	for ( size_t from = 0; from < previous.size(); ++from )
	{
		if ( previous[from].key.time >= candidate.key.time )
			continue;
		const int cost = previous[from].cost + candidate.digits + CostOfChange( previous[from].key, candidate.key );
		if ( cost < state.cost && m_finder.Reproduces( previous[from].key, candidate.key ) )
		{
			state.cost = cost;
			state.previous = static_cast< int >( from );
		}
	}
	if ( state.previous >= 0 )
		states.push_back( state );
}

bool KeySearch::ChooseRoughKeys( const std::vector< const Slot * > &slots, Curve &curve ) const
{
	std::vector< RoughChain::Times > times;
	for ( const Slot *slot : slots )
	{
		RoughChain::Times &timesOfKey = times.emplace_back();
		for ( const Candidate &candidate : slot->candidates )
			timesOfKey.push_back( candidate.key.time );
	}
	times.front() = { 0.0f };
	times.back() = { 1.0f };
	curve.dimensions = m_finder.Samples().dimensions;
	return RoughChain( m_finder ).Solve( times, curve.keys );
}

/*
Takes one candidate for every key so that all samples come out exactly; among those choices the one with the least ups and downs
and the shortest numbers.
*/
bool KeySearch::ChooseKeys( const std::vector< const Slot * > &slots, Curve &curve, size_t &failedSlot ) const
{
	if ( m_finder.HasRoughSamples() )
	{
		failedSlot = slots.size() - 1;
		return ChooseRoughKeys( slots, curve );
	}
	std::vector< States > states( slots.size() );
	for ( size_t i = 0; i < slots.size(); ++i )
	{
		failedSlot = i;
		for ( const Candidate &candidate : slots[i]->candidates )
		{
			if ( i == 0 )
				states[i].push_back( { candidate.key, candidate.digits, -1 } );
			else
				AddState( candidate, states[i - 1], states[i] );
		}
		if ( states[i].empty() )
			return false;
	}

	const auto isCheaper = []( const State &a, const State &b ) { return a.cost < b.cost; };
	int choice = static_cast< int >( std::min_element( states.back().begin(), states.back().end(), isCheaper ) - states.back().begin() );
	curve.dimensions = m_finder.Samples().dimensions;
	curve.keys.resize( slots.size() );
	for ( size_t i = slots.size(); i-- > 0; )
	{
		curve.keys[i] = states[i][choice].key;
		choice = states[i][choice].previous;
	}
	return true;
}

/*
The place where two lines meet need not have a float for its time and value. The original had another key there then.
*/
bool KeySearch::AddKeyToJoint( size_t failedSlot )
{
	for ( size_t i = failedSlot + 1; i-- > 0; )
	{
		const size_t joint = m_slots[i].joint;
		if ( joint == NO_JOINT || m_finder.IsEnd( joint ) )
			continue;
		Joint &kind = m_joints.runs[joint].joint;
		if ( kind == Joint::CORNER || kind == Joint::LONE_SAMPLE )
		{
			kind = kind == Joint::CORNER ? Joint::BRIDGE : Joint::LONE_KEY;
			return true;
		}
	}
	return false;
}

bool KeySearch::Solve( Curve &curve )
{
	if ( !m_finder.HasLines() )
		return false;
	size_t failedSlot = 0;
	do
	{
		FillSlots();
		std::vector< const Slot * > slots;
		for ( const Slot &slot : m_slots )
			slots.push_back( &slot );
		if ( ChooseKeys( slots, curve, failedSlot ) )
			return true;
	}
	while ( AddKeyToJoint( failedSlot ) );
	return false;
}

bool KeySearch::SolveWith( const std::vector< JointKeys > &given, Curve &curve ) const
{
	std::vector< Slot > givenSlots;
	std::vector< const Slot * > slots;
	givenSlots.reserve( given.size() * 3 );
	size_t added = NO_JOINT;
	for ( const Slot &slot : m_slots )
	{
		const auto keys = std::find_if( given.begin(), given.end(), [&]( const JointKeys &keys ) { return keys.joint == slot.joint; } );
		if ( keys == given.end() )
		{
			slots.push_back( &slot );
			continue;
		}
		if ( slot.joint == added )
			continue;
		added = slot.joint;
		for ( const Key &key : keys->keys )
		{
			givenSlots.push_back( { slot.joint, { { key, 0 } } } );
			slots.push_back( &givenSlots.back() );
		}
	}
	size_t failedSlot;
	return ChooseKeys( slots, curve, failedSlot );
}

std::vector< JointKeys > KeySearch::SplitCurve( const Curve &curve ) const
{
	std::vector< JointKeys > joints;
	for ( size_t i = 0; i < m_slots.size(); ++i )
	{
		if ( m_slots[i].joint == NO_JOINT )
			continue;
		if ( joints.empty() || joints.back().joint != m_slots[i].joint )
			joints.push_back( { m_slots[i].joint, {} } );
		joints.back().keys.push_back( curve.keys[i] );
	}
	return joints;
}

/*
The next key goes to the farthest sample that a line from the last key reaches without changing a sample between them.
*/
bool KeysAtSamples( const CurveSamples &samples, Curve &curve )
{
	constexpr int MAX_VALUES = 4;
	const int intervalCount = samples.IntervalCount();
	const auto makeKey = [&]( int sample, int choice )
	{
		Key key = { SampleTime( sample, intervalCount ), {} };
		for ( int dimension = 0; dimension < samples.dimensions; ++dimension )
		{
			const ValueRange &range = samples.ranges[sample][dimension];
			const Interval interval = { range.low, range.high };
			float value = IsRough( range ) ? ShortestNumber( interval.Part( 0.25, 0.75 ) ) : static_cast< float >( interval.Middle() );
			for ( int i = 0; i < choice; ++i )
				value = value < range.high ? std::nextafter( value, FLT_MAX ) : range.low;
			key.value[dimension] = std::clamp( value, samples.lowest, samples.highest );
		}
		return key;
	};
	const auto reproduces = [&]( const Key &from, const Key &to, int first, int last )
	{
		for ( int sample = first; sample <= last; ++sample )
		{
			float value[MAX_DIMENSIONS];
			Interpolate( from, to, samples.dimensions, SampleTime( sample, intervalCount ), value );
			for ( int dimension = 0; dimension < samples.dimensions; ++dimension )
			{
				const ValueRange &range = samples.ranges[sample][dimension];
				if ( !( value[dimension] >= range.low && value[dimension] <= range.high ) )
					return false;
			}
		}
		return true;
	};

	Curve found = { samples.dimensions, { makeKey( 0, 0 ) } };
	int current = 0;
	while ( current < intervalCount )
	{
		int farthest = current;
		Key next = {};
		for ( int sample = intervalCount; sample > current && farthest == current; --sample )
		{
			for ( int choice = 0; choice < MAX_VALUES && farthest == current; ++choice )
			{
				const Key key = makeKey( sample, choice );
				if ( reproduces( found.keys.back(), key, current ? current + 1 : 0, sample ) )
				{
					farthest = sample;
					next = key;
				}
			}
		}
		if ( farthest == current )
			return false;
		found.keys.push_back( next );
		current = farthest;
	}
	curve = std::move( found );
	return true;
}

/*
The simplest layout does not always have keys that give all samples exactly. Some layouts need a line that only just touches the
limits of the samples, which no rounded number can reach; a distance from the limits excludes them.
*/
static bool CalculateKeys( const CurveSamples &samples, RunLayout &usedLayout, Curve &curve )
{
	constexpr size_t MAX_LAYOUTS = 6;
	constexpr double DISTANCE = 1e-6;
	for ( const double distance : { 0.0, DISTANCE } )
	{
		for ( const RunLayout &layout : FindMoreLayouts( IntervalsBeforeRounding( samples, distance ), samples.dimensions, MAX_LAYOUTS ) )
		{
			Curve found;
			if ( ( !curve.keys.empty() && layout.KeyCount() >= curve.keys.size() ) || !KeySearch( samples, layout ).Solve( found ) )
				continue;
			if ( curve.keys.empty() || found.keys.size() < curve.keys.size() )
			{
				usedLayout = layout;
				curve = std::move( found );
			}
			if ( curve.keys.size() == layout.KeyCount() )
				return true;
		}
	}
	return !curve.keys.empty() || KeysAtSamples( samples, curve );
}

static std::optional< CurveFit > CalculateCurve( const CurveSamples &samples )
{
	CurveFit fit = { samples, {}, {} };
	return CalculateKeys( samples, fit.layout, fit.curve ) ? std::optional( std::move( fit ) ) : std::nullopt;
}

bool FitCurve( CurveFit &fit )
{
	static KnownResults< std::optional< CurveFit > > known;
	const CurveSamples &samples = fit.samples;
	ResultKey key;
	key.Add( samples.dimensions );
	key.Add( samples.lowest );
	key.Add( samples.highest );
	key.Add( samples.window );
	key.Add( samples.hasOnlyPixels );
	key.Add( samples.ranges );
	const std::optional< CurveFit > &result = known.Get( key, [&] { return CalculateCurve( samples ); } );
	if ( result )
		fit = *result;
	return result.has_value();
}

}
