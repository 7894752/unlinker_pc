/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "zone_stream.h"

#include <algorithm>
#include <cstring>

namespace
{
	constexpr uint32_t MAX_ARRAY_SIZE = 256 * 1024 * 1024;
	constexpr int MAX_DEPTH = 512;
	constexpr uint32_t POSITION_MASK = ( 1u << DB_OFFSET_SHIFT ) - 1;

	struct OpenBlock
	{
		unsigned int block;		// the one that was open before
		uint32_t position;		// where the opened one was
	};

	// linker_pc saves the contents of these arrays behind everything else
	struct RuntimeArray
	{
		unsigned char *memory;
		size_t size;
		unsigned int block;
	};

	struct LoadedBytes
	{
		const unsigned char *memory;
		size_t size;
		size_t dataPosition;
	};

	struct BlockPosition
	{
		unsigned int block;
		uint32_t position;
	};

	struct StreamState
	{
		const ZoneFile *file = nullptr;
		ZoneBlocks *blocks = nullptr;
		bool findUndefinedBytes = false;
		ZoneContents contents;
		size_t dataPosition = 0;

		unsigned int block = XFILE_BLOCK_TEMP;
		std::array< uint32_t, MAX_XFILE_COUNT > positions = {};
		std::vector< OpenBlock > openBlocks;

		// The game empties the temporary block after every asset. Here the assets stay in it, so there are the position that the game has, the
		// largest one that it had, and ours
		uint32_t tempPeak = 0;
		size_t tempMemoryPosition = 0;

		std::vector< RuntimeArray > runtimeArrays;
		std::vector< int > openAssets;
		std::unordered_map< uintptr_t, const char * > pointerTargets;		// type of every object that was loaded
		std::unordered_multimap< uintptr_t, const char * > sharedTargets;	// objects behind an empty array have the same address
		std::unordered_map< uintptr_t, const char * > aliasSlots;
		std::array< std::vector< LoadedBytes >, MAX_XFILE_COUNT > loadedBytes;	// only to find undefined ones
		int depth = 0;
	};

	StreamState g_stream;

	bool IsRuntimeBlock( unsigned int block )
	{
		return block >= XFILE_BLOCK_RUNTIME_BEGIN && block < XFILE_BLOCK_RUNTIME_END;
	}

	ZoneMemory &MemoryOf( unsigned int block )
	{
		return ( *g_stream.blocks )[block];
	}

	template< typename Position >
	Position Align( Position position, unsigned int alignment )
	{
		return ( position + alignment ) & ~static_cast< Position >( alignment );
	}

	// where the next object of the open block goes
	unsigned char *NextObject()
	{
		return MemoryOf( g_stream.block ).Data() + ( g_stream.block == XFILE_BLOCK_TEMP ? g_stream.tempMemoryPosition : g_stream.positions[g_stream.block] );
	}

	void MoveTo( uint64_t position )
	{
		const uint32_t blockSize = g_stream.file->header.blockSize[g_stream.block];
		if ( position > blockSize )
			DB_Fail( "the block \"%s\" has only %u bytes, but more data", DB_GetBlockName( g_stream.block ), blockSize );
		g_stream.positions[g_stream.block] = static_cast< uint32_t >( position );
		if ( g_stream.block == XFILE_BLOCK_TEMP )
			g_stream.tempPeak = std::max( g_stream.tempPeak, g_stream.positions[XFILE_BLOCK_TEMP] );
	}

	void ReadData( unsigned char *memory, size_t size, unsigned int block )
	{
		const std::vector< uint8_t > &data = g_stream.file->data;
		if ( size > data.size() - g_stream.dataPosition )
			DB_Fail( "the data ends too early" );
		if ( g_stream.findUndefinedBytes )
			g_stream.loadedBytes[block].push_back( { memory, size, g_stream.dataPosition } );
		std::memcpy( memory, &data[g_stream.dataPosition], size );
		g_stream.dataPosition += size;
	}

	void AddUse( int asset )
	{
		if ( !g_stream.openAssets.empty() )
			g_stream.contents.assets[g_stream.openAssets.back()].uses.push_back( asset );
	}

