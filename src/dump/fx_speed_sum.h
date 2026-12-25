/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_SPEED_SUM_H
#define DUMP_FX_SPEED_SUM_H

#include "dump/fx_curve_runs.h"

/*
Two velocity graphs can belong to the same space. The fastfile only has the sum of their speeds then.
*/
namespace fx_curve
{

/*
The speeds of one axis.
*/
struct SpeedSamples
{
	std::vector< float > base;
	std::vector< float > amplitude;

	int IntervalCount() const { return static_cast< int >( base.size() ) - 1; }
};

/*
The sum of the first curves or of the second curves of both graphs. The linker stores first + second as the base and
( first - base ) + second as the amplitude, each step rounded to float.
*/
class SpeedSum
{
public:
	SpeedSum( const SpeedSamples &samples, bool isSecondCurve );

	int IntervalCount() const { return static_cast< int >( m_speeds.size() ) - 1; }

	// the sum in units per second, with small rounding errors
	double At( int sample ) const { return m_speeds[sample]; }

	// the usual size of these errors
	double Tolerance() const { return m_tolerance; }

	// does the linker store this sum for the samples of both graphs?
	bool IsSumOf( int sample, float first, float second ) const;

	// A quick calculation of the sample of the other graph: its value without the rounding errors, and how far the numbers that
	// FindOtherSample finds can be away from it when they are rounded once more. False when there are none.
	bool EstimateOtherSample( int sample, int knownGraph, float knownSample, double &value, double &error ) const;

	// the samples of the other graph with which the linker stores this sum; false when there are none
	bool FindOtherSample( int sample, int knownGraph, float knownSample, ValueRange &range ) const;

private:
	const SpeedSamples m_samples;
	const bool m_isSecondCurve;
	std::vector< double > m_speeds;
	double m_tolerance = 0.0;
};

}

#endif
