/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_numbers.h"
#include "binary_util.h"
#include "text_format.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace map_dump
{

namespace
{
	constexpr int SIGNIFICANT_DIGITS = 6;
	// "%g" writes smaller numbers too, but no float is left there to tell them apart.
	constexpr double SMALLEST_MAGNITUDE = 1e-37;

	int64_t OrderedBits( float value )
	{
		const uint32_t bits = std::bit_cast< uint32_t >( value );
		const int64_t magnitude = bits & 0x7FFFFFFF;
		return ( bits & 0x80000000 ) ? -magnitude : magnitude + 1;
	}

	std::string PrintDecimal( double value, int digits = SIGNIFICANT_DIGITS )
	{
		char text[32];
		std::snprintf( text, sizeof( text ), "%.*g", digits, value );
		return text;
	}

	double RoundToDecimal( double value, int digits = SIGNIFICANT_DIGITS )
	{
		return dump_text::RoundToDigits( value, digits );
	}
}

std::vector< float > DecimalsNear( double value, double error, int maxSteps )
{
	std::vector< float > decimals;
	const auto add = [&]( double number )
	{
		const double decimal = RoundToDecimal( number );
		if ( std::fabs( decimal - value ) <= error )
			decimals.push_back( static_cast< float >( decimal ) );
	};

	if ( !std::isfinite( value ) || !std::isfinite( error ) )
		return decimals;
	const double magnitude = std::max( std::fabs( value ), SMALLEST_MAGNITUDE );
	const double lastDigit = std::pow( 10.0, std::floor( std::log10( magnitude ) ) - ( SIGNIFICANT_DIGITS - 1 ) );
	const double step = std::max( lastDigit, error / maxSteps );
	const double nearest = RoundToDecimal( value );
	add( nearest );
	for ( int i = 1; i <= maxSteps && ( i - 1 ) * step <= error; ++i )
	{
		add( nearest + i * step );
		add( nearest - i * step );
	}
	return decimals;
}

float NearestDecimal( double value )
{
	return static_cast< float >( RoundToDecimal( value ) );
}

float ShortestDecimal( double value, const std::function< bool( float ) > &isRight )
{
	for ( int digits = 1; digits < SIGNIFICANT_DIGITS; ++digits )
	{
		const float decimal = static_cast< float >( RoundToDecimal( value, digits ) );
		if ( isRight( decimal ) )
			return decimal;
	}
	return NearestDecimal( value );
}

int64_t FloatDistance( float a, float b )
{
	return std::llabs( OrderedBits( a ) - OrderedBits( b ) );
}

int64_t VectorDistance( const float a[3], const float b[3] )
{
	return FloatDistance( a[0], b[0] ) + FloatDistance( a[1], b[1] ) + FloatDistance( a[2], b[2] );
}

std::string FormatNumber( float value )
{
	const std::string text = PrintDecimal( value );
	if ( HasSameBits( std::strtof( text.c_str(), nullptr ), value ) )
		return text;
	return dump_text::FormatFloat( value );
}

std::string FormatVector( const float vector[3] )
{
	return FormatNumber( vector[0] ) + ' ' + FormatNumber( vector[1] ) + ' ' + FormatNumber( vector[2] );
}

bool IsVectorSet( const float vector[3] )
{
	return std::any_of( vector, vector + 3, []( float component ) { return !HasSameBits( component, 0.0f ); } );
}

bool IsFinite( const float *values, int count )
{
	return std::all_of( values, values + count, []( float value ) { return std::isfinite( value ); } );
}

}
