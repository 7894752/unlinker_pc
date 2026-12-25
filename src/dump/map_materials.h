/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_MATERIALS_H
#define MAP_MATERIALS_H

#include "map_assets.h"
#include "map_bsp_writer.h"

#include <span>
#include <string>
#include <unordered_map>
#include <vector>

namespace map_dump
{

/*
The list of the materials in a .d3dbsp file: name, surface flags and contents. The linker keeps it in its order, because the collision
data refers to the materials by index. The world surfaces refer to the material assets, so their indexes have to be looked up by name.
*/
class MapMaterials
{
public:
	explicit MapMaterials( const clipMap_t &collision );

	// The material that gives a brush its contents
	unsigned short IndexForBrush( int contents, std::span< const dbrushside_t > sides ) const;
	unsigned short IndexForSurface( const Material *material );
	// The first entry with this name. A missing name is added.
	unsigned short IndexForName( std::string_view name );

	void Emit( BspWriter &bsp );

private:
	std::vector< dmaterial_t > m_list;
	std::unordered_map< std::string, unsigned short > m_firstIndexes;		// by the name in lower case
};

}

#endif
