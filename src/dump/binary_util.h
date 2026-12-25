/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef BINARY_UTIL_H
#define BINARY_UTIL_H

#include <bit>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

// Collects the contents of a file with the byte order of the PC.
class BinaryWriter
{
public:
	const unsigned char *Data() const { return m_data.data(); }
	size_t Size() const { return m_data.size(); }
	std::string_view Content() const { return { reinterpret_cast< const char * >( m_data.data() ), m_data.size() }; }

	void WriteU8( uint8_t value ) { WriteBytes( &value, sizeof( value ) ); }
	void WriteU16( uint16_t value ) { WriteBytes( &value, sizeof( value ) ); }
	void WriteI16( int16_t value ) { WriteBytes( &value, sizeof( value ) ); }
	void WriteU32( uint32_t value ) { WriteBytes( &value, sizeof( value ) ); }
	void WriteI32( int32_t value ) { WriteBytes( &value, sizeof( value ) ); }
	void WriteFloat( float value ) { WriteBytes( &value, sizeof( value ) ); }
	void WriteBytes( const void *data, size_t size );
	void WriteCString( std::string_view text );

	// writes zeros up to the next multiple of a number
	void Align( size_t alignment );

private:
	std::vector< unsigned char > m_data;
};

// R_HashAssetName of the linker
uint32_t HashAssetName( std::string_view name );

// Unlike ==, this can tell 0 from -0 and finds a value that is not a number equal to itself.
inline bool HasSameBits( float a, float b )
{
	return std::bit_cast< uint32_t >( a ) == std::bit_cast< uint32_t >( b );
}

#endif
