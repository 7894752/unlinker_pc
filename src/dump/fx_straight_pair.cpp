/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_scaled_curve.h"
#include "dump/fx_straight_pair.h"

#include <numeric>

namespace fx_curve
{

namespace
{
	constexpr double DIGITS_ERROR = 1e-7;		// between a value and its mirrored one

	/*
	All values of the editor window and those that people typed. Between two pixels there is at most one typed value, so a search
	only has to look at three of them.
	*/
	class ValueTable
	{
	public:
		ValueTable();

		int Count() const { return static_cast< int >( m_values.size() ); }
		int Middle() const { return Count() / 2; }
		double operator[]( int place ) const { return m_values[place]; }

		int Mirrored( int place ) const { return Count() - 1 - place; }
		bool IsSymmetric( int place ) const { return m_values[Mirrored( place )] == -m_values[place]; }

		// the place of the value next to a number; -1 when the difference is larger than the error
		int Find( double number, double error ) const;

		const std::vector< int > &TypedPlaces() const { return m_typedPlaces; }

	private:
		std::vector< double > m_values;
		std::vector< int > m_pixelPlaces;
		std::vector< int > m_typedPlaces;
	};

	ValueTable::ValueTable()
	{
		for ( const float value : EditorWindow::TypedVelocity().values.All() )
		{
			( EditorWindow::Velocity().values.Contains( value ) ? m_pixelPlaces : m_typedPlaces ).push_back( Count() );
			m_values.push_back( value );
		}
	}

	int ValueTable::Find( double number, double error ) const
	{
		const double pixel = ( number + 0.5 ) * HEIGHT_OF_VELOCITIES;
		const int below = pixel > 0.0 ? static_cast< int >( std::min( pixel, HEIGHT_OF_VELOCITIES - 1.0 ) ) : 0;
		int nearest = -1;
		for ( int place = m_pixelPlaces[below]; place <= m_pixelPlaces[below + 1]; ++place )
		{
			const double distance = std::fabs( m_values[place] - number );
			if ( distance <= error )
			{
				nearest = place;
				error = distance;
			}
		}
		return nearest;
	}

