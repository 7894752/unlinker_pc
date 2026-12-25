/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "engine.h"
#include "binary_util.h"
#include "core/dump.h"
#include "core/text.h"

#include <string>
#include <string_view>

#ifdef GAME_COD4

namespace
{
	constexpr int WAVE_FORMAT_PCM = 1;

	void WriteChunk( BinaryWriter &file, std::string_view tag, const void *data, size_t size )
	{
		file.WriteBytes( tag.data(), tag.size() );
		file.WriteU32( static_cast< uint32_t >( size ) );
		file.WriteBytes( data, size );
		file.Align( 2 );
	}

	// The linker keeps the samples and their description. Other chunks of the original file, for example with its author, are lost.
	BinaryWriter WaveFile( const AilSoundInfo &info, const unsigned char *samples )
	{
		const bool isPcm = info.format == WAVE_FORMAT_PCM;
		const uint64_t samplesPerBlock = isPcm || !info.block_size || !info.data_len ? 1 : static_cast< uint64_t >( info.samples ) * info.block_size / info.data_len;
		const uint64_t bytesPerSecond = samplesPerBlock ? static_cast< uint64_t >( info.rate ) * info.block_size / samplesPerBlock : 0;

		BinaryWriter format;
		format.WriteU16( static_cast< uint16_t >( info.format ) );
		format.WriteU16( static_cast< uint16_t >( info.channels ) );
		format.WriteU32( info.rate );
		format.WriteU32( static_cast< uint32_t >( bytesPerSecond ) );
		format.WriteU16( static_cast< uint16_t >( info.block_size ) );
		format.WriteU16( static_cast< uint16_t >( info.bits ) );
		if ( !isPcm )
		{
			format.WriteU16( sizeof( uint16_t ) );		// size of what follows
			format.WriteU16( static_cast< uint16_t >( samplesPerBlock ) );
		}

		BinaryWriter chunks;
		chunks.WriteBytes( "WAVE", 4 );
		WriteChunk( chunks, "fmt ", format.Data(), format.Size() );
		if ( !isPcm )
			WriteChunk( chunks, "fact", &info.samples, sizeof( info.samples ) );
		WriteChunk( chunks, "data", samples, info.data_len );

		BinaryWriter file;
		WriteChunk( file, "RIFF", chunks.Data(), chunks.Size() );
		return file;
	}
}

#endif

DUMP_ASSET( ASSET_TYPE_LOADED_SOUND, LoadedSound )
{
	// The file was missing when the fastfile was made. Without a file the linker makes the same empty sound again.
	if ( !asset->sound.data )
		return true;

	const std::string path = "sound/" + std::string( WithoutStubMark( asset->name ) );
#ifdef GAME_COD4
	const BinaryWriter file = WaveFile( asset->sound.info, asset->sound.data );
	return context.WriteData( path, file.Data(), file.Size() );
#else
	return context.WriteData( path, asset->sound.data, asset->sound.size );
#endif
}
