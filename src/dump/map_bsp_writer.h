/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_BSP_WRITER_H
#define MAP_BSP_WRITER_H

#include "engine.h"
#include "map_assets.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <span>
#include <utility>
#include <vector>

namespace map_dump
{

// Collects the lumps of a .d3dbsp file.
class BspWriter
{
public:
	// An empty lump is left out of the file, as the map compiler does it.
	void SetLump( LumpType type, const void *data, size_t size );
	void SetLump( LumpType type, std::vector< uint8_t > data );

	template< typename Element >
	void SetLump( LumpType type, std::span< const Element > elements )
	{
		SetLump( type, elements.data(), elements.size_bytes() );
	}

	template< typename Element >
	void SetLump( LumpType type, const std::vector< Element > &elements )
	{
		SetLump( type, std::span< const Element >( elements ) );
	}

	void CopyLump( LumpType from, LumpType to );

	// The index of an element that another lump refers to. A damaged fastfile can point to something else; that is counted and gives 0.
	template< typename Element >
	int Reference( const Element *element, std::span< const Element > array )
	{
		const int index = IndexOf( element, array );
		if ( index < 0 )
			AddBrokenReference();
		return std::max( index, 0 );
	}

	void AddBrokenReference() { ++m_brokenReferences; }
	size_t BrokenReferences() const { return m_brokenReferences; }
	std::vector< uint8_t > Serialize() const;

private:
	std::map< LumpType, std::vector< uint8_t > > m_lumps;
	size_t m_brokenReferences = 0;
};

inline void AppendBytes( std::vector< uint8_t > &buffer, const void *data, size_t size )
{
	const uint8_t *bytes = static_cast< const uint8_t * >( data );
	if ( bytes )
		buffer.insert( buffer.end(), bytes, bytes + size );
}

template< typename Value >
void AppendPod( std::vector< uint8_t > &buffer, const Value &value )
{
	AppendBytes( buffer, &value, sizeof( value ) );
}

}

#endif
