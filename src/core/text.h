/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef TEXT_H
#define TEXT_H

#include <algorithm>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

std::string ToLower( std::string_view text );
bool EqualsNoCase( std::string_view a, std::string_view b );
bool StartsWithNoCase( std::string_view text, std::string_view prefix );
bool EndsWithNoCase( std::string_view text, std::string_view suffix );

// the form in which the linker compares asset names: lower case, forward slashes
std::string AssetKey( std::string_view name );

// empty when there is no text
inline std::string_view View( const char *text )
{
	return text ? std::string_view( text ) : std::string_view();
}

// the name of an asset without the ',' that marks one of another fastfile
inline std::string_view WithoutStubMark( std::string_view name )
{
	return name.starts_with( ',' ) ? name.substr( 1 ) : name;
}

// the same, empty when there is no name
inline std::string_view WithoutStubMark( const char *name )
{
	return name ? WithoutStubMark( std::string_view( name ) ) : std::string_view();
}

/*
Fastfiles and linker_pc have all texts in the code page of the computer. Only the folders of the user can have names with other characters.
Neither function fails: a character that does not exist on the other side becomes `other` or a question mark.
*/
std::string NarrowText( std::wstring_view text, char other = '?' );
std::wstring WideText( std::string_view text );

// value of a key in a "\key\value\key\value" string, empty when the key is missing
std::string InfoValue( std::string_view info, std::string_view key );

// calls handleLine for every line of the text, without the space around it
template< typename Handler >
void ForEachLine( std::string_view text, Handler handleLine )
{
	for ( size_t pos = 0; pos < text.size(); )
	{
		const size_t end = std::min( text.find( '\n', pos ), text.size() );
		std::string_view line = text.substr( pos, end - pos );
		while ( !line.empty() && static_cast< unsigned char >( line.front() ) <= ' ' )
			line.remove_prefix( 1 );
		while ( !line.empty() && static_cast< unsigned char >( line.back() ) <= ' ' )
			line.remove_suffix( 1 );
		handleLine( line );
		pos = end + 1;
	}
}

struct MapEntity
{
	std::vector< std::pair< std::string, std::string > > pairs;

	// value of the first pair with this key, empty when the key is missing
	std::string_view Value( std::string_view key ) const;
};

// splits the entity text of a map: { "key" "value" ... } { ... }
std::vector< MapEntity > ParseMapEntities( std::string_view text );

#endif
