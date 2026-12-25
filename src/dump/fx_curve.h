/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_CURVE_H
#define DUMP_FX_CURVE_H

#include <array>
#include <vector>

/*
The curves of the effects editor and the arithmetic with which the linker turns them into the samples of a fastfile. The linker
calculates in double precision and rounds to float at every assignment; the functions here round at the same places, so their
results are the stored numbers bit for bit.
*/
namespace fx_curve
{

constexpr int MAX_DIMENSIONS = 3;

struct Key
{
	float time;
	float value[MAX_DIMENSIONS];		// only the first one for curves with one dimension

	bool operator==( const Key & ) const = default;
};

/*
Keys with rising times, the first at 0 and the last at 1.
*/
struct Curve
{
	int dimensions = 1;
	std::vector< Key > keys;

	bool operator==( const Curve & ) const = default;
};

// how many numbers there are to edit; a constant curve only needs one key
size_t NumberCount( const Curve &curve );

/*
One graph of the editor. The second curve is the other end of a random range.
*/
struct Graph
{
	float scale = 0.0f;
	Curve curve[2];
};

/*
Fills the curves that have no keys because nothing uses them: the first one with a line from one value to another, the second
one like the first.
*/
void CompleteGraph( Graph &graph, int dimensions, float first, float last );

/*
How the linker turns the scale of a graph into the factor of its samples.
*/
struct ScaleRule
{
	double factor = 1.0;
	double divisor = 1.0;

	float Apply( float scale ) const { return static_cast< float >( scale * factor / divisor ); }
};

constexpr ScaleRule SIZE_RULE = { 0.5 };			// the fastfile has half of the width and of the height
ScaleRule RotationRule( int intervalCount );		// degrees per second become radians per millisecond and interval
ScaleRule VelocityRule( int intervalCount );		// units per second become units per millisecond and interval

inline float SampleTime( int index, int intervalCount )
{
	return static_cast< float >( static_cast< double >( index ) / intervalCount );
}

// value on the line between two keys
void Interpolate( const Key &from, const Key &to, int dimensions, float time, float *result );

// value of the curve; a time that is exactly the time of a key belongs to the line before that key
void Evaluate( const Curve &curve, float time, float *result );

// stored sample of a curve with one dimension
float Sample( const Curve &curve, float factor, float time );

/*
The linker takes as few samples as possible: it compares the keys of a curve with the lines between its samples and stops when
more intervals no longer make the largest difference clearly smaller. Entry n - 1 of a profile is that difference for n
intervals.
*/
constexpr int MAX_INTERVALS = 80;
constexpr float REQUIRED_GAIN = 0.02f;

using ErrorProfile = std::array< float, MAX_INTERVALS >;

float LargestError( const Curve &curve, int intervalCount, size_t firstKey, size_t keyCount );
ErrorProfile MeasureErrors( const Curve &curve, int maxIntervalCount, size_t firstKey, size_t keyCount );
ErrorProfile MeasureErrors( const Curve &curve, int maxIntervalCount );
void KeepLargerErrors( ErrorProfile &profile, const ErrorProfile &other );
int ChooseIntervalCount( const ErrorProfile &errors, int maxIntervalCount );

}

#endif
