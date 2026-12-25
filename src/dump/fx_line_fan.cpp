/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_line_fan.h"

#include <algorithm>
#include <cfloat>
#include <utility>

namespace fx_curve
{

LineFan::LineFan( double time0, const Interval &value0, double time1, const Interval &value1 )
	: m_time0( time0 )
	, m_time1( time1 )
{
	if ( value0.IsEmpty() || value1.IsEmpty() )
		return;
	constexpr size_t USUAL_CORNERS = 8;
	m_corners.reserve( USUAL_CORNERS );
	m_corners = { { value0.low, value1.low }, { value0.high, value1.low }, { value0.high, value1.high }, { value0.low, value1.high } };
}

void LineFan::Restrict( double time, const Interval &value )
{
	const double weight = Weight( time );
	CutOff( weight, value.low, 1.0 );
	CutOff( weight, value.high, -1.0 );
}

/*
Removes the part of the polygon whose lines are on the wrong side of a limit.
*/
void LineFan::CutOff( double weight, double limit, double side )
{
	const auto distance = [&]( const Line &line ) { return side * ( line.value0 + ( line.value1 - line.value0 ) * weight - limit ); };
	if ( std::none_of( m_corners.begin(), m_corners.end(), [&]( const Line &line ) { return distance( line ) < 0.0; } ) )
		return;

	thread_local std::vector< Line > kept;		// this function runs very often, a new one every time would cost more than the rest
	kept.clear();
	Line previous = m_corners.back();
	double previousDistance = distance( previous );
	for ( const Line &corner : m_corners )
	{
		const double cornerDistance = distance( corner );
		if ( ( previousDistance >= 0.0 ) != ( cornerDistance >= 0.0 ) )
		{
			const double part = previousDistance / ( previousDistance - cornerDistance );
			kept.push_back( { previous.value0 + ( corner.value0 - previous.value0 ) * part, previous.value1 + ( corner.value1 - previous.value1 ) * part } );
		}
		if ( cornerDistance >= 0.0 )
			kept.push_back( corner );
		previous = corner;
		previousDistance = cornerDistance;
	}
	m_corners.assign( kept.begin(), kept.end() );
}

Interval LineFan::At( double time ) const
{
	const double weight = Weight( time );
	Interval values = { DBL_MAX, -DBL_MAX };
	for ( const Line &line : m_corners )
	{
		const double value = line.value0 + ( line.value1 - line.value0 ) * weight;
		values.low = std::min( values.low, value );
		values.high = std::max( values.high, value );
	}
	return values;
}

double LineFan::MiddleAt( double time ) const
{
	const double weight = Weight( time );
	double sum = 0.0;
	for ( const Line &line : m_corners )
		sum += line.value0 + ( line.value1 - line.value0 ) * weight;
	return sum / static_cast< double >( m_corners.size() );
}

Interval LineFan::MeetingTimes( const LineFan &other, const Interval &times ) const
{
	Interval meeting = { DBL_MAX, -DBL_MAX };
	const auto include = [&]( double time )
	{
		meeting.low = std::min( meeting.low, time );
		meeting.high = std::max( meeting.high, time );
	};

	for ( const double time : { times.low, times.high } )
	{
		if ( !Intersect( At( time ), other.At( time ) ).IsEmpty() )
			include( time );
	}

	// the outermost meeting points belong to corners of both polygons
	const double weights[2] = { Weight( times.low ), Weight( times.high ) };
	const double otherWeights[2] = { other.Weight( times.low ), other.Weight( times.high ) };
	for ( const Line &a : m_corners )
	{
		for ( const Line &b : other.m_corners )
		{
			double difference[2];
			for ( int i = 0; i < 2; ++i )
				difference[i] = a.value0 + ( a.value1 - a.value0 ) * weights[i] - b.value0 - ( b.value1 - b.value0 ) * otherWeights[i];
			if ( ( difference[0] < 0.0 ) != ( difference[1] < 0.0 ) )
				include( times.low + times.Length() * ( difference[0] / ( difference[0] - difference[1] ) ) );
		}
	}
	return meeting;
}

}
