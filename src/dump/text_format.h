/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef TEXT_FORMAT_H
#define TEXT_FORMAT_H

#include "binary_util.h"
#include "core/text.h"

#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace dump_text
{

// The shortest text that gives exactly this number when it is read again, without an exponent unless the number is very large or small.
// Something that is not a number becomes 0.
std::string FormatFloat( float value );

// The number rounded to so many digits behind the point
std::string FormatDecimals( double value, int decimals );

// The nearest number that has so many significant digits
double RoundToDigits( double value, int digits );

// The number near `start` with the fewest digits that passes the test. Nothing when there is none with up to `maxDigits` digits.
std::optional< float > ShortestNumber( double start, int maxDigits, const std::function< bool( float ) > &isRight );

// For a field that the linker calculates from the number in the file: the shortest number for which it gets the stored value again. `start` is
// the stored value calculated backwards, which can differ from the number in the last digits.
std::string FormatScaledFloat( float stored, float start, const std::function< float( float ) > &calculate, bool *isExact = nullptr );

// The shortest number of seconds that the linker turns into exactly these milliseconds. It cuts off fractions: "0.7" becomes 699 when
// the seconds are a float before the multiplication, which is what most loaders do.
std::string FormatMilliseconds( int milliseconds, bool isFloatBeforeScale, bool *isExact = nullptr );

// A string in quotes for the text parser of the engine
std::string QuoteToken( std::string_view text );

// A cell of a .csv file, in quotes when the text has characters with a meaning in such a file
std::string CsvCell( std::string_view text );

/*
Builds a file of the form "MAGIC\key\value\key\value", which holds the settings of weapons, physics presets and others.
*/
class InfoStringWriter
{
public:
	explicit InfoStringWriter( std::string_view magic ) : m_text( magic ) {}

	void AddText( std::string_view key, std::string_view value );
	void AddInteger( std::string_view key, int value ) { AddText( key, std::to_string( value ) ); }
	void AddFlag( std::string_view key, bool value ) { AddText( key, value ? "1" : "0" ); }
	void AddFloat( std::string_view key, float value ) { AddText( key, FormatFloat( value ) ); }

	const std::string &Text() const { return m_text; }

private:
	std::string m_text;
};

}

#endif
