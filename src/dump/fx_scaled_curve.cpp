/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_scaled_curve.h"

namespace fx_curve
{

int CountCommonEnds( const Curve &curve )
{
	const auto isCommon = []( const Key &key ) { return key.value[0] == 0.0f || std::fabs( key.value[0] ) == 0.5f; };
	return isCommon( curve.keys.front() ) + isCommon( curve.keys.back() );
}

std::vector< ValueRange > CalculateSpeeds( const Curve &curve, float scale, int intervalCount )
{
	const float factor = VelocityRule( intervalCount ).Apply( scale );
	std::vector< ValueRange > speeds;
	for ( int i = 0; i <= intervalCount; ++i )
	{
		const float speed = Sample( curve, factor, SampleTime( i, intervalCount ) );
		speeds.push_back( { speed, speed } );
	}
	return speeds;
}

/*
1 / factor for every common scale.
*/
static const std::vector< double > &InverseFactors( int intervalCount )
{
	static const std::vector< std::vector< double > > all = []
	{
		std::vector< std::vector< double > > lists( MAX_INTERVALS + 1 );
		for ( int count = 1; count <= MAX_INTERVALS; ++count )
		{
			for ( const float scale : CommonScales() )
				lists[count].push_back( 1.0 / VelocityRule( count ).Apply( scale ) );
		}
		return lists;
	}();
	return all[intervalCount];
}

/*
Only the pixel next to the middle of the values can lie between their ends when there is one at all. The pixel at the same place from
the other end of the window belongs to the negative scale.
*/
PossibleScales::PossibleScales( int intervalCount, const std::vector< Interval > &speeds )
	: m_signs( CommonScales().size(), POSITIVE | NEGATIVE )
{
	const std::vector< float > &pixels = EditorWindow::Velocity().values.All();
	const std::vector< double > &inverseFactors = InverseFactors( intervalCount );
	bool isPossible = false;
	for ( size_t i = 0; i < m_signs.size(); ++i )
	{
		const double inverse = inverseFactors[i];
		for ( size_t key = 0; key < speeds.size() && m_signs[i] != 0; ++key )
		{
			const double low = speeds[key].low * inverse, high = speeds[key].high * inverse;
			const double place = ( ( low + high ) * 0.5 + 0.5 ) * HEIGHT_OF_VELOCITIES + 0.5;
			const int pixel = place > 0.0 ? static_cast< int >( std::min( place, static_cast< double >( HEIGHT_OF_VELOCITIES ) ) ) : 0;
			const float value = pixels[pixel], mirroredValue = -pixels[HEIGHT_OF_VELOCITIES - pixel];
			m_signs[i] &= ( value >= low && value <= high ? POSITIVE : 0 ) | ( mirroredValue >= low && mirroredValue <= high ? NEGATIVE : 0 );
		}
		isPossible |= m_signs[i] != 0;
	}
	if ( !isPossible )
		m_signs.clear();
}

bool FitPixelCurve( const std::vector< ValueRange > &speeds, float scale, size_t maxKeys, CurveFit &fit )
{
	constexpr size_t MAX_LAYOUTS = 4;
	GraphSamples graph( VelocityRule( static_cast< int >( speeds.size() ) - 1 ), EditorWindow::Velocity() );
	graph.curve[0] = speeds;
	if ( scale < 0.0f )
	{
		for ( ValueRange &range : graph.curve[0] )
			range = { -range.high, -range.low };
	}
	if ( !ConvertSamples( graph, std::fabs( scale ), 0, fit.samples ) )
		return false;
	fit.samples.hasOnlyPixels = true;
	for ( RunLayout &layout : FindSimplestLayouts( IntervalsBeforeRounding( fit.samples ), 1, MAX_LAYOUTS ) )
	{
		if ( layout.KeyCount() > maxKeys )
			return false;
		if ( KeySearch( fit.samples, layout ).Solve( fit.curve ) )
		{
			fit.layout = std::move( layout );
			return true;
		}
	}
	return false;
}

Curve MirrorCurve( Curve curve )
{
	for ( Key &key : curve.keys )
		key.value[0] = 0.0f - key.value[0];
	return curve;
}

bool FitMirroredCurve( const std::vector< ValueRange > &speeds, float scale, size_t maxKeys, CurveFit &fit )
{
	if ( !FitPixelCurve( speeds, -scale, maxKeys, fit ) )
		return false;
	fit = { {}, {}, MirrorCurve( fit.curve ) };
	return true;
}

CurveFit MakeCurveFit( const Curve &curve, float scale, int intervalCount )
{
	CurveFit fit;
	if ( !FitPixelCurve( CalculateSpeeds( curve, scale, intervalCount ), scale, curve.keys.size(), fit ) )
	{
		fit.layout = {};
		fit.curve = curve;
	}
	return fit;
}

}
