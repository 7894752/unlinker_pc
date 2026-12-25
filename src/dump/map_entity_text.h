/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_ENTITY_TEXT_H
#define MAP_ENTITY_TEXT_H

#include "core/text.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace map_dump
{

// An entity that the linker took out of the entity text, written like the map compiler does it. A key can occur more than once.
class RemovedEntity : public MapEntity
{
public:
	explicit RemovedEntity( std::string_view classname ) { Add( "classname", classname ); }

	void Add( std::string_view key, std::string_view value );
	void AddVector( std::string_view key, const float value[3] );
	// These write nothing for an empty text or a zero, the value that the linker assumes when the key is absent.
	void AddIfSet( std::string_view key, std::string_view value );
	void AddVectorIfSet( std::string_view key, const float value[3] );
	void AddFloatIfSet( std::string_view key, float value );
	void AddIntIfSet( std::string_view key, int value );

	void AppendTo( std::string &text ) const;
};

// A place in an entity text: the number of the entity that comes behind it.
constexpr size_t END_OF_TEXT = SIZE_MAX;

struct PlacedEntity
{
	size_t place;
	RemovedEntity entity;
};

// Several entities for one place keep their order.
std::string InsertEntities( std::string_view text, std::vector< PlacedEntity > entities );

bool IsClass( const MapEntity &entity, std::string_view classname );

// Components that are absent stay zero.
void ReadVector( const MapEntity &entity, std::string_view key, float outValue[3] );

}

#endif