	bool IsPointerTarget( uintptr_t address, const char *typeTag )
	{
		const auto hasType = [&]( const auto &target ) { return std::strcmp( target.second, typeTag ) == 0; };
		const auto target = g_stream.pointerTargets.find( address );
		if ( target != g_stream.pointerTargets.end() && hasType( *target ) )
			return true;
		const auto [first, last] = g_stream.sharedTargets.equal_range( address );
		return std::any_of( first, last, hasType );
	}

	// A saved pointer has the number of the block in its top bits and a position behind them, and it counts from 1. It cannot lead into the
	// temporary block or to something that is not loaded yet
	BlockPosition FindSavedPointer( const void *ptr, const char *typeTag, uint64_t size )
	{
		const uint32_t saved = reinterpret_cast< uint32_t >( ptr );
		const BlockPosition place = { ( saved - 1 ) >> DB_OFFSET_SHIFT, ( saved - 1 ) & POSITION_MASK };
		if ( place.block == XFILE_BLOCK_TEMP || place.block >= MAX_XFILE_COUNT || place.position + size > g_stream.positions[place.block] )
			DB_Fail( "the pointer %08X to a %s leads to nothing", saved, typeTag );
		return place;
	}

	void CheckEnd()
	{
		if ( g_stream.dataPosition != g_stream.file->data.size() )
			DB_Fail( "%zu bytes are left at the end of the data", g_stream.file->data.size() - g_stream.dataPosition );
		g_stream.positions[XFILE_BLOCK_TEMP] = g_stream.tempPeak;
		for ( unsigned int block = 0; block < MAX_XFILE_COUNT; ++block )
		{
			const uint32_t blockSize = g_stream.file->header.blockSize[block];
			if ( g_stream.positions[block] != blockSize )
				DB_Fail( "the block \"%s\" has %u bytes instead of %u", DB_GetBlockName( block ), g_stream.positions[block], blockSize );
		}
	}
}

const char *DB_GetBlockName( unsigned int block )
{
	switch ( block )
	{
	case XFILE_BLOCK_TEMP:				return "temp";
	case XFILE_BLOCK_RUNTIME:			return "runtime";
	case XFILE_BLOCK_LARGE_RUNTIME:		return "large runtime";
	case XFILE_BLOCK_PHYSICAL_RUNTIME:	return "physical runtime";
	case XFILE_BLOCK_VIRTUAL:			return "virtual";
	case XFILE_BLOCK_LARGE:				return "large";
	case XFILE_BLOCK_PHYSICAL:			return "physical";
#ifdef GAME_COD4
	case XFILE_BLOCK_VERTEX:			return "vertex";
	case XFILE_BLOCK_INDEX:				return "index";
#endif
	default:							return "";
	}
}

ZoneContents DB_ReadZone( const ZoneFile &file, ZoneBlocks &blocks, bool findUndefinedBytes )
{
	g_stream = StreamState{ &file, &blocks, findUndefinedBytes };
	// the assets in the temporary block are a part of the data, and the alignment needs a little more
	blocks[XFILE_BLOCK_TEMP].Reserve( file.data.size() + 64 * 1024 * 1024 );
	for ( unsigned int block = XFILE_BLOCK_TEMP + 1; block < MAX_XFILE_COUNT; ++block )
	{
		blocks[block].Reserve( file.header.blockSize[block] );
		blocks[block].Grow( file.header.blockSize[block] );
	}

	varXAssetList = AllocLoad_XAssetList();
	g_stream.contents.assetList = varXAssetList;
	Load_XAssetList( true );
	for ( const RuntimeArray &array : g_stream.runtimeArrays )
		ReadData( array.memory, array.size, array.block );
	CheckEnd();

	g_stream.contents.runtimeArrays = static_cast< uint32_t >( g_stream.runtimeArrays.size() );
	ZoneContents contents = std::move( g_stream.contents );
	g_stream = StreamState{};
	return contents;
}

DB_RecursionGuard::DB_RecursionGuard()
{
	if ( ++g_stream.depth > MAX_DEPTH )
		DB_Fail( "too many objects inside each other" );
}

DB_RecursionGuard::~DB_RecursionGuard()
{
	--g_stream.depth;
}

DB_AssetScope::DB_AssetScope( XAssetType type, void *header )
{
	const int asset = static_cast< int >( g_stream.contents.assets.size() );
	AddUse( asset );
	g_stream.contents.assets.push_back( { type, header, {} } );
	g_stream.contents.assetOfHeader[header] = asset;
	g_stream.openAssets.push_back( asset );
}