	const ValueTable &Values()
	{
		static const ValueTable values;
		return values;
	}
}

const std::vector< float > &TypedVelocities()
{
	static const std::vector< float > typed = []
	{
		std::vector< float > values;
		for ( const int place : Values().TypedPlaces() )
			values.push_back( static_cast< float >( Values()[place] ) );
		return values;
	}();
	return typed;
}

const std::vector< ScalePair > &CommonScalePairs()
{
	constexpr int MAX_DIGITS = 3;			// in both scales together
	constexpr double SMALLEST_UNIT = 100.0;	// all common scales are multiples of 1 / 100
	static const std::vector< ScalePair > pairs = []
	{
		std::vector< ScalePair > list[MAX_DIGITS + 1];
		const std::vector< float > &scales = CommonScales();
		const int count = static_cast< int >( scales.size() );
		for ( int first = 0; first < count; ++first )
		{
			for ( int second = 0; second < count; ++second )
			{
				const int digits = SignificantDigits( scales[first] ) + SignificantDigits( scales[second] );
				if ( digits <= MAX_DIGITS )
					list[digits].push_back( { { first, second }, std::gcd( std::lround( scales[first] * SMALLEST_UNIT ), std::lround( scales[second] * SMALLEST_UNIT ) ) / SMALLEST_UNIT } );
			}
		}
		std::vector< ScalePair > sorted;
		for ( const std::vector< ScalePair > &part : list )
			sorted.insert( sorted.end(), part.begin(), part.end() );
		return sorted;
	}();
	return pairs;
}

StraightPairSearch::StraightPairSearch( const SpeedSum &speeds, const SumBends &bends )
	: m_speeds( speeds )
	, m_bends( bends )
	, m_start( { bends.startSpeed, {} } )
	, m_end( { bends.endSpeed, {} } )
{
	for ( End *end : { &m_start, &m_end } )
	{
		for ( const float scale : CommonScales() )
			end->valuesAlone.push_back( Values().Find( end->speed / scale, bends.tolerance / scale + DIGITS_ERROR ) );
	}
}

/*
The value with which one graph alone has a speed.
*/
int StraightPairSearch::FindValue( double speed, double speedError, int graph ) const
{
	return Values().Find( speed / Scale( graph ), speedError / Scale( graph ) + DIGITS_ERROR );
}

/*
The values of both graphs that give the speed together, when one of them is a common value.
*/
void StraightPairSearch::ListCommonValues( const End &end, std::vector< ValuePair > &pairs ) const
{
	pairs.clear();
	for ( const int graph : { 0, 1 } )
	{
		const auto add = [&]( int common, int otherValue )
		{
			ValuePair pair;
			pair[graph] = common;
			pair[1 - graph] = otherValue;
			if ( otherValue != NO_VALUE && std::find( pairs.begin(), pairs.end(), pair ) == pairs.end() )
				pairs.push_back( pair );
		};
		add( Values().Middle(), end.valuesAlone[m_places[1 - graph]] );
		for ( const int border : { 0, Values().Count() - 1 } )
			add( border, FindValue( end.speed - Values()[border] * Scale( graph ), m_bends.tolerance, 1 - graph ) );
	}
}

/*
The value of a pixel is a multiple of 1 / 418, so the speeds of two graphs on pixels add up to a multiple of the divisor of both scales.
*/
bool StraightPairSearch::CanHaveValues( const End &end, double divisor ) const
{
	constexpr double DIGITS_ERROR_OF_PIXEL = 7e-7;
	const double scales = Scale( 0 ) + Scale( 1 );
	const double multiple = ( end.speed + 0.5 * scales ) * HEIGHT_OF_VELOCITIES / divisor;
	const double error = ( m_bends.tolerance + DIGITS_ERROR_OF_PIXEL * scales ) * HEIGHT_OF_VELOCITIES / divisor;
	if ( std::fabs( multiple - std::nearbyint( multiple ) ) <= error )
		return true;
	return std::any_of( Values().TypedPlaces().begin(), Values().TypedPlaces().end(), [&]( int typed )
	{
		return FindValue( end.speed - Values()[typed] * Scale( 0 ), m_bends.tolerance, 1 ) != NO_VALUE || FindValue( end.speed - Values()[typed] * Scale( 1 ), m_bends.tolerance, 0 ) != NO_VALUE;
	} );
}

/*
All values that give the speed together: when that of graph 0 rises, that of graph 1 falls.
*/
void StraightPairSearch::ListAllValues( const End &end, std::vector< ValuePair > &pairs ) const
{
	const ValueTable &values = Values();
	const double secondSpeed = end.speed / Scale( 1 ), ratio = Scale( 0 ) / Scale( 1 );
	const double error = m_bends.tolerance / Scale( 1 ) + DIGITS_ERROR * ( 1.0 + ratio );
	pairs.clear();
	int second = values.Count() - 1;
	for ( int first = 0; first < values.Count(); ++first )
	{
		const double value = secondSpeed - values[first] * ratio;
		while ( second > 0 && values[second] > value + error )
			--second;
		if ( std::fabs( values[second] - value ) <= error )
			pairs.push_back( { first, second } );
	}
}

/*
One graph has all bends.
*/
void StraightPairSearch::AddWithBends( const ValuePair &start, const ValuePair &end, int bentGraph )
{
	const int straightGraph = 1 - bentGraph;
	const double startValue = Values()[start[straightGraph]], rise = Values()[end[straightGraph]] - startValue;
	m_curves[straightGraph].assign( { { 0.0f, start[straightGraph] }, { 1.0f, end[straightGraph] } } );
	m_curves[bentGraph].assign( { { 0.0f, start[bentGraph] } } );
	for ( const Bend &bend : m_bends.bends )
	{
		const double straightSpeed = ( startValue + rise * bend.time ) * Scale( straightGraph );
		const int value = FindValue( bend.speed - straightSpeed, bend.speedError, bentGraph );
		if ( value == NO_VALUE )
			return;
		m_curves[bentGraph].push_back( { bend.time, value } );
	}
	m_curves[bentGraph].push_back( { 1.0f, end[bentGraph] } );
	AddWithSigns();
}

/*
A mirrored graph with a negative scale is only different when the editor writes one of its numbers with other digits.
*/
void StraightPairSearch::AddWithSigns()
{
	constexpr std::array< bool, 2 > MIRRORED_GRAPHS[] = { { false, false }, { false, true }, { true, false }, { true, true } };
	const auto isSymmetric = []( const ListedKey &key ) { return Values().IsSymmetric( key.value ); };
	const bool isSameGraph[] = { std::all_of( m_curves[0].begin(), m_curves[0].end(), isSymmetric ), std::all_of( m_curves[1].begin(), m_curves[1].end(), isSymmetric ) };
	for ( const std::array< bool, 2 > &isMirrored : MIRRORED_GRAPHS )
	{
		if ( ( isMirrored[0] && isSameGraph[0] ) || ( isMirrored[1] && isSameGraph[1] ) || !HasSamples( isMirrored ) )
			continue;
		CurvePair &pair = m_found.emplace_back();
		for ( const int graph : { 0, 1 } )
		{
			pair.scales[graph] = static_cast< float >( isMirrored[graph] ? -Scale( graph ) : Scale( graph ) );
			for ( const ListedKey &key : m_curves[graph] )
				pair.curves[graph].keys.push_back( { key.time, { static_cast< float >( Values()[isMirrored[graph] ? Values().Mirrored( key.value ) : key.value] ) } } );
		}
	}
}

bool StraightPairSearch::HasSamples( const std::array< bool, 2 > &isMirrored ) const
{
	const ScaleRule rule = VelocityRule( m_speeds.IntervalCount() );
	const float factors[] = { rule.Apply( static_cast< float >( isMirrored[0] ? -Scale( 0 ) : Scale( 0 ) ) ), rule.Apply( static_cast< float >( isMirrored[1] ? -Scale( 1 ) : Scale( 1 ) ) ) };
	std::array< size_t, 2 > next = { 1, 1 };
	for ( int i = 0; i <= m_speeds.IntervalCount(); ++i )
	{
		const float time = SampleTime( i, m_speeds.IntervalCount() );
		float samples[2];
		for ( const int graph : { 0, 1 } )
		{
			const std::vector< ListedKey > &keys = m_curves[graph];
			while ( next[graph] + 1 < keys.size() && keys[next[graph]].time < time )
				++next[graph];
			const auto keyAt = [&]( size_t index )
			{
				const int value = isMirrored[graph] ? Values().Mirrored( keys[index].value ) : keys[index].value;
				return Key{ keys[index].time, { static_cast< float >( Values()[value] ) } };
			};
			float value;
			Interpolate( keyAt( next[graph] - 1 ), keyAt( next[graph] ), 1, time, &value );
			samples[graph] = static_cast< float >( static_cast< double >( value ) * factors[graph] );
		}
		if ( !m_speeds.IsSumOf( i, samples[0], samples[1] ) )
			return false;
	}
	return true;
}

/*
At the start or at the end there must be a common value; the curves with the most ones come first.
*/
std::vector< CurvePair > StraightPairSearch::Find( const ScalePair &scales )
{
	m_places = scales.places;
	m_scales = { CommonScales()[m_places[0]], CommonScales()[m_places[1]] };
	ListCommonValues( m_start, m_commonStarts );
	ListCommonValues( m_end, m_commonEnds );
	m_found.clear();
	const auto addCurves = [&]( const ValuePair &start, const ValuePair &end )
	{
		AddWithBends( start, end, 0 );
		if ( !m_bends.bends.empty() )
			AddWithBends( start, end, 1 );
	};
	if ( !m_commonStarts.empty() && CanHaveValues( m_end, scales.divisor ) )
	{
		ListAllValues( m_end, m_allValues );
		for ( const ValuePair &end : m_allValues )
		{
			for ( const ValuePair &start : m_commonStarts )
				addCurves( start, end );
		}
	}
	if ( !m_commonEnds.empty() && CanHaveValues( m_start, scales.divisor ) )
	{
		ListAllValues( m_start, m_allValues );
		for ( const ValuePair &start : m_allValues )
		{
			const bool isKnown = std::find( m_commonStarts.begin(), m_commonStarts.end(), start ) != m_commonStarts.end();
			for ( size_t i = 0; !isKnown && i < m_commonEnds.size(); ++i )
				addCurves( start, m_commonEnds[i] );
		}
	}
	const auto count = []( const CurvePair &pair ) { return CountCommonEnds( pair.curves[0] ) + CountCommonEnds( pair.curves[1] ); };
	std::stable_sort( m_found.begin(), m_found.end(), [&]( const CurvePair &a, const CurvePair &b ) { return count( a ) > count( b ); } );
	return m_found;
}

}
