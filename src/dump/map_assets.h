/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_ASSETS_H
#define MAP_ASSETS_H

#include "asset_fields.h"

#include <cstdint>

namespace map_dump
{

/*
The assets that the linker makes of one .d3dbsp file. It always makes all of them, and a fastfile cannot contain a second map.
*/
struct MapAssets
{
	std::string_view name;		// "maps/mp/mp_test.d3dbsp"
	bool isMultiplayer;
	const clipMap_t *collision;
	const GfxWorld *world;
	const ComWorld *lights;
	const PathData *paths;		// null for multiplayer maps of Call of Duty 4
	const MapEnts *entities;
};

// Assets refer to elements of an array by address. The index of the element, or -1 if the address does not belong to the array.
template< typename Element >
int IndexOf( const Element *element, std::span< const Element > array )
{
	const uintptr_t offset = reinterpret_cast< uintptr_t >( element ) - reinterpret_cast< uintptr_t >( array.data() );
	if ( !element || offset % sizeof( Element ) != 0 || offset / sizeof( Element ) >= array.size() )
		return -1;
	return static_cast< int >( offset / sizeof( Element ) );
}

}

#endif
