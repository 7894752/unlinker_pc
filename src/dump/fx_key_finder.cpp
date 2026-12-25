/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_key_finder.h"

namespace fx_curve
{

KeyFinder::KeyFinder( const CurveSamples &samples, const RunLayout &layout )
	: m_samples( samples )
	, m_intervals( IntervalsBeforeRounding( samples ) )
	, m_layout( layout )
{
	m_lines.reserve( layout.runs.size() );
	for ( const Run &run : layout.runs )
		m_lines.emplace_back( m_intervals, samples.dimensions, run.first, run.last );
	m_hasRoughSamples = std::any_of( samples.ranges.begin(), samples.ranges.end(), []( const auto &sample ) { return IsRough( sample[0] ); } );
}

bool KeyFinder::HasLines() const
{
	return !m_lines.empty() && std::none_of( m_lines.begin(), m_lines.end(), []( const RunLines &lines ) { return lines.IsEmpty(); } );
}

Interval KeyFinder::Gap( size_t joint ) const
{
	const double start = joint == 0 ? 0.0 : Time( m_layout.runs[joint - 1].last );
	const double end = joint == m_layout.runs.size() ? 1.0 : Time( m_layout.runs[joint].first );
	return { start, end };
}

RunLines KeyFinder::LineThroughSample( const Key &key, int sample ) const
{
	RunLines line = m_lines[0];
	for ( int dimension = 0; dimension < m_samples.dimensions; ++dimension )
	{
		const double value = key.value[dimension];
		line.fan[dimension] = LineFan( key.time, { value, value }, Time( sample ), m_intervals[dimension][sample] );
	}
	return line;
}

void KeyFinder::Numbers::Add( float newValue, int newDigits )
{
	value[count] = newValue;
	digits[count] = newDigits;
	++count;
}

/*
The numbers to try for a value: the simplest ones when the interval is so narrow that all of them give nearly the same curve,
otherwise the simplest one and the simplest one near the middle.
*/
KeyFinder::Numbers KeyFinder::ListNumbers( const Interval &allowed ) const
{
	Numbers numbers;
	if ( allowed.IsEmpty() )
		return numbers;
	if ( const float *pixel = m_samples.window->values.FindNearest( allowed ) )
		numbers.Add( *pixel, 0 );
	if ( m_samples.hasOnlyPixels )
		return numbers;
	if ( allowed.Length() > EXACT_LENGTH )
	{
		const auto addOne = [&]( float value, int digits ) { numbers.Add( value, digits ); return false; };
		VisitDecimals( allowed, 1, FLOAT_DIGITS, addOne );
		VisitDecimals( allowed.Part( 1.0 / 3.0, 2.0 / 3.0 ), 1, FLOAT_DIGITS, addOne );
		return numbers;
	}
	VisitDecimals( allowed, 1, FLOAT_DIGITS, [&]( float value, int digits )
	{
		numbers.Add( value, digits );
		return numbers.count < MAX_NUMBERS;
	} );
	return numbers;
}

int KeyFinder::TimeDigits( float time ) const
{
	return m_samples.window->times.Contains( time ) ? 0 : SignificantDigits( time );
}

int KeyFinder::KeyDigits( const Key &key ) const
{
	int digits = TimeDigits( key.time );
	for ( int dimension = 0; dimension < m_samples.dimensions; ++dimension )
		digits += m_samples.window->values.Contains( key.value[dimension] ) ? 0 : SignificantDigits( key.value[dimension] );
	return digits;
}

/*
Adds keys for one time. The first one takes the simplest number in every dimension, the second one the second number and so on.
*/
void KeyFinder::AddKeys( float time, const ValueIntervals &values, Candidates &candidates ) const
{
	std::array< Numbers, MAX_DIMENSIONS > numbers;
	int count = 0;
	for ( int dimension = 0; dimension < m_samples.dimensions; ++dimension )
	{
		numbers[dimension] = ListNumbers( Intersect( values[dimension], { m_samples.lowest, m_samples.highest } ) );
		if ( numbers[dimension].count == 0 )
			return;
		count = std::max( count, numbers[dimension].count );
	}
	const int timeDigits = TimeDigits( time );
	for ( int i = 0; i < count; ++i )
	{
		Candidate candidate = { { time, {} }, timeDigits };
		for ( int dimension = 0; dimension < m_samples.dimensions; ++dimension )
		{
			const Numbers &choices = numbers[dimension];
			const int choice = std::min( i, choices.count - 1 );
			candidate.key.value[dimension] = choices.value[choice];
			candidate.digits += choices.digits[choice];
		}
		candidates.push_back( candidate );
	}
}

void KeyFinder::AddKeyOnLine( const RunLines &line, float time, Candidates &candidates ) const
{
	if ( time <= 0.0f || time >= 1.0f || ( m_samples.hasOnlyPixels && TimeDigits( time ) > 0 ) )
		return;
	ValueIntervals values;
	for ( int dimension = 0; dimension < m_samples.dimensions; ++dimension )
		values[dimension] = WidenByHalfSteps( line.fan[dimension].At( time ) );
	AddKeys( time, values, candidates );
}

void KeyFinder::AddKeysOnLine( const RunLines &line, const Interval &times, size_t limit, Candidates &candidates ) const
{
	if ( times.low == times.high )
	{
		AddKeyOnLine( line, static_cast< float >( times.low ), candidates );
		return;
	}
	int remaining = static_cast< int >( limit ) * 8;
	AddPixelsOnLine( line, times, candidates );
	if ( m_samples.hasOnlyPixels )
		return;
	VisitDecimals( times, 1, EDITOR_DIGITS, [&]( float time, int )
	{
		AddKeyOnLine( line, time, candidates );
		return candidates.size() < limit && --remaining > 0;
	} );
}

/*
Exact samples allow only a tiny range of values, so a pixel there is no accident.
*/
void KeyFinder::AddPixelsOnLine( const RunLines &line, const Interval &times, Candidates &candidates ) const
{
	for ( const float time : m_samples.window->times.List( times ) )
	{
		if ( time <= 0.0f || time >= 1.0f )
			continue;
		if ( const float *value = m_samples.window->values.FindNearest( WidenByHalfSteps( line.fan[0].At( time ) ) ) )
			candidates.push_back( { { time, { *value } }, 0 } );
	}
}

/*
Samples with a wide range, like colors, leave a wide choice of places.
*/
void KeyFinder::AddMeetings( const RunLines &a, const RunLines &b, const Interval &times, size_t limit, Candidates &candidates ) const
{
	constexpr double WIDE_PART = 0.02;
	constexpr int WINDOWS = 8;

	const Interval meeting = a.MeetingTimes( b, times );
	if ( meeting.IsEmpty() )
		return;
	int remaining = static_cast< int >( limit ) * 20;
	const auto addAt = [&]( float time, int )
	{
		if ( time > 0.0f && time < 1.0f )
		{
			ValueIntervals values;
			for ( int dimension = 0; dimension < m_samples.dimensions; ++dimension )
				values[dimension] = Intersect( WidenByHalfSteps( a.fan[dimension].At( time ) ), WidenByHalfSteps( b.fan[dimension].At( time ) ) );
			AddKeys( time, values, candidates );
		}
		return candidates.size() < limit && --remaining > 0;
	};
	if ( m_samples.hasOnlyPixels )
	{
		for ( const float time : m_samples.window->times.List( WidenByHalfSteps( meeting ) ) )
			addAt( time, 0 );
		return;
	}
	if ( meeting.Length() < WIDE_PART * times.Length() )
	{
		if ( const float *time = m_samples.window->times.FindNearest( WidenByHalfSteps( meeting ) ) )
			addAt( *time, 0 );
		VisitDecimals( WidenByHalfSteps( meeting ), 1, FLOAT_DIGITS, addAt );
		return;
	}
	for ( int i = 0; i < WINDOWS; ++i )
	{
		const auto addOne = [&]( float time, int ) { addAt( time, 0 ); return false; };
		VisitDecimals( meeting.Part( static_cast< double >( i ) / WINDOWS, static_cast< double >( i + 1 ) / WINDOWS ), 1, FLOAT_DIGITS, addOne );
	}
}

void KeyFinder::AddSample( int sample, Candidates &candidates ) const
{
	ValueIntervals values;
	for ( int dimension = 0; dimension < m_samples.dimensions; ++dimension )
		values[dimension] = m_intervals[dimension][sample];
	AddKeys( Time( sample ), values, candidates );
}

int KeyFinder::FirstSampleBehind( float time ) const
{
	int sample = static_cast< int >( time * m_samples.IntervalCount() );
	while ( Time( sample ) <= time )
		++sample;
	return sample;
}

void KeyFinder::NarrowValuesBehind( const Key &previous, float time, ValueIntervals &values ) const
{
	const int firstSample = FirstSampleBehind( previous.time );
	const double duration = static_cast< double >( time ) - previous.time;
	for ( int dimension = 0; dimension < m_samples.dimensions; ++dimension )
	{
		const double start = previous.value[dimension];
		for ( int sample = firstSample; sample <= m_samples.IntervalCount() && Time( sample ) <= time; ++sample )
		{
			const double extension = duration / ( static_cast< double >( Time( sample ) ) - previous.time );
			const Interval &value = m_intervals[dimension][sample];
			values[dimension] = Intersect( values[dimension], { start + ( value.low - start ) * extension, start + ( value.high - start ) * extension } );
		}
	}
}

bool KeyFinder::Reproduces( const Key &from, const Key &to, int dimension ) const
{
	for ( int sample = from.time > 0.0f ? FirstSampleBehind( from.time ) : 0; sample <= m_samples.IntervalCount() && Time( sample ) <= to.time; ++sample )
	{
		float value[MAX_DIMENSIONS];
		Interpolate( from, to, m_samples.dimensions, Time( sample ), value );
		const ValueRange &range = m_samples.ranges[sample][dimension];
		if ( !( value[dimension] >= range.low && value[dimension] <= range.high ) )
			return false;
	}
	return true;
}

bool KeyFinder::Reproduces( const Key &from, const Key &to ) const
{
	for ( int dimension = 0; dimension < m_samples.dimensions; ++dimension )
	{
		if ( !Reproduces( from, to, dimension ) )
			return false;
	}
	return true;
}

}