DB_AssetScope::~DB_AssetScope()
{
	g_stream.openAssets.pop_back();
}

void DB_PushStreamPos( unsigned int block )
{
	g_stream.openBlocks.push_back( { g_stream.block, g_stream.positions[block] } );
	g_stream.block = block;
}

void DB_PopStreamPos()
{
	const OpenBlock before = g_stream.openBlocks.back();
	g_stream.openBlocks.pop_back();
	if ( g_stream.block == XFILE_BLOCK_TEMP )
		g_stream.positions[XFILE_BLOCK_TEMP] = before.position;
	g_stream.block = before.block;
}

unsigned char *DB_AllocStreamPos( unsigned int alignment )
{
	MoveTo( Align< uint64_t >( g_stream.positions[g_stream.block], alignment ) );
	if ( g_stream.block == XFILE_BLOCK_TEMP )
		g_stream.tempMemoryPosition = Align( g_stream.tempMemoryPosition, alignment );
	return NextObject();
}

void **DB_InsertPointer()
{
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	unsigned char *slot = DB_AllocStreamPos( alignof( void * ) - 1 );
	MoveTo( g_stream.positions[XFILE_BLOCK_VIRTUAL] + sizeof( void * ) );
	DB_PopStreamPos();
	return reinterpret_cast< void ** >( slot );
}

void Load_Stream( bool atStreamStart, const void *ptr, size_t size )
{
	if ( !atStreamStart || size == 0 )
		return;

	unsigned char *memory = NextObject();
	if ( ptr != memory )
		DB_Fail( "an object in the block \"%s\" is not at its place", DB_GetBlockName( g_stream.block ) );
	MoveTo( static_cast< uint64_t >( g_stream.positions[g_stream.block] ) + size );
	if ( g_stream.block == XFILE_BLOCK_TEMP )
	{
		g_stream.tempMemoryPosition += size;
		MemoryOf( XFILE_BLOCK_TEMP ).Grow( g_stream.tempMemoryPosition );
	}

	if ( !IsRuntimeBlock( g_stream.block ) )
		ReadData( memory, size, g_stream.block );
	else if ( g_stream.block != XFILE_BLOCK_RUNTIME )
		g_stream.runtimeArrays.push_back( { memory, size, g_stream.block } );
}

void Load_StreamArray( bool atStreamStart, const void *ptr, int count, size_t elemSize )
{
	// also checked when the array is a part of a structure that is loaded already: the loader goes through its elements next
	const uint64_t size = static_cast< uint64_t >( count ) * elemSize;
	if ( count < 0 || size > MAX_ARRAY_SIZE )
		DB_Fail( "impossible size of an array (%d)", count );
	Load_Stream( atStreamStart, ptr, static_cast< size_t >( size ) );
}

const char *DB_LoadString()
{
	const std::vector< uint8_t > &data = g_stream.file->data;
	const size_t rest = data.size() - g_stream.dataPosition;
	const void *end = rest > 0 ? std::memchr( &data[g_stream.dataPosition], '\0', rest ) : nullptr;
	if ( !end )
		DB_Fail( "a string has no end" );

	unsigned char *text = DB_AllocStreamPos( 0 );
	Load_Stream( true, text, static_cast< const uint8_t * >( end ) - &data[g_stream.dataPosition] + 1 );
	DB_RegisterPointerTarget( text, "string" );
	return reinterpret_cast< const char * >( text );
}

// A string can also be the text of a raw file, and this one needs no end
void DB_ValidateStringPointer( const char *str )
{
	for ( unsigned int block = 0; block < MAX_XFILE_COUNT; ++block )
	{
		const char *loadedEnd = reinterpret_cast< const char * >( MemoryOf( block ).Data() ) + g_stream.positions[block];
		if ( MemoryOf( block ).Contains( str ) && str < loadedEnd && std::memchr( str, '\0', loadedEnd - str ) )
			return;
	}
	DB_Fail( "a string has no end" );
}

