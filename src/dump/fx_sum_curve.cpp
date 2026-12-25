/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_sum_curve.h"

#include <cfloat>
#include <optional>

namespace fx_curve
{

namespace
{
	/*
	Goes from the start to the end of the curve, one key after the other, and keeps the keys behind which one line reaches the most samples.
	*/
	class SumCurveSearch
	{
	public:
		explicit SumCurveSearch( const CurveSamples &samples );

		bool Find( Curve &curve );

	private:
		static constexpr int NO_KEY = -1;

		struct State
		{
			Key key;
			int previous;		// place in the list of all states
			int covered;		// the last sample that is not behind the key
			int reach;			// the last sample of a line that starts here
		};

		// All lines from one sample to the farthest one that a line reaches.
		struct NextRun
		{
			int last;
			LineFan lines;
		};

		float Lowest( int sample ) const { return m_samples.ranges[sample][0].low; }
		float Highest( int sample ) const { return m_samples.ranges[sample][0].high; }

		const NextRun &RunBehind( int sample );
		void MeasureReach( State &state );
		bool Reproduces( const Key &from, const Key &to, int first, int last ) const;
		const std::vector< float > &SpreadTimes( const Interval &times, int count );

		void AddState( int previous, float time, float value, int covered );
		void AddKeys( int previous, int covered, const Interval &slopes, const Interval &times, const LineFan *next, int count );
		void AddFreeKeys( int previous );
		void AddNextKeys( int previous );
		bool AddLastKey( int previous );
		void KeepBestStates( size_t first );

		const CurveSamples &m_samples;
		const int m_intervalCount;
		std::vector< double > m_times;
		std::vector< Interval > m_intervals;				// before rounding to float; both ends of the curve are keys and are not rounded
		std::vector< std::optional< NextRun > > m_runs;		// that start behind each sample
		std::vector< Interval > m_slopes;					// up to each sample, from the present key
		std::vector< State > m_states;
		std::vector< float > m_spreadTimes;
	};

	SumCurveSearch::SumCurveSearch( const CurveSamples &samples )
		: m_samples( samples )
		, m_intervalCount( samples.IntervalCount() )
		, m_intervals( IntervalsBeforeRounding( samples )[0] )
		, m_runs( m_intervalCount )
		, m_slopes( m_intervalCount + 1 )
	{
		for ( int i = 0; i <= m_intervalCount; ++i )
			m_times.push_back( SampleTime( i, m_intervalCount ) );
		m_intervals.back() = { Lowest( m_intervalCount ), Highest( m_intervalCount ) };
	}

	const SumCurveSearch::NextRun &SumCurveSearch::RunBehind( int sample )
	{
		std::optional< NextRun > &run = m_runs[sample];
		if ( !run )
		{
			const int first = sample + 1;
			run = { std::min( first + 1, m_intervalCount ), {} };
			if ( first < m_intervalCount )
				run->lines = LineFan( m_times[first], m_intervals[first], m_times[first + 1], m_intervals[first + 1] );
			while ( run->last < m_intervalCount && first < m_intervalCount )
			{
				LineFan longer = run->lines;
				longer.Restrict( m_times[run->last + 1], m_intervals[run->last + 1] );
				if ( longer.IsEmpty() )
					break;
				run->lines = std::move( longer );
				++run->last;
			}
		}
		return *run;
	}

	/*
	Also leaves the slopes with which a line reaches the samples.
	*/
	void SumCurveSearch::MeasureReach( State &state )
	{
		Interval slopes = { -DBL_MAX, DBL_MAX };
		state.reach = state.covered;
		m_slopes[state.reach] = slopes;
		while ( state.reach < m_intervalCount )
		{
			const int sample = state.reach + 1;
			const double inverse = 1.0 / ( m_times[sample] - state.key.time );
			slopes = Intersect( slopes, { ( m_intervals[sample].low - state.key.value[0] ) * inverse, ( m_intervals[sample].high - state.key.value[0] ) * inverse } );
			if ( slopes.IsEmpty() )
				break;
			m_slopes[sample] = slopes;
			state.reach = sample;
		}
	}

