/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "menu_text.h"
#include "asset_fields.h"
#include "binary_util.h"
#include "menu_expression.h"
#include "menu_script.h"
#include "text_format.h"

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <ranges>
#include <vector>

namespace
{
	// What the linker makes of a text with digits and a point
	float ReadNumber( std::string_view text )
	{
		double value = 0.0;
		double divisor = 0.0;
		for ( const char c : text )
		{
			if ( c == '.' )
				divisor = 10.0;
			else if ( divisor == 0.0 )
				value = value * 10.0 + ( c - '0' );
			else
			{
				value += ( c - '0' ) / divisor;
				divisor *= 10.0;
			}
		}
		return static_cast< float >( value );
	}

	// For a number that is too small for nine decimals, for example the result of a calculation in the original file
	std::string ExactDivision( float value )
	{
		constexpr int MAX_SHIFT = 31;		// the largest power of two that the linker reads as a whole number

		int exponent;
		const double digits = std::ldexp( std::frexp( value, &exponent ), FLT_MANT_DIG );
		std::string text = "( " + std::to_string( static_cast< int >( digits ) );
		int shift;
		for ( int left = FLT_MANT_DIG - exponent; left > 0; left -= shift )
		{
			shift = std::min( left, MAX_SHIFT );
			text += " / " + std::to_string( 1u << shift );
		}
		return text + " )";
	}
}

std::string MenuNumber( float value )
{
	constexpr float TOO_LARGE_INTEGER = 4294967296.0f;		// a number without a point has to fit into 32 bits
	constexpr int MAX_DECIMALS = 9;							// the linker calculates the power of ten for the next one in 32 bits

	if ( !std::isfinite( value ) )
		return "0";
	const float size = std::fabs( value );
	for ( int decimals = size < TOO_LARGE_INTEGER ? 0 : 1; decimals <= MAX_DECIMALS; ++decimals )
	{
		const std::string text = dump_text::FormatDecimals( size, decimals );
		if ( ReadNumber( text ) == size )
			return std::signbit( value ) ? "-" + text : text;
	}
	return ExactDivision( value );
}

std::string MenuNumbers( std::span< const float > values )
{
	std::string text;
	for ( const float value : values )
		text.append( text.empty() ? "" : " " ).append( MenuNumber( value ) );
	return text;
}

std::string MenuString( std::string_view text )
{
	std::string quoted = "\"";
	for ( size_t i = 0; i < text.size(); ++i )
	{
		const char next = i + 1 < text.size() ? text[i + 1] : '\0';
		if ( text[i] == '\\' || text[i] == '"' )
			quoted.append( "\\" ).append( 1, text[i] );
		else if ( text[i] == '\n' )
			quoted += "\\n";
		else if ( text[i] == '\r' )
			quoted += "\\r";
		else if ( text[i] == '\t' )
			quoted += "\\t";
		else if ( text[i] == '/' && ( next == '/' || next == '*' ) )
			quoted += "\\x2f";		// the linker removes comments before it looks for strings
		else
			quoted += text[i];
	}
	return quoted + '"';
}

std::string InColumns( std::string_view first, size_t column, std::string_view second )
{
	constexpr size_t TAB_WIDTH = 4;

	const size_t missing = first.size() < column ? column - first.size() : 1;
	return std::string( first ).append( ( missing + TAB_WIDTH - 1 ) / TAB_WIDTH, '\t' ).append( second );
}

void MenuWriter::AddLine( std::string_view line )
{
	m_text.append( line.empty() ? 0 : m_depth, '\t' ).append( line ).append( "\n" );
}

void MenuWriter::Open( std::string_view keyword )
{
	if ( !keyword.empty() )
		AddLine( keyword );
	AddLine( "{" );
	++m_depth;
}

void MenuWriter::Close()
{
	--m_depth;
	AddLine( "}" );
}

void MenuWriter::Add( std::string_view keyword, std::string_view value )
{
	constexpr size_t VALUE_COLUMN = 16;

	AddLine( InColumns( keyword, VALUE_COLUMN, value ) );
}

void MenuWriter::AddFlag( std::string_view keyword, bool isSet )
{
	if ( isSet )
		AddLine( keyword );
}

void MenuWriter::AddString( std::string_view keyword, const char *text )
{
	if ( text )
		Add( keyword, MenuString( text ) );
}

void MenuWriter::AddMaterial( std::string_view keyword, const Material *material )
{
	if ( material )
		Add( keyword, MenuString( AssetName( material ) ) );
}

void MenuWriter::AddInteger( std::string_view keyword, int value, int startValue )
{
	if ( value != startValue )
		Add( keyword, std::to_string( value ) );
}

void MenuWriter::AddNumber( std::string_view keyword, float value, float startValue )
{
	if ( !HasSameBits( value, startValue ) )
		Add( keyword, MenuNumber( value ) );
}

void MenuWriter::AddConstant( std::string_view keyword, const MenuConstants &names, int value )
{
	if ( value != 0 )
		Add( keyword, names.NameOf( value ) );
}

void MenuWriter::AddColor( std::string_view keyword, const vec4_t &color )
{
	if ( !std::ranges::all_of( color, []( float value ) { return HasSameBits( value, 0.0f ); } ) )
		Add( keyword, MenuNumbers( color ) );
}

void MenuWriter::AddRect( const rectDef_s &rect )
{
	std::string text = MenuNumbers( std::array{ rect.x, rect.y, rect.w, rect.h } );
	if ( rect.horzAlign != 0 || rect.vertAlign != 0 )
		text += " " + HORIZONTAL_ALIGNMENTS.NameOf( rect.horzAlign ) + " " + VERTICAL_ALIGNMENTS.NameOf( rect.vertAlign );
	Add( "rect", text );
}

void MenuWriter::AddScript( std::string_view keyword, const char *script )
{
	if ( !script )
		return;
	const std::vector< std::string > statements = MenuScriptStatements( script );
	if ( statements.size() <= 1 )
	{
		Add( keyword, statements.empty() ? "{ }" : "{ " + statements.front() + " }" );
		return;
	}
	Open( keyword );
	for ( const std::string &statement : statements )
		AddLine( statement );
	Close();
}

void MenuWriter::AddKeys( const ItemKeyHandler *first )
{
	constexpr size_t MAX_KEYS = 1024;		// in a damaged fastfile the list can be a circle

	std::vector< const ItemKeyHandler * > handlers;
	for ( const ItemKeyHandler *handler = first; handler && handlers.size() < MAX_KEYS; handler = handler->next )
		handlers.push_back( handler );

	// the linker puts each new key in front of the others
	for ( const ItemKeyHandler *handler : handlers | std::views::reverse )
	{
		const bool isCharacter = handler->key > ' ' && handler->key <= '~';
		const std::string keyword = isCharacter
			? "execKey " + MenuString( std::string( 1, static_cast< char >( handler->key ) ) )
			: "execKeyInt " + KEYS.NameOf( handler->key );
		AddScript( keyword, handler->action ? handler->action : "" );
	}
}

void MenuWriter::AddExpression( std::string_view keyword, std::string_view target, const statement_s &expression )
{
	const std::string text = MenuExpression( expression );
	if ( !text.empty() )
		Add( keyword, std::string( target ) + ( text.front() == '(' ? "" : " " ) + text + ";" );
}