bool DB_LoadUnsavedAsset( XAsset *asset )
{
	const uint32_t address = reinterpret_cast< uint32_t >( asset->header.data );
	XAssetHeader header = {};
	switch ( asset->type )
	{
	case ASSET_TYPE_XMODELPIECES:
		break;
#ifdef GAME_COD4
	case ASSET_TYPE_SNDDRIVER_GLOBALS:
	{
		// without a use on the PC, linker_pc always gives it this name
		static SndDriverGlobals s_sndDriverGlobals = { "singleton" };
		header.sndDriverGlobals = &s_sndDriverGlobals;
		const DB_AssetScope scope( asset->type, header.data );
		break;
	}
#endif
	default:
		return false;
	}

	g_stream.contents.unsavedAssets.push_back( { asset->type, static_cast< int >( asset - varXAssetList->assets ), address } );
	DB_MarkUndefinedBytes( &asset->header, sizeof( asset->header ) );
	asset->header = header;
	return true;
}

void DB_RegisterPointerTarget( const void *ptr, const char *typeTag )
{
	const uintptr_t address = reinterpret_cast< uintptr_t >( ptr );
	const auto [target, isNew] = g_stream.pointerTargets.emplace( address, typeTag );
	if ( !isNew && std::strcmp( target->second, typeTag ) != 0 )
		g_stream.sharedTargets.emplace( address, typeTag );
}

void DB_ConvertOffsetToPointer( void **ptr, const char *typeTag, int count, size_t elemSize )
{
	if ( count < 0 )
		DB_Fail( "impossible size of an array (%d)", count );
	const BlockPosition place = FindSavedPointer( *ptr, typeTag, static_cast< uint64_t >( count ) * elemSize );
	unsigned char *target = MemoryOf( place.block ).Data() + place.position;

	// The linker finds objects it has already saved by their address only. The address of an empty array, like the borders of a
	// CollisionPartition without any, is that of the object behind it.
	const uintptr_t address = reinterpret_cast< uintptr_t >( target );
	if ( !IsPointerTarget( address, typeTag ) && ( count > 0 || !g_stream.pointerTargets.contains( address ) ) )
		DB_Fail( "the pointer %08X does not lead to a %s", reinterpret_cast< uint32_t >( *ptr ), typeTag );
	*ptr = target;
}

void DB_RegisterAliasSlot( void **slot, const char *typeTag )
{
	g_stream.aliasSlots[reinterpret_cast< uintptr_t >( slot )] = typeTag;
}

// The pointer leads to another pointer, the one through which the same asset was loaded
void DB_ConvertOffsetToAlias( void **ptr, const char *typeTag )
{
	const BlockPosition place = FindSavedPointer( *ptr, typeTag, sizeof( void * ) );
	unsigned char *slot = MemoryOf( place.block ).Data() + place.position;
	const auto known = g_stream.aliasSlots.find( reinterpret_cast< uintptr_t >( slot ) );
	if ( known == g_stream.aliasSlots.end() || std::strcmp( known->second, typeTag ) != 0 )
		DB_Fail( "the pointer %08X does not lead to a pointer to a %s", reinterpret_cast< uint32_t >( *ptr ), typeTag );
	*ptr = *reinterpret_cast< void ** >( slot );

	const auto asset = g_stream.contents.assetOfHeader.find( *ptr );
	if ( asset != g_stream.contents.assetOfHeader.end() )
		AddUse( asset->second );
}

void DB_CheckIndex( size_t index, size_t arraySize )
{
	if ( index >= arraySize )
		DB_Fail( "the array index %zu is too large", index );
}

void DB_MarkUndefinedBytes( const void *ptr, size_t size )
{
	if ( !g_stream.findUndefinedBytes )
		return;
	const unsigned char *first = static_cast< const unsigned char * >( ptr );
	for ( const std::vector< LoadedBytes > &loaded : g_stream.loadedBytes )
	{
		const auto next = std::upper_bound( loaded.begin(), loaded.end(), first, []( const unsigned char *address, const LoadedBytes &bytes ) { return address < bytes.memory; } );
		if ( next == loaded.begin() )
			continue;
		const LoadedBytes &bytes = *std::prev( next );
		const size_t start = first - bytes.memory;
		if ( start + size <= bytes.size )
		{
			g_stream.contents.undefinedBytes.push_back( { bytes.dataPosition + start, size } );
			return;
		}
	}
}
