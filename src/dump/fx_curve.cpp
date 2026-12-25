/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_curve.h"

#include <algorithm>
#include <cfloat>
#include <cmath>

namespace fx_curve
{

ScaleRule RotationRule( int intervalCount )
{
	constexpr float RADIANS_PER_DEGREE = 0.017453292f;
	return { RADIANS_PER_DEGREE, intervalCount * 1000.0 };
}

ScaleRule VelocityRule( int intervalCount )
{
	return { static_cast< float >( 1.0 / ( intervalCount * 1000.0 ) ) };
}

void CompleteGraph( Graph &graph, int dimensions, float first, float last )
{
	if ( graph.curve[0].keys.empty() )
		graph.curve[0] = { dimensions, { { 0.0f, { first, first, first } }, { 1.0f, { last, last, last } } } };
	if ( graph.curve[1].keys.empty() )
		graph.curve[1] = graph.curve[0];
}

size_t NumberCount( const Curve &curve )
{
	const auto isLikeFirst = [&]( const Key &key ) { return std::equal( key.value, key.value + curve.dimensions, curve.keys.front().value ); };
	const bool isConstant = std::all_of( curve.keys.begin(), curve.keys.end(), isLikeFirst );
	return ( isConstant ? 1 : curve.keys.size() ) * ( curve.dimensions + 1 );
}

/*
Curves with one dimension are interpolated in one expression, colors with a factor that is rounded to float first.
*/
void Interpolate( const Key &from, const Key &to, int dimensions, float time, float *result )
{
	const double elapsed = static_cast< double >( time ) - from.time;
	const double duration = static_cast< double >( to.time ) - from.time;
	if ( dimensions == 1 )
	{
		result[0] = static_cast< float >( elapsed * ( static_cast< double >( to.value[0] ) - from.value[0] ) / duration + from.value[0] );
		return;
	}
	const float lerp = static_cast< float >( elapsed / duration );
	for ( int i = 0; i < dimensions; ++i )
		result[i] = static_cast< float >( ( static_cast< double >( to.value[i] ) - from.value[i] ) * lerp + from.value[i] );
}

void Evaluate( const Curve &curve, float time, float *result )
{
	size_t next = 1;
	while ( next + 1 < curve.keys.size() && curve.keys[next].time < time )
		++next;
	Interpolate( curve.keys[next - 1], curve.keys[next], curve.dimensions, time, result );
}

float Sample( const Curve &curve, float factor, float time )
{
	float value;
	Evaluate( curve, time, &value );
	return static_cast< float >( static_cast< double >( value ) * factor );
}

/*
The interpolation the linker uses while it looks for the number of samples; it always rounds the factor.
*/
static void InterpolateSamples( const Key &from, const Key &to, int dimensions, float time, float *result )
{
	const float lerp = static_cast< float >( ( static_cast< double >( time ) - from.time ) / ( static_cast< double >( to.time ) - from.time ) );
	for ( int i = 0; i < dimensions; ++i )
		result[i] = static_cast< float >( ( static_cast< double >( to.value[i] ) - from.value[i] ) * lerp + from.value[i] );
}

/*
Sample that the linker takes at the end of an interval while it looks for the number of samples. The key gives the place where
the search for the line starts.
*/
static Key TakeSample( const Curve &curve, int index, int intervalCount, size_t nearestKey )
{
	if ( index == 0 )
	{
		Key first = curve.keys[0];
		first.time = 0.0f;
		return first;
	}
	const auto isBefore = [&]( size_t key ) { return static_cast< double >( curve.keys[key].time ) * intervalCount < index; };
	size_t next = std::max< size_t >( nearestKey, 1 );
	while ( next > 1 && !isBefore( next - 1 ) )
		--next;
	while ( next + 1 < curve.keys.size() && isBefore( next ) )
		++next;
	Key sample;
	sample.time = SampleTime( index, intervalCount );
	InterpolateSamples( curve.keys[next - 1], curve.keys[next], curve.dimensions, sample.time, sample.value );
	return sample;
}

/*
Difference between a key and the line between the samples around it.
*/
static float KeyError( const Curve &curve, size_t index, int intervalCount )
{
	const Key &key = curve.keys[index];
	const int interval = static_cast< int >( static_cast< double >( key.time ) * intervalCount );
	const Key before = TakeSample( curve, interval, intervalCount, index );
	const Key after = TakeSample( curve, interval + 1, intervalCount, index );
	float value[MAX_DIMENSIONS];
	InterpolateSamples( before, after, curve.dimensions, key.time, value );
	float largest = 0.0f;
	for ( int i = 0; i < curve.dimensions; ++i )
		largest = std::max( largest, std::fabs( static_cast< float >( static_cast< double >( key.value[i] ) - value[i] ) ) );
	return largest;
}

float LargestError( const Curve &curve, int intervalCount, size_t firstKey, size_t keyCount )
{
	float largest = 0.0f;
	for ( size_t key = firstKey; key < firstKey + keyCount; ++key )
		largest = std::max( largest, KeyError( curve, key, intervalCount ) );
	return largest;
}

ErrorProfile MeasureErrors( const Curve &curve, int maxIntervalCount, size_t firstKey, size_t keyCount )
{
	ErrorProfile profile = {};
	for ( int i = 0; i < maxIntervalCount; ++i )
		profile[i] = LargestError( curve, i + 1, firstKey, keyCount );
	return profile;
}

/*
Both ends of a curve are samples and have no error.
*/
ErrorProfile MeasureErrors( const Curve &curve, int maxIntervalCount )
{
	return MeasureErrors( curve, maxIntervalCount, 1, curve.keys.size() - 2 );
}

void KeepLargerErrors( ErrorProfile &profile, const ErrorProfile &other )
{
	for ( size_t i = 0; i < profile.size(); ++i )
		profile[i] = other[i] > profile[i] ? other[i] : profile[i];
}

int ChooseIntervalCount( const ErrorProfile &errors, int maxIntervalCount )
{
	float bestError = FLT_MAX;
	int bestCount = 1;
	for ( int i = 0; i < maxIntervalCount; ++i )
	{
		if ( errors[i] >= bestError )
			continue;
		bestCount = i + 1;
		bestError = static_cast< float >( static_cast< double >( errors[i] ) - REQUIRED_GAIN );
		if ( bestError <= 0.0f )
			break;
	}
	return bestCount;
}

}
