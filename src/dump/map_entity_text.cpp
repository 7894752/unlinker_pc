/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_entity_text.h"
#include "map_numbers.h"

#include <algorithm>
#include <cstdio>

namespace map_dump
{

namespace
{
	// The format has no way to write a quotation mark or a line break inside of a string.
	void AppendQuoted( std::string &text, std::string_view value )
	{
		text += '"';
		for ( const char c : value )
		{
			if ( c != '"' && static_cast< unsigned char >( c ) >= ' ' )
				text += c;
		}
		text += '"';
	}

	// The positions behind the closing braces of the entities
	std::vector< size_t > EntityEnds( std::string_view text )
	{
		std::vector< size_t > ends;
		bool isQuoted = false;
		for ( size_t i = 0; i < text.size(); ++i )
		{
			if ( text[i] == '"' )
				isQuoted = !isQuoted;
			else if ( text[i] == '}' && !isQuoted )
				ends.push_back( i + 1 );
		}
		return ends;
}
}

void RemovedEntity::Add( std::string_view key, std::string_view value )
{
	pairs.emplace_back( key, value );
}

void RemovedEntity::AddVector( std::string_view key, const float value[3] )
{
	Add( key, FormatVector( value ) );
}

void RemovedEntity::AddIfSet( std::string_view key, std::string_view value )
{
	if ( !value.empty() )
		Add( key, value );
}

void RemovedEntity::AddVectorIfSet( std::string_view key, const float value[3] )
{
	if ( IsVectorSet( value ) )
		AddVector( key, value );
}

void RemovedEntity::AddFloatIfSet( std::string_view key, float value )
{
	if ( value != 0.0f )
		Add( key, FormatNumber( value ) );
}

void RemovedEntity::AddIntIfSet( std::string_view key, int value )
{
	if ( value )
		Add( key, std::to_string( value ) );
}

void RemovedEntity::AppendTo( std::string &text ) const
{
	text += "\n{\n";
	for ( const auto &[key, value] : pairs )
	{
		AppendQuoted( text, key );
		text += ' ';
		AppendQuoted( text, value );
		text += '\n';
	}
	text += '}';
}

std::string InsertEntities( std::string_view text, std::vector< PlacedEntity > entities )
{
	std::ranges::stable_sort( entities, {}, &PlacedEntity::place );
	const std::vector< size_t > ends = EntityEnds( text );
	std::string result;
	size_t copied = 0;
	for ( const auto &[place, entity] : entities )
	{
		const size_t end = place == 0 ? 0 : place <= ends.size() ? ends[place - 1] : text.size();
		result += text.substr( copied, end - copied );
		copied = end;
		entity.AppendTo( result );
	}
	result += text.substr( copied );
	return result;
}

bool IsClass( const MapEntity &entity, std::string_view classname )
{
	return EqualsNoCase( entity.Value( "classname" ), classname );
}

void ReadVector( const MapEntity &entity, std::string_view key, float outValue[3] )
{
	outValue[0] = outValue[1] = outValue[2] = 0.0f;
	const std::string text( entity.Value( key ) );
	std::sscanf( text.c_str(), "%f %f %f", &outValue[0], &outValue[1], &outValue[2] );
}

}
