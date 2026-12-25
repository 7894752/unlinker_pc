/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_DECIMALS_H
#define DUMP_FX_DECIMALS_H

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace fx_curve
{

constexpr int EDITOR_DIGITS = 6;	// the effects editor writes its numbers with %g
constexpr int FLOAT_DIGITS = 9;		// enough digits for every float

struct Interval
{
	double low;
	double high;

	bool IsEmpty() const { return !( low <= high ); }
	double Middle() const { return ( low + high ) * 0.5; }
	double Length() const { return high - low; }
	Interval Part( double from, double to ) const { return { low + ( high - low ) * from, low + ( high - low ) * to }; }
};

inline Interval Intersect( const Interval &a, const Interval &b )
{
	return { std::max( a.low, b.low ), std::min( a.high, b.high ) };
}

// half the distance from a float to the next one
double HalfStep( float value );

// the interval with everything that becomes one of its ends when it is rounded to float
Interval WidenByHalfSteps( const Interval &interval );

// digits of the shortest decimal number that gives this float
int SignificantDigits( float value );

// the number that is left when the editor writes a value and the linker reads it
float EditorNumber( double value );

// the shortest number of an interval; its middle when no float lies inside
float ShortestNumber( const Interval &interval );

double PowerOfTen( int exponent );

// the smallest exponent with value < 10^exponent, for values above 0
int DecadeOf( double value );

/*
Calls visit( float value, int digits ) for the decimal numbers of an interval, those with few significant digits first, until
visit returns false. Zero is the simplest number of all: an interval that contains it has no others.
*/
template< typename Visitor >
void VisitDecimals( Interval interval, int minDigits, int maxDigits, Visitor visit )
{
	if ( interval.IsEmpty() )
		return;
	if ( interval.low <= 0.0 && interval.high >= 0.0 )
	{
		if ( minDigits <= 1 )
			visit( 0.0f, 0 );
		return;
	}

	const double sign = interval.high < 0.0 ? -1.0 : 1.0;
	if ( sign < 0.0 )
		interval = { -interval.high, -interval.low };

	// numbers from 10^(decade - 1) to 10^decade share the size of their last digit
	constexpr int MAX_DECADES = 12;
	const int highestDecade = DecadeOf( interval.high );
	const int lowestDecade = std::max( DecadeOf( interval.low ), highestDecade - MAX_DECADES );
	for ( int digits = minDigits; digits <= maxDigits; ++digits )
	{
		for ( int decade = highestDecade; decade >= lowestDecade; --decade )
		{
			const int exponent = decade - digits;
			const double unit = PowerOfTen( std::abs( exponent ) );
			const Interval part = Intersect( interval, { PowerOfTen( decade - 1 ), PowerOfTen( decade ) } );
			const double first = std::ceil( exponent >= 0 ? part.low / unit : part.low * unit );
			const double last = std::floor( exponent >= 0 ? part.high / unit : part.high * unit );
			for ( double number = first; number <= last; ++number )
			{
				const bool alreadyVisited = ( digits > minDigits && static_cast< unsigned int >( number ) % 10 == 0 ) ||
					( decade < highestDecade && number == PowerOfTen( digits ) );
				const double value = exponent >= 0 ? number * unit : number / unit;
				if ( alreadyVisited || value < interval.low || value > interval.high )
					continue;
				if ( !visit( static_cast< float >( sign * value ), digits ) )
					return;
			}
		}
	}
}

}

#endif
