/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_decimals.h"

#include <bit>
#include <charconv>
#include <cstdio>
#include <cstdlib>

namespace fx_curve
{

double HalfStep( float value )
{
	const float size = std::fabs( value );
	const float next = std::bit_cast< float >( std::bit_cast< unsigned int >( size ) + 1 );
	return ( static_cast< double >( next ) - size ) * 0.5;
}

Interval WidenByHalfSteps( const Interval &interval )
{
	return { interval.low - HalfStep( static_cast< float >( interval.low ) ), interval.high + HalfStep( static_cast< float >( interval.high ) ) };
}

int SignificantDigits( float value )
{
	if ( value == 0.0f )
		return 0;
	char text[32];
	const std::to_chars_result result = std::to_chars( text, text + sizeof( text ), value, std::chars_format::scientific );
	int digits = 0;
	for ( const char *ch = text; ch < result.ptr && *ch != 'e'; ++ch )
	{
		if ( *ch >= '0' && *ch <= '9' )
			++digits;
	}
	return digits;
}

float EditorNumber( double value )
{
	char text[32];
	std::snprintf( text, sizeof( text ), "%.*g", EDITOR_DIGITS, value );
	return static_cast< float >( std::atof( text ) );
}

float ShortestNumber( const Interval &interval )
{
	float shortest = static_cast< float >( interval.Middle() );
	VisitDecimals( interval, 1, FLOAT_DIGITS, [&]( float value, int ) { shortest = value; return false; } );
	return shortest;
}

/*
The powers from 0 to 22 are exact in double precision, so a quotient with them is rounded like the text of the number.
*/
double PowerOfTen( int exponent )
{
	static constexpr double POWERS[] = {
		1e-22, 1e-21, 1e-20, 1e-19, 1e-18, 1e-17, 1e-16, 1e-15, 1e-14, 1e-13, 1e-12, 1e-11, 1e-10, 1e-9, 1e-8, 1e-7, 1e-6, 1e-5, 1e-4, 1e-3, 1e-2, 1e-1,
		1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22
	};
	constexpr int LARGEST = 22;
	return std::abs( exponent ) <= LARGEST ? POWERS[exponent + LARGEST] : std::pow( 10.0, exponent );
}

int DecadeOf( double value )
{
	constexpr double DECADES_PER_OCTAVE = 0.30102999566398120;
	int exponent;
	std::frexp( value, &exponent );
	int decade = static_cast< int >( std::floor( exponent * DECADES_PER_OCTAVE ) );
	while ( value >= PowerOfTen( decade ) )
		++decade;
	while ( value < PowerOfTen( decade - 1 ) )
		--decade;
	return decade;
}

}