	bool SumCurveSearch::Reproduces( const Key &from, const Key &to, int first, int last ) const
	{
		for ( int sample = first; sample <= last; ++sample )
		{
			float value;
			Interpolate( from, to, 1, static_cast< float >( m_times[sample] ), &value );
			if ( !( value >= Lowest( sample ) && value <= Highest( sample ) ) )
				return false;
		}
		return true;
	}

	/*
	Numbers from all parts of an interval, short ones when it is wide.
	*/
	const std::vector< float > &SumCurveSearch::SpreadTimes( const Interval &times, int count )
	{
		constexpr double WIDE = 1e-4;
		constexpr double LARGEST_STEP = 0.8;		// of the distance between two times
		const double distance = times.Length() / count;
		double steps = 1.0;							// from 0 to 1
		while ( times.Length() > WIDE && 1.0 > distance * LARGEST_STEP * steps )
			steps *= 10.0;
		m_spreadTimes.clear();
		for ( int i = 0; i < count; ++i )
		{
			const double middle = times.low + distance * ( i + 0.5 );
			const float time = static_cast< float >( times.Length() > WIDE ? static_cast< int >( middle * steps + 0.5 ) / steps : middle );
			if ( time > 0.0f && time < 1.0f && ( m_spreadTimes.empty() || time > m_spreadTimes.back() ) )
				m_spreadTimes.push_back( time );
		}
		return m_spreadTimes;
	}

	/*
	The line to the key must give the samples behind the key before it.
	*/
	void SumCurveSearch::AddState( int previous, float time, float value, int covered )
	{
		State state = { { time, { value } }, previous, covered, covered };
		if ( value < m_samples.lowest || value > m_samples.highest || time >= m_times[covered + 1] )
			return;
		if ( previous != NO_KEY && !Reproduces( m_states[previous].key, state.key, m_states[previous].covered + 1, covered ) )
			return;
		MeasureReach( state );
		m_states.push_back( state );
	}

	/*
	Keys on the lines from the key before, if possible where these lines meet those of the next run.
	*/
	void SumCurveSearch::AddKeys( int previous, int covered, const Interval &slopes, const Interval &times, const LineFan *next, int count )
	{
		const Key from = m_states[previous].key;
		for ( const float time : SpreadTimes( times, count ) )
		{
			const double elapsed = static_cast< double >( time ) - from.time;
			if ( elapsed <= 0.0 )
				continue;
			const Interval values = { from.value[0] + slopes.low * elapsed, from.value[0] + slopes.high * elapsed };
			const double wanted = next ? std::clamp( next->At( time ).Middle(), values.low, values.high ) : values.Middle();
			AddState( previous, time, static_cast< float >( wanted ), covered );
		}
	}

	/*
	A second key between the same samples can be on any line of the next run.
	*/
	void SumCurveSearch::AddFreeKeys( int previous )
	{
		constexpr int TIMES = 12;
		constexpr int MAX_KEYS = 3;
		const State state = m_states[previous];
		const bool isSecondKey = state.previous != NO_KEY && m_states[state.previous].covered == state.covered;
		if ( isSecondKey || state.covered + 1 >= m_intervalCount )
			return;
		const NextRun &run = RunBehind( state.covered );
		int count = 0;
		for ( const float time : SpreadTimes( { state.key.time, m_times[state.covered + 1] }, TIMES ) )
		{
			const Interval values = run.lines.At( time );
			const float value = static_cast< float >( values.Middle() );
			if ( time <= state.key.time || value < values.low || value > values.high )
				continue;
			AddState( previous, time, value, state.covered );
			if ( ++count == MAX_KEYS )
				return;
		}
	}

