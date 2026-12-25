/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "zone_file.h"
#include "zlib.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>

// The zlib of the games gets its memory from these two
extern "C" void *Z_MallocInternal( size_t size )
{
	return std::calloc( 1, size );
}

extern "C" void Z_FreeInternal( void *ptr )
{
	std::free( ptr );
}

namespace
{
	constexpr size_t START_SIZE = 12;			// signature and version
	constexpr std::streamoff MAX_FILE_SIZE = 1024 * 1024 * 1024;

	// far more than the largest fastfiles have; a damaged file can say anything
	constexpr uint32_t MAX_DATA_SIZE = 512 * 1024 * 1024;
	constexpr uint32_t MAX_BLOCK_SIZE = 256 * 1024 * 1024;

	class Unpacker
	{
	public:
		Unpacker( const uint8_t *data, size_t size )
		{
			if ( inflateInit( &m_stream ) != Z_OK )
				DB_Fail( "zlib does not start" );
			m_stream.next_in = const_cast< Bytef * >( data );
			m_stream.avail_in = static_cast< uInt >( size );
		}

		Unpacker( const Unpacker & ) = delete;
		Unpacker &operator=( const Unpacker & ) = delete;

		~Unpacker()
		{
			inflateEnd( &m_stream );
		}

		// The next bytes. There must be so many
		void Read( void *out, size_t size )
		{
			if ( ReadSome( out, size ) != size )
				DB_Fail( "the packed data ends too early" );
		}

		// Nothing may be left, and the checksum must be right
		void Finish()
		{
			uint8_t rest = 0;
			if ( ReadSome( &rest, 1 ) != 0 )
				DB_Fail( "there is more data than the header says" );
			if ( !m_isAtEnd )
				DB_Fail( "the packed data has no end" );
		}

	private:
		size_t ReadSome( void *out, size_t size )
		{
			m_stream.next_out = static_cast< Bytef * >( out );
			m_stream.avail_out = static_cast< uInt >( size );
			int result = Z_OK;
			while ( result == Z_OK && !m_isAtEnd && m_stream.avail_out > 0 )
			{
				result = inflate( &m_stream, Z_NO_FLUSH );
				m_isAtEnd = result == Z_STREAM_END;
			}
			// Z_BUF_ERROR: no packed data is left
			if ( result != Z_OK && result != Z_STREAM_END && result != Z_BUF_ERROR )
				DB_Fail( "the packed data is damaged (zlib error %d)", result );
			return size - m_stream.avail_out;
		}

		z_stream m_stream = {};
		bool m_isAtEnd = false;
	};

	std::vector< uint8_t > ReadWholeFile( const std::filesystem::path &path )
	{
		std::ifstream file( path, std::ios::binary | std::ios::ate );
		if ( !file )
			DB_Fail( "cannot open this file" );
		const std::streamoff size = file.tellg();
		if ( size > MAX_FILE_SIZE )
			DB_Fail( "this file is too large for a fastfile" );
		std::vector< uint8_t > content( static_cast< size_t >( size ) );
		file.seekg( 0 );
		if ( !file.read( reinterpret_cast< char * >( content.data() ), size ) )
			DB_Fail( "cannot read this file" );
		return content;
	}

	void CheckVersion( uint32_t version )
	{
		if ( version == DB_FASTFILE_VERSION )
			return;
#ifdef GAME_COD4
		if ( version == DB_FASTFILE_VERSION_DEMO )
			return;
#endif
		if ( version == 5 || version == 114 )
			DB_Fail( "a fastfile of Call of Duty 4, unlinker_cod4 reads it" );
		if ( version == 387 )
			DB_Fail( "a fastfile of World at War, unlinker_cod5 reads it" );
		if ( _byteswap_ulong( version ) < 0x10000 )
			DB_Fail( "a fastfile of a console, only those of the PC games are supported" );
		DB_Fail( "unknown fastfile version %u", version );
	}

	void CheckSizes( const XFile &header )
	{
		if ( header.size > MAX_DATA_SIZE )
			DB_Fail( "the header has an impossible size (%u)", header.size );
		for ( const unsigned int size : header.blockSize )
		{
			if ( size > MAX_BLOCK_SIZE )
				DB_Fail( "the header has an impossible size of a block (%u)", size );
		}
	}
}

void DB_Fail( const char *format, ... )
{
	char message[1024];
	va_list args;
	va_start( args, format );
	std::vsnprintf( message, sizeof( message ), format, args );
	va_end( args );
	throw DB_LoadError( message );
}

ZoneFile DB_ReadZoneFile( const std::filesystem::path &path )
{
	const std::vector< uint8_t > content = ReadWholeFile( path );
	const auto hasSignature = [&]( const char *signature ) { return std::memcmp( content.data(), signature, 8 ) == 0; };
	if ( content.size() < START_SIZE || ( !hasSignature( "IWffu100" ) && !hasSignature( "IWff0100" ) ) )
		DB_Fail( "not a fastfile" );

	ZoneFile file;
	file.fileSize = content.size();
	std::memcpy( &file.version, &content[8], sizeof( file.version ) );
	CheckVersion( file.version );
	if ( !hasSignature( "IWffu100" ) )
		DB_Fail( "a signed fastfile, the PC games do not have such files" );

	Unpacker unpacker( content.data() + START_SIZE, content.size() - START_SIZE );
	unpacker.Read( &file.header, sizeof( file.header ) );
	CheckSizes( file.header );
	file.data.resize( file.header.size );
	unpacker.Read( file.data.data(), file.data.size() );
	unpacker.Finish();
	return file;
}
