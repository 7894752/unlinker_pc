/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef HASH_H
#define HASH_H

#include <cstddef>
#include <cstdint>

constexpr uint64_t HASH_START = 14695981039346656037ull;

// FNV-1a with 64 bits; pass the result of the previous call to continue a hash
inline uint64_t HashBytes( const void *data, size_t size, uint64_t hash = HASH_START )
{
	const uint8_t *bytes = static_cast< const uint8_t * >( data );
	for ( size_t i = 0; i < size; ++i )
		hash = ( hash ^ bytes[i] ) * 1099511628211ull;
	return hash;
}

#endif
