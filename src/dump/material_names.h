/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MATERIAL_NAMES_H
#define MATERIAL_NAMES_H

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

// A fastfile keeps the names of the textures and constants of a material as hashes. In an upper layer of a layered material the number of the
// layer is at the end of the name; this is the hash without it.
uint32_t RemoveLayerFromHash( uint32_t hash, char layerDigit );

// places in the order of the asset converter, unknown names come last
size_t MaterialTexturePlace( std::string_view name );
size_t MaterialConstantPlace( std::string_view name );

// finds the names of the textures and constants of a material from their hashes
class MaterialNames
{
public:
	MaterialNames();

	// a name that a material may use, for example the one of a shader parameter
	void Add( std::string_view name );

	// The name with this hash. Makes up one with this start and end when no known name has the hash.
	const std::string &Find( uint32_t hash, std::string_view start, std::string_view end );

	bool IsKnown( uint32_t hash ) const { return m_names.count( hash ) && !m_madeUp.count( hash ); }

private:
	std::unordered_map< uint32_t, std::string > m_names;
	std::unordered_set< uint32_t > m_madeUp;
};

#endif
