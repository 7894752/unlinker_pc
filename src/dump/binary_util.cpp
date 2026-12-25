/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "binary_util.h"

void BinaryWriter::WriteBytes( const void *data, size_t size )
{
	const unsigned char *bytes = static_cast< const unsigned char * >( data );
	m_data.insert( m_data.end(), bytes, bytes + size );
}

void BinaryWriter::WriteCString( std::string_view text )
{
	WriteBytes( text.data(), text.size() );
	WriteU8( 0 );
}

void BinaryWriter::Align( size_t alignment )
{
	const size_t blockCount = ( m_data.size() + alignment - 1 ) / alignment;
	m_data.resize( blockCount * alignment );
}

uint32_t HashAssetName( std::string_view name )
{
	uint32_t hash = 0;
	for ( char letter : name )
		hash = hash * 33 ^ static_cast< unsigned char >( letter );
	return hash;
}
