/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/binary_util.h"
#include "dump/fx_graph_samples.h"
#include "dump/fx_speed_sum.h"

#include <bit>

namespace fx_curve
{

SpeedSum::SpeedSum( const SpeedSamples &samples, bool isSecondCurve )
	: m_samples( samples )
	, m_isSecondCurve( isSecondCurve )
{
	constexpr double ROUNDING = 1.0 / ( 1 << 22 );
	const double unit = VelocityRule( samples.IntervalCount() ).Apply( 1.0f );
	for ( int i = 0; i <= samples.IntervalCount(); ++i )
	{
		const double base = samples.base[i], amplitude = samples.amplitude[i];
		m_speeds.push_back( ( isSecondCurve ? base + amplitude : base ) / unit );
		m_tolerance = std::max( m_tolerance, std::fabs( m_speeds.back() ) * ROUNDING );
	}
}

bool SpeedSum::IsSumOf( int sample, float first, float second ) const
{
	const float start = m_isSecondCurve ? static_cast< float >( static_cast< double >( first ) - m_samples.base[sample] ) : first;
	const float sum = static_cast< float >( static_cast< double >( start ) + second );
	return HasSameBits( sum, m_isSecondCurve ? m_samples.amplitude[sample] : m_samples.base[sample] );
}

/*
Half the distance to the next float for normal numbers.
*/
static double QuickHalfStep( float value )
{
	constexpr unsigned int EXPONENT = 0x7f800000;
	constexpr double HALF_STEP = 1.0 / ( 1 << 24 );
	return std::bit_cast< float >( std::bit_cast< unsigned int >( value ) & EXPONENT ) * HALF_STEP;
}

/*
Next to a large sample of the known graph the other one can have too few digits for the exact sum.
*/
bool SpeedSum::EstimateOtherSample( int sample, int knownGraph, float knownSample, double &value, double &error ) const
{
	constexpr double ROUNDING = 1.0 / ( 1 << 23 );
	constexpr double SMALLEST_ERROR = 1e-30;
	constexpr double SAFETY = 1.0001;
	const float stored = m_isSecondCurve ? m_samples.amplitude[sample] : m_samples.base[sample];
	const double base = m_samples.base[sample];
	value = stored - ( m_isSecondCurve && knownGraph == 0 ? static_cast< float >( knownSample - base ) : static_cast< double >( knownSample ) );
	error = QuickHalfStep( stored ) * SAFETY + SMALLEST_ERROR;
	const float difference = static_cast< float >( value );
	if ( std::fabs( difference - value ) > error )
		return false;
	if ( m_isSecondCurve && knownGraph == 1 )
	{
		value += base;
		error += QuickHalfStep( difference ) * SAFETY;
		if ( std::fabs( static_cast< float >( value ) - value ) > error )
			return false;
	}
	error += std::fabs( value ) * ROUNDING * SAFETY;
	return true;
}

/*
The other graph is first + known = base, or one of the two steps to the amplitude.
*/
bool SpeedSum::FindOtherSample( int sample, int knownGraph, float knownSample, ValueRange &range ) const
{
	const float base = m_samples.base[sample], amplitude = m_samples.amplitude[sample];
	if ( !m_isSecondCurve )
		return FindSecondEnds( -knownSample, { base, base }, range );
	if ( knownGraph == 0 )
		return FindSecondEnds( -static_cast< float >( static_cast< double >( knownSample ) - base ), { amplitude, amplitude }, range );
	ValueRange difference;
	return FindSecondEnds( -knownSample, { amplitude, amplitude }, difference ) && FindSecondEnds( base, difference, range );
}

}
