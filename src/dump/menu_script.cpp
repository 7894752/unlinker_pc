/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "menu_script.h"
#include "menu_text.h"

#include <algorithm>
#include <iterator>

namespace
{
	constexpr std::string_view DIGITS = "0123456789";
	constexpr std::string_view WORD_CHARACTERS = "0123456789_abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";

	bool IsNumber( std::string_view token )
	{
		return token.find_first_not_of( "0123456789." ) == std::string_view::npos && token.find_first_of( DIGITS ) != std::string_view::npos
			&& std::ranges::count( token, '.' ) <= 1;
	}

	// A name of the constants would become a number
	bool IsWord( std::string_view token )
	{
		return !token.empty() && token.find_first_not_of( WORD_CHARACTERS ) == std::string_view::npos && token.find_first_of( DIGITS ) != 0
			&& !IsMenuConstant( token );
	}

	bool IsPunctuation( std::string_view token )
	{
		constexpr std::string_view PUNCTUATION[] =
		{
			"*", "/", "%", "+", "-", "=", "&", "|", "^", "~", "!", ">", "<", ".", ",", ":", "?", "(", ")", "{", "[", "]", "\\",
			"&&", "||", "==", "!=", ">=", "<=", ">>", "<<", "++", "--", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "->", "::", ".*",
			"...", ">>=", "<<="
		};
		return std::ranges::find( PUNCTUATION, token ) != std::end( PUNCTUATION );
	}

	bool NeedsQuotes( std::string_view token )
	{
		return !IsNumber( token ) && !IsWord( token ) && !IsPunctuation( token );
	}

	// The place of the quote that ends the first token of the script. A quote inside of the token looks the same, but no other token follows it
	size_t FindClosingQuote( std::string_view script )
	{
		size_t end = script.find( "\" ", 1 );
		while ( end != std::string_view::npos )
		{
			const std::string_view rest = script.substr( end + 2 );
			if ( rest.empty() || rest.starts_with( '"' ) || rest.substr( 1 ).starts_with( ' ' ) )
				break;
			end = script.find( "\" ", end + 1 );
		}
		return end;
	}

	// The linker stores a token of one character as it is and every other one in quotes. A space follows each token
	std::vector< std::string_view > SplitScript( std::string_view script )
	{
		std::vector< std::string_view > tokens;
		bool isBehindString = false;
		while ( !script.empty() )
		{
			const size_t end = script.starts_with( '"' ) ? FindClosingQuote( script ) : std::string_view::npos;
			const bool isInQuotes = end != std::string_view::npos;
			const std::string_view token = isInQuotes ? script.substr( 1, end - 1 ) : script.substr( 0, 1 );
			const bool isString = isInQuotes && NeedsQuotes( token );
			if ( isString && isBehindString )
				// the linker joins two strings, so these are one with quotes in its text
				tokens.back() = std::string_view( tokens.back().data(), token.data() + token.size() );
			else
				tokens.push_back( token );
			isBehindString = isString;
			script.remove_prefix( std::min( isInQuotes ? end + 2 : 2, script.size() ) );
		}
		return tokens;
	}
}

std::vector< std::string > MenuScriptStatements( std::string_view script )
{
	std::vector< std::string > statements;
	std::string statement;
	bool isBehindValue = false;
	bool isBehindSign = false;		// behind a minus that has no value in front of it
	for ( const std::string_view token : SplitScript( script ) )
	{
		if ( token == ";" )
		{
			statements.push_back( statement + ";" );
			statement.clear();
			isBehindValue = isBehindSign = false;
			continue;
		}
		const bool isNumber = IsNumber( token );
		const bool needsSpace = !statement.empty() && token != "," && !( isBehindSign && isNumber );
		if ( needsSpace )
			statement += ' ';
		statement += NeedsQuotes( token ) ? MenuString( token ) : std::string( token );
		isBehindSign = token == "-" && !isBehindValue;
		isBehindValue = isNumber || token == ")";
	}
	if ( !statement.empty() )
		statements.push_back( statement );
	return statements;
}
