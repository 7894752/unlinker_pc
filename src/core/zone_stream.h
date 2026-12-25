/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef ZONE_STREAM_H
#define ZONE_STREAM_H

#include "zone_file.h"
#include "zone_memory.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

/*
The data of a zone is what the save functions of linker_pc wrote, one structure after the other. Every structure belongs to a block and has its
place there, and pointers are saved as a number of a block and a position in it. The load functions in src/<game>/load are the save functions
turned around, tools/gen_load.py makes them; this is what they need.
*/

struct LoadedAsset
{
	XAssetType type;
	void *header;
	std::vector< int > uses;	// the assets it points to, as places in ZoneContents::assets
};

// An entry of the asset list for which linker_pc saves nothing but the address that the asset had in its memory
struct UnsavedAsset
{
	XAssetType type;
	int index;
	uint32_t address;
};

struct ByteRange
{
	size_t start;
	size_t size;
};

struct ZoneContents
{
	XAssetList *assetList = nullptr;
	std::vector< LoadedAsset > assets;		// in the order of the data
	std::unordered_map< const void *, int > assetOfHeader;
	std::vector< UnsavedAsset > unsavedAssets;
	std::vector< ByteRange > undefinedBytes;	// parts of the data that the linker leaves undefined
	uint32_t runtimeArrays = 0;				// whose data stands behind everything else
};

using ZoneBlocks = std::array< ZoneMemory, MAX_XFILE_COUNT >;

const char *DB_GetBlockName( unsigned int block );

// Fills the blocks. Fails with a DB_LoadError when anything in the data cannot be right
ZoneContents DB_ReadZone( const ZoneFile &file, ZoneBlocks &blocks, bool findUndefinedBytes );

struct DB_RecursionGuard
{
	DB_RecursionGuard();
	~DB_RecursionGuard();
};

// The load function of every asset opens one; an asset that is read while it is open is one that this asset uses
struct DB_AssetScope
{
	DB_AssetScope( XAssetType type, void *header );
	~DB_AssetScope();
};

void DB_PushStreamPos( unsigned int block );
void DB_PopStreamPos();
unsigned char *DB_AllocStreamPos( unsigned int alignment );	// alignment: 0, 3, 15 ...
void **DB_InsertPointer();

void Load_Stream( bool atStreamStart, const void *ptr, size_t size );
void Load_StreamArray( bool atStreamStart, const void *ptr, int count, size_t elemSize );
const char *DB_LoadString();
void DB_ValidateStringPointer( const char *str );
bool DB_LoadUnsavedAsset( XAsset *asset );	// false when the type is not one of these

// A pointer in the data can only lead to something that is loaded already and has the same type
void DB_RegisterPointerTarget( const void *ptr, const char *typeTag );
void DB_ConvertOffsetToPointer( void **ptr, const char *typeTag, int count, size_t elemSize );
void DB_RegisterAliasSlot( void **slot, const char *typeTag );
void DB_ConvertOffsetToAlias( void **ptr, const char *typeTag );

void DB_CheckIndex( size_t index, size_t arraySize );
void DB_MarkUndefinedBytes( const void *ptr, size_t size );

template< typename T >
bool DB_IsFollowingPtr( T *ptr )
{
	return reinterpret_cast< uintptr_t >( ptr ) == 0xFFFFFFFFu;
}

template< typename T >
bool DB_IsInsertedPtr( T *ptr )
{
	return reinterpret_cast< uintptr_t >( ptr ) == 0xFFFFFFFEu;
}

template< typename T >
void DB_ConvertOffsetToPointerT( T *&ptr, const char *typeTag, int count = 1 )
{
	void *raw = const_cast< void * >( reinterpret_cast< const void * >( ptr ) );
	DB_ConvertOffsetToPointer( &raw, typeTag, count, sizeof( T ) );
	ptr = reinterpret_cast< T * >( raw );
}

inline void DB_ConvertOffsetToPointerT( void *&ptr, const char *typeTag, int count = 1 )
{
	DB_ConvertOffsetToPointer( &ptr, typeTag, count, 1 );
}

template< typename T >
void DB_ConvertOffsetToAliasT( T *&ptr, const char *typeTag )
{
	void *raw = const_cast< void * >( reinterpret_cast< const void * >( ptr ) );
	DB_ConvertOffsetToAlias( &raw, typeTag );
	ptr = reinterpret_cast< T * >( raw );
}

// generated for each game
extern XAssetList *varXAssetList;
XAssetList *AllocLoad_XAssetList();
void Load_XAssetList( bool atStreamStart );

// The special cases written by hand, load_custom.cpp
int DB_CountBrushEdges( const cbrush_t *brush );
void Load_ScriptStringCustom( unsigned short *var );
void Load_snd_alias_list_nameCustom( snd_alias_list_t **var );

#endif
