/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef ASSET_FIELDS_H
#define ASSET_FIELDS_H

#include "engine.h"
#include "binary_util.h"
#include "core/dump.h"
#include "core/text.h"

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <span>
#include <string>
#include <string_view>

/*
Access to the fields of an asset. A fastfile is input from outside: a pointer can be missing and a count can be wrong.
*/

inline std::string_view TextOrEmpty( const char *text )
{
	return text ? text : "";
}

// The text in an array of characters, which may fill it completely
template< size_t SIZE >
std::string_view FixedText( const char ( &text )[SIZE] )
{
	return { text, static_cast< size_t >( std::find( text, text + SIZE, '\0' ) - text ) };
}

// The name of an asset without the comma that marks the assets of other fastfiles. Empty when there is no asset
template< typename Asset >
std::string_view AssetName( const Asset *asset )
{
	return asset ? WithoutStubMark( asset->name ) : "";
}

inline std::string_view AssetName( const Material *material )
{
	return material ? WithoutStubMark( material->info.name ) : "";
}

inline std::string_view AssetName( const snd_alias_list_t *sound )
{
	return sound ? WithoutStubMark( sound->aliasName ) : "";
}

inline std::string_view AssetName( const menuDef_t *menu )
{
	return menu ? WithoutStubMark( menu->window.name ) : "";
}

// True for the stand-in of an asset that is in another fastfile. Only its name is there, everything else is zero
template< typename Asset >
bool IsStandIn( const Asset *asset )
{
	return asset && TextOrEmpty( asset->name ).starts_with( ',' );
}

inline bool IsStandIn( const menuDef_t *menu )
{
	return menu && TextOrEmpty( menu->window.name ).starts_with( ',' );
}

// An array and its count as they stand in the fastfile. Empty when one of the two is missing
template< typename Element, typename Count >
std::span< const Element > Elements( const Element *array, Count count )
{
	if ( !array || count <= 0 )
		return {};
	return { array, static_cast< size_t >( count ) };
}

// The text of a raw file that the fastfile contains. Empty when it has none
inline std::string_view RawFileText( const DumpContext &context, std::string_view name )
{
	const auto *file = static_cast< const RawFile * >( context.FindAsset( ASSET_TYPE_RAWFILE, name ) );
	if ( !file )
		return {};
	const std::span< const char > text = Elements( file->buffer, file->len );
	return { text.data(), text.size() };
}

// The name that belongs to a number in the fastfile. Empty when there is none
inline std::string EnumName( std::initializer_list< const char * > names, int number )
{
	return number >= 0 && number < std::ssize( names ) ? names.begin()[number] : "";
}

// The used part of an array with a fixed size
template< typename Element, size_t SIZE >
std::span< const Element > UsedElements( const Element ( &array )[SIZE], int count )
{
	return { array, static_cast< size_t >( std::clamp( count, 0, static_cast< int >( SIZE ) ) ) };
}

#endif
