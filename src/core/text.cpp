/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "text.h"

#include <algorithm>
#include <windows.h>

namespace
{
	char LowerChar( char c )
	{
		return ( c >= 'A' && c <= 'Z' ) ? static_cast< char >( c + 'a' - 'A' ) : c;
	}

	// reads the next word, quoted text or brace; false at the end of the text
	bool NextToken( std::string_view text, size_t &pos, std::string &token )
	{
		token.clear();
		for ( ;; )
		{
			while ( pos < text.size() && static_cast< unsigned char >( text[pos] ) <= ' ' )
				++pos;
			if ( text.substr( pos, 2 ) != "//" )
				break;
			pos = std::min( text.find( '\n', pos ), text.size() );
		}
		if ( pos >= text.size() )
			return false;

		size_t end;
		if ( text[pos] == '"' )
		{
			end = std::min( text.find( '"', pos + 1 ), text.size() );
			token = text.substr( pos + 1, end - pos - 1 );
			pos = std::min( end + 1, text.size() );
			return true;
		}
		if ( text[pos] == '{' || text[pos] == '}' )
		{
			token = text[pos++];
			return true;
		}
		end = pos;
		while ( end < text.size() && static_cast< unsigned char >( text[end] ) > ' ' && text[end] != '"' && text[end] != '{' && text[end] != '}' )
			++end;
		token = text.substr( pos, end - pos );
		pos = end;
		return true;
	}
}

std::string NarrowText( std::wstring_view text, char other )
{
	const bool isUtf8 = GetACP() == CP_UTF8;	// has all characters, and Windows wants no options for it
	const DWORD flags = isUtf8 ? 0 : WC_NO_BEST_FIT_CHARS;
	const char *const replacement = isUtf8 ? nullptr : &other;
	const int length = static_cast< int >( text.size() );
	std::string narrow( WideCharToMultiByte( CP_ACP, flags, text.data(), length, nullptr, 0, replacement, nullptr ), '\0' );
	WideCharToMultiByte( CP_ACP, flags, text.data(), length, narrow.data(), static_cast< int >( narrow.size() ), replacement, nullptr );
	return narrow;
}

std::wstring WideText( std::string_view text )
{
	const int length = static_cast< int >( text.size() );
	std::wstring wide( MultiByteToWideChar( CP_ACP, 0, text.data(), length, nullptr, 0 ), L'\0' );
	MultiByteToWideChar( CP_ACP, 0, text.data(), length, wide.data(), static_cast< int >( wide.size() ) );
	return wide;
}

std::string ToLower( std::string_view text )
{
	std::string out( text );
	std::transform( out.begin(), out.end(), out.begin(), LowerChar );
	return out;
}

bool EqualsNoCase( std::string_view a, std::string_view b )
{
	return a.size() == b.size() && StartsWithNoCase( a, b );
}

bool StartsWithNoCase( std::string_view text, std::string_view prefix )
{
	return text.size() >= prefix.size()
		&& std::equal( prefix.begin(), prefix.end(), text.begin(), []( char a, char b ) { return LowerChar( a ) == LowerChar( b ); } );
}

bool EndsWithNoCase( std::string_view text, std::string_view suffix )
{
	return text.size() >= suffix.size() && StartsWithNoCase( text.substr( text.size() - suffix.size() ), suffix );
}

std::string AssetKey( std::string_view name )
{
	std::string key = ToLower( name );
	std::replace( key.begin(), key.end(), '\\', '/' );
	return key;
}

std::string InfoValue( std::string_view info, std::string_view key )
{
	size_t pos = info.starts_with( '\\' ) ? 1 : 0;
	while ( pos < info.size() )
	{
		const size_t keyEnd = info.find( '\\', pos );
		if ( keyEnd == std::string_view::npos )
			break;
		const size_t valueEnd = std::min( info.find( '\\', keyEnd + 1 ), info.size() );
		if ( EqualsNoCase( info.substr( pos, keyEnd - pos ), key ) )
			return std::string( info.substr( keyEnd + 1, valueEnd - keyEnd - 1 ) );
		pos = valueEnd + 1;
	}
	return {};
}

std::string_view MapEntity::Value( std::string_view key ) const
{
	for ( const auto &[name, value] : pairs )
	{
		if ( EqualsNoCase( name, key ) )
			return value;
	}
	return {};
}

std::vector< MapEntity > ParseMapEntities( std::string_view text )
{
	std::vector< MapEntity > entities;
	std::string token;
	size_t pos = 0;
	while ( NextToken( text, pos, token ) )
	{
		if ( token != "{" )
			continue;
		MapEntity &entity = entities.emplace_back();
		std::string value;
		while ( NextToken( text, pos, token ) && token != "}" && NextToken( text, pos, value ) )
			entity.pairs.emplace_back( token, value );
	}
	return entities;
}
