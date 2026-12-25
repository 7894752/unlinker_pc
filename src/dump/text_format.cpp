/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "text_format.h"
#include "binary_util.h"

#include <charconv>
#include <cmath>
#include <cstdlib>

namespace dump_text
{

namespace
{
	constexpr int MAX_FLOAT_DIGITS = 9;		// enough for every float

	void SetIfWanted( bool *result, bool value )
	{
		if ( result )
			*result = value;
	}
}

std::string FormatFloat( float value )
{
	constexpr float MIN_WITHOUT_EXPONENT = 1e-5f;
	constexpr float MAX_WITHOUT_EXPONENT = 1e9f;

	if ( !std::isfinite( value ) )
		return "0";
	const float size = std::fabs( value );
	const bool needsExponent = value != 0.0f && ( size < MIN_WITHOUT_EXPONENT || size >= MAX_WITHOUT_EXPONENT );
	char text[64];
	return { text, std::to_chars( text, std::end( text ), value, needsExponent ? std::chars_format::scientific : std::chars_format::fixed ).ptr };
}

std::string FormatDecimals( double value, int decimals )
{
	char text[64];
	return { text, std::to_chars( text, std::end( text ), value, std::chars_format::fixed, decimals ).ptr };
}

double RoundToDigits( double value, int digits )
{
	const double size = std::fabs( value );
	if ( !( size > 1e-200 && size < 1e200 ) )
		return value;	// also for 0 and something that is not a number
	const int decimals = digits - 1 - static_cast< int >( std::floor( std::log10( size ) ) );
	const double power = std::pow( 10.0, std::abs( decimals ) );
	return decimals < 0 ? std::round( value / power ) * power : std::round( value * power ) / power;
}

std::optional< float > ShortestNumber( double start, int maxDigits, const std::function< bool( float ) > &isRight )
{
	const double firstDigit = start == 0.0 ? 1.0 : std::pow( 10.0, std::floor( std::log10( std::fabs( start ) ) ) );
	double lastDigit = firstDigit;
	for ( int digits = 1; digits <= maxDigits; ++digits, lastDigit /= 10.0 )
	{
		for ( const double number : { start, start + lastDigit, start - lastDigit } )
		{
			const float rounded = static_cast< float >( RoundToDigits( number, digits ) );
			if ( isRight( rounded ) )
				return rounded;
		}
	}
	return {};
}

std::string FormatScaledFloat( float stored, float start, const std::function< float( float ) > &calculate, bool *isExact )
{
	const std::optional< float > number = ShortestNumber( start, MAX_FLOAT_DIGITS, [&]( float value ) { return HasSameBits( calculate( value ), stored ); } );
	SetIfWanted( isExact, number.has_value() );
	return FormatFloat( number.value_or( start ) );
}

std::string FormatMilliseconds( int milliseconds, bool isFloatBeforeScale, bool *isExact )
{
	constexpr int MAX_DECIMALS = 9;
	const auto isRight = [&]( const std::string &text )
	{
		const double seconds = std::strtod( text.c_str(), nullptr );
		return static_cast< long long >( ( isFloatBeforeScale ? static_cast< float >( seconds ) : seconds ) * 1000.0 ) == milliseconds;
	};

	const double seconds = milliseconds / 1000.0;
	double lastDigit = std::copysign( 1.0, seconds );
	for ( int decimals = 0; decimals <= MAX_DECIMALS; ++decimals, lastDigit /= 10.0 )
	{
		for ( const double number : { seconds, seconds + lastDigit } )
		{
			const std::string text = FormatDecimals( number, decimals );
			if ( isRight( text ) )
			{
				SetIfWanted( isExact, true );
				return text;
			}
		}
	}
	SetIfWanted( isExact, false );
	return FormatFloat( static_cast< float >( seconds ) );
}

std::string QuoteToken( std::string_view text )
{
	std::string quoted = "\"";
	for ( const char c : text )
	{
		if ( c == '"' || c == '\\' )
			quoted += '\\';
		quoted += c;
	}
	return quoted + '"';
}

std::string CsvCell( std::string_view text )
{
	if ( text.find_first_of( ",\"\r\n" ) == std::string_view::npos )
		return std::string( text );
	std::string quoted = "\"";
	for ( const char c : text )
		quoted.append( c == '"' ? 2 : 1, c );
	return quoted + '"';
}

void InfoStringWriter::AddText( std::string_view key, std::string_view value )
{
	m_text.append( "\\" ).append( key ).append( "\\" ).append( value );
}

}