	void SumCurveSearch::AddNextKeys( int previous )
	{
		constexpr int SHORTER_LINES = 3;
		constexpr int TIMES = 12;
		constexpr int TIMES_WITHOUT_CORNER = 3;
		State state = m_states[previous];
		if ( state.key.time > m_times[state.covered] )
			AddFreeKeys( previous );
		MeasureReach( state );
		const std::vector< Interval > slopes( m_slopes.begin(), m_slopes.begin() + state.reach + 1 );
		for ( int covered = std::min( state.reach, m_intervalCount - 1 ); covered > state.covered && covered > state.reach - SHORTER_LINES; --covered )
		{
			const Interval gap = { m_times[covered], m_times[covered + 1] };
			AddKeys( previous, covered, slopes[covered], gap.Part( 0.0, 0.5 ), nullptr, TIMES_WITHOUT_CORNER );
			if ( covered + 1 == m_intervalCount )
				continue;
			const NextRun &run = RunBehind( covered );
			const double start = state.key.value[0], elapsed = gap.low - state.key.time;
			const LineFan lines( state.key.time, { start, start }, gap.low, { start + slopes[covered].low * elapsed, start + slopes[covered].high * elapsed } );
			const Interval meeting = lines.MeetingTimes( run.lines, gap );
			if ( !meeting.IsEmpty() )
				AddKeys( previous, covered, slopes[covered], meeting, &run.lines, TIMES );
		}
	}

	bool SumCurveSearch::AddLastKey( int previous )
	{
		constexpr int MAX_VALUES = 4;
		const State &state = m_states[previous];
		if ( state.reach < m_intervalCount )
			return false;
		const float highest = std::min( Highest( m_intervalCount ), m_samples.highest );
		float value = std::max( Lowest( m_intervalCount ), m_samples.lowest );
		for ( int i = 0; i < MAX_VALUES && value <= highest; ++i, value = std::nextafter( value, FLT_MAX ) )
		{
			const Key key = { 1.0f, { value } };
			if ( Reproduces( state.key, key, state.covered + 1, m_intervalCount ) )
			{
				m_states.push_back( { key, previous, m_intervalCount, m_intervalCount } );
				return true;
			}
		}
		return false;
	}

	/*
	Next to the states with the longest lines it keeps some from which a second key between the same samples can start a longer one.
	*/
	void SumCurveSearch::KeepBestStates( size_t first )
	{
		constexpr size_t MAX_STATES = 6;
		constexpr size_t MAX_STARTS = 2;
		std::vector< State > states( m_states.begin() + first, m_states.end() );
		m_states.resize( first );
		std::stable_sort( states.begin(), states.end(), []( const State &a, const State &b ) { return a.reach > b.reach; } );
		for ( size_t i = 0; i < states.size() && i < MAX_STATES; ++i )
			m_states.push_back( states[i] );
		if ( states.size() <= MAX_STATES )
			return;
		states.erase( states.begin(), states.begin() + MAX_STATES );
		std::stable_sort( states.begin(), states.end(), []( const State &a, const State &b ) { return a.covered != b.covered ? a.covered > b.covered : a.key.time < b.key.time; } );
		for ( size_t i = 0; i < states.size() && i < MAX_STARTS; ++i )
			m_states.push_back( states[i] );
	}

	/*
	Keys at the samples do not need more keys than there are samples, so longer curves are no use.
	*/
	bool SumCurveSearch::Find( Curve &curve )
	{
		AddState( NO_KEY, 0.0f, std::max( Lowest( 0 ), m_samples.lowest ), 0 );
		size_t first = 0;
		for ( int keys = 1; keys <= m_intervalCount && first < m_states.size(); ++keys )
		{
			const size_t end = m_states.size();
			for ( size_t i = first; i < end; ++i )
			{
				if ( !AddLastKey( static_cast< int >( i ) ) )
					continue;
				curve = { 1, {} };
				for ( int state = static_cast< int >( m_states.size() ) - 1; state != NO_KEY; state = m_states[state].previous )
					curve.keys.push_back( m_states[state].key );
				std::reverse( curve.keys.begin(), curve.keys.end() );
				return true;
			}
			for ( size_t i = first; i < end; ++i )
				AddNextKeys( static_cast< int >( i ) );
			KeepBestStates( end );
			first = end;
		}
		return false;
	}
}

bool FindCurveOfSum( const CurveSamples &samples, Curve &curve )
{
	return SumCurveSearch( samples ).Find( curve );
}

}
