/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_snd_limit_type_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varsnd_limit_type_t, sizeof( SndCurveType ) );
}

void Load_snd_limit_type_tArray( bool atStreamStart, int count )
{
	SndCurveType *var;
	int i;
	Load_StreamArray( atStreamStart, varsnd_limit_type_t, count, sizeof( SndCurveType ) );
	var = varsnd_limit_type_t;
	for ( i = 0; i < count; ++i )
	{
		varsnd_limit_type_t = var;
		Load_snd_limit_type_t( false );
		++var;
	}
}

void Load_snd_randomize_type_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varsnd_randomize_type_t, sizeof( SndPanType ) );
}

void Load_snd_randomize_type_tArray( bool atStreamStart, int count )
{
	SndPanType *var;
	int i;
	Load_StreamArray( atStreamStart, varsnd_randomize_type_t, count, sizeof( SndPanType ) );
	var = varsnd_randomize_type_t;
	for ( i = 0; i < count; ++i )
	{
		varsnd_randomize_type_t = var;
		Load_snd_randomize_type_t( false );
		++var;
	}
}

void Load_snd_curve_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varsnd_curve_t, sizeof( SndCurveData ) );
	varint = &varsnd_curve_t->knotCount;
	Load_int( false );
	varvec2_t = varsnd_curve_t->knots;
	Load_vec2_tArray( false, 8 );
}

void Load_snd_curve_tArray( bool atStreamStart, int count )
{
	SndCurveData *var;
	int i;
	Load_StreamArray( atStreamStart, varsnd_curve_t, count, sizeof( SndCurveData ) );
	var = varsnd_curve_t;
	for ( i = 0; i < count; ++i )
	{
		varsnd_curve_t = var;
		Load_snd_curve_t( false );
		++var;
	}
}

void Load_snd_category_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varsnd_category_t, sizeof( int ) );
}

void Load_snd_bus_info_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varsnd_bus_info_t, sizeof( SndGlobalIntTable ) );
	varfloat = &varsnd_bus_info_t->primaryValue;
	Load_float( false );
	varint = &varsnd_bus_info_t->values[0];
	Load_int( false );
	varint = &varsnd_bus_info_t->values[1];
	Load_int( false );
	varint = &varsnd_bus_info_t->values[2];
	Load_int( false );
	varint = &varsnd_bus_info_t->values[3];
	Load_int( false );
	varint = &varsnd_bus_info_t->values[4];
	Load_int( false );
	varsnd_category_t = &varsnd_bus_info_t->values[5];
	Load_snd_category_t( false );
	varsnd_limit_type_t = reinterpret_cast< SndCurveType * >( &varsnd_bus_info_t->values[6] );
	Load_snd_limit_type_t( false );
}

void Load_snd_bus_info_tArray( bool atStreamStart, int count )
{
	SndGlobalIntTable *var;
	int i;
	Load_StreamArray( atStreamStart, varsnd_bus_info_t, count, sizeof( SndGlobalIntTable ) );
	var = varsnd_bus_info_t;
	for ( i = 0; i < count; ++i )
	{
		varsnd_bus_info_t = var;
		Load_snd_bus_info_t( false );
		++var;
	}
}

void Load_snd_reverb_patch_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varsnd_reverb_patch_t, sizeof( SndGlobalFloatTable ) );
	varfloat = &varsnd_reverb_patch_t->values[0];
	Load_float( false );
	varfloat = &varsnd_reverb_patch_t->values[1];
	Load_float( false );
	varfloat = &varsnd_reverb_patch_t->values[2];
	Load_float( false );
	varfloat = &varsnd_reverb_patch_t->values[3];
	Load_float( false );
	varfloat = &varsnd_reverb_patch_t->values[4];
	Load_float( false );
	varfloat = &varsnd_reverb_patch_t->values[5];
	Load_float( false );
	varfloat = &varsnd_reverb_patch_t->values[6];
	Load_float( false );
	varfloat = &varsnd_reverb_patch_t->values[7];
	Load_float( false );
	varfloat = &varsnd_reverb_patch_t->values[8];
	Load_float( false );
	varfloat = &varsnd_reverb_patch_t->values[9];
	Load_float( false );
	varfloat = &varsnd_reverb_patch_t->values[10];
	Load_float( false );
	varfloat = &varsnd_reverb_patch_t->values[11];
	Load_float( false );
}

void Load_snd_reverb_patch_tArray( bool atStreamStart, int count )
{
	SndGlobalFloatTable *var;
	int i;
	Load_StreamArray( atStreamStart, varsnd_reverb_patch_t, count, sizeof( SndGlobalFloatTable ) );
	var = varsnd_reverb_patch_t;
	for ( i = 0; i < count; ++i )
	{
		varsnd_reverb_patch_t = var;
		Load_snd_reverb_patch_t( false );
		++var;
	}
}

void Load_snd_speaker_map( bool atStreamStart )
{
	Load_Stream( atStreamStart, varsnd_speaker_map, sizeof( SndGlobalChannelMap ) );
	varint = &varsnd_speaker_map->inputChannelCount;
	Load_int( false );
	varint = &varsnd_speaker_map->outputChannelCount;
	Load_int( false );
	varfloat = varsnd_speaker_map->matrix;
	Load_floatArray( false, 16 );
}

void Load_snd_speaker_mapArray( bool atStreamStart, int count )
{
	SndGlobalChannelMap *var;
	int i;
	Load_StreamArray( atStreamStart, varsnd_speaker_map, count, sizeof( SndGlobalChannelMap ) );
	var = varsnd_speaker_map;
	for ( i = 0; i < count; ++i )
	{
		varsnd_speaker_map = var;
		Load_snd_speaker_map( false );
		++var;
	}
}

void Load_snd_speaker_map_set( bool atStreamStart )
{
	Load_Stream( atStreamStart, varsnd_speaker_map_set, sizeof( SndGlobalSpeakerMap ) );
	varsnd_speaker_map = varsnd_speaker_map_set->channelMaps[0];
	Load_snd_speaker_mapArray( false, 4 );
}

void Load_snd_speaker_map_setArray( bool atStreamStart, int count )
{
	SndGlobalSpeakerMap *var;
	int i;
	Load_StreamArray( atStreamStart, varsnd_speaker_map_set, count, sizeof( SndGlobalSpeakerMap ) );
	var = varsnd_speaker_map_set;
	for ( i = 0; i < count; ++i )
	{
		varsnd_speaker_map_set = var;
		Load_snd_speaker_map_set( false );
		++var;
	}
}

void Load_snd_master_effect_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varsnd_master_effect_t, sizeof( SndGlobalPan ) );
	varfloat = &varsnd_master_effect_t->levels[0];
	Load_float( false );
	varfloat = &varsnd_master_effect_t->levels[1];
	Load_float( false );
	varfloat = &varsnd_master_effect_t->levels[2];
	Load_float( false );
	varfloat = &varsnd_master_effect_t->levels[3];
	Load_float( false );
	varfloat = &varsnd_master_effect_t->levels[4];
	Load_float( false );
	varfloat = &varsnd_master_effect_t->levels[5];
	Load_float( false );
}

void Load_snd_master_effect_tArray( bool atStreamStart, int count )
{
	SndGlobalPan *var;
	int i;
	Load_StreamArray( atStreamStart, varsnd_master_effect_t, count, sizeof( SndGlobalPan ) );
	var = varsnd_master_effect_t;
	for ( i = 0; i < count; ++i )
	{
		varsnd_master_effect_t = var;
		Load_snd_master_effect_t( false );
		++var;
	}
}

void Load_SndDriverGlobals( bool atStreamStart )
{
	DB_AssetScope assetScope( ASSET_TYPE_SNDDRIVER_GLOBALS, varSndDriverGlobals );
	Load_Stream( atStreamStart, varSndDriverGlobals, sizeof( SndDriverGlobals ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varSndDriverGlobals->name;
	Load_XString( false );
	varsnd_reverb_patch_t = varSndDriverGlobals->volumes;
	Load_snd_reverb_patch_tArray( false, 64 );
	varsnd_bus_info_t = varSndDriverGlobals->groups;
	Load_snd_bus_info_tArray( false, 64 );
	varsnd_curve_t = varSndDriverGlobals->curves;
	Load_snd_curve_tArray( false, 32 );
	varsnd_speaker_map_set = varSndDriverGlobals->speakerMaps;
	Load_snd_speaker_map_setArray( false, 32 );
	varsnd_master_effect_t = varSndDriverGlobals->pans;
	Load_snd_master_effect_tArray( false, 16 );
	DB_PopStreamPos();
}

SndDriverGlobals * AllocLoad_SndDriverGlobals()
{
	return reinterpret_cast< SndDriverGlobals * >( DB_AllocStreamPos( 3 ) );
}

void Load_SndDriverGlobalsPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varSndDriverGlobalsPtr, sizeof( SndDriverGlobals * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varSndDriverGlobalsPtr )
	{
		if ( DB_IsFollowingPtr( *varSndDriverGlobalsPtr ) || DB_IsInsertedPtr( *varSndDriverGlobalsPtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varSndDriverGlobalsPtr );
			*varSndDriverGlobalsPtr = AllocLoad_SndDriverGlobals();
			varSndDriverGlobals = *varSndDriverGlobalsPtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varSndDriverGlobalsPtr ) );
				DB_RegisterAliasSlot( insertSlot, "SndDriverGlobals" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varSndDriverGlobalsPtr ) ), "SndDriverGlobals" );
			}
			Load_SndDriverGlobals( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varSndDriverGlobalsPtr, "SndDriverGlobals" );
		}
	}
	DB_PopStreamPos();
}

void Load_PackIndexHeader( bool atStreamStart )
{
	Load_Stream( atStreamStart, varPackIndexHeader, sizeof( PackIndexHeader ) );
	varuint = &varPackIndexHeader->magic;
	Load_uint( false );
	varuint = &varPackIndexHeader->version;
	Load_uint( false );
	varuint = &varPackIndexHeader->count;
	Load_uint( false );
	varuint = &varPackIndexHeader->totalSize;
	Load_uint( false );
	varuint = &varPackIndexHeader->flags;
	Load_uint( false );
}

void Load_PackIndexEntry( bool atStreamStart )
{
	Load_Stream( atStreamStart, varPackIndexEntry, sizeof( PackIndexEntry ) );
	varuint = &varPackIndexEntry->hash;
	Load_uint( false );
	varuint = &varPackIndexEntry->offset;
	Load_uint( false );
	varuint = &varPackIndexEntry->size;
	Load_uint( false );
}

void Load_PackIndexEntryArray( bool atStreamStart, int count )
{
	PackIndexEntry *var;
	int i;
	Load_StreamArray( atStreamStart, varPackIndexEntry, count, sizeof( PackIndexEntry ) );
	var = varPackIndexEntry;
	for ( i = 0; i < count; ++i )
	{
		varPackIndexEntry = var;
		Load_PackIndexEntry( false );
		++var;
	}
}

PackIndexEntry * AllocLoad_PackIndexEntry()
{
	return reinterpret_cast< PackIndexEntry * >( DB_AllocStreamPos( 3 ) );
}

void Load_PackIndex( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_PACK_INDEX, varPackIndex );
	Load_Stream( atStreamStart, varPackIndex, sizeof( PackIndex ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varPackIndex->name;
	Load_XString( false );
	varPackIndexHeader = &varPackIndex->header;
	Load_PackIndexHeader( false );
	if ( varPackIndex->entries )
	{
		if ( DB_IsFollowingPtr( varPackIndex->entries ) )
		{
			varPackIndex->entries = AllocLoad_PackIndexEntry();
			DB_RegisterPointerTarget( varPackIndex->entries, "PackIndexEntry" );
			varPackIndexEntry = varPackIndex->entries;
			Load_PackIndexEntryArray( true, varPackIndex->header.count );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varPackIndex->entries, "PackIndexEntry", varPackIndex->header.count );
		}
	}
	else if ( varPackIndex->header.count )
	{
		DB_Fail( "PackIndex->entries is missing" );
	}
	DB_PopStreamPos();
}

PackIndex * AllocLoad_PackIndex()
{
	return reinterpret_cast< PackIndex * >( DB_AllocStreamPos( 3 ) );
}

void Load_PackIndexPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varPackIndexPtr, sizeof( PackIndex * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varPackIndexPtr )
	{
		if ( DB_IsFollowingPtr( *varPackIndexPtr ) || DB_IsInsertedPtr( *varPackIndexPtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varPackIndexPtr );
			*varPackIndexPtr = AllocLoad_PackIndex();
			varPackIndex = *varPackIndexPtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varPackIndexPtr ) );
				DB_RegisterAliasSlot( insertSlot, "PackIndex" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varPackIndexPtr ) ), "PackIndex" );
			}
			Load_PackIndex( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varPackIndexPtr, "PackIndex" );
		}
	}
	DB_PopStreamPos();
}

int * AllocLoad_snd_category_t()
{
	return reinterpret_cast< int * >( DB_AllocStreamPos( 3 ) );
}

SndCurveType * AllocLoad_snd_limit_type_t()
{
	return reinterpret_cast< SndCurveType * >( DB_AllocStreamPos( 3 ) );
}

SndPanType * AllocLoad_snd_randomize_type_t()
{
	return reinterpret_cast< SndPanType * >( DB_AllocStreamPos( 3 ) );
}

SndCurveData * AllocLoad_snd_curve_t()
{
	return reinterpret_cast< SndCurveData * >( DB_AllocStreamPos( 3 ) );
}

SndGlobalIntTable * AllocLoad_snd_bus_info_t()
{
	return reinterpret_cast< SndGlobalIntTable * >( DB_AllocStreamPos( 3 ) );
}

SndGlobalFloatTable * AllocLoad_snd_reverb_patch_t()
{
	return reinterpret_cast< SndGlobalFloatTable * >( DB_AllocStreamPos( 3 ) );
}

SndGlobalChannelMap * AllocLoad_snd_speaker_map()
{
	return reinterpret_cast< SndGlobalChannelMap * >( DB_AllocStreamPos( 3 ) );
}

SndGlobalSpeakerMap * AllocLoad_snd_speaker_map_set()
{
	return reinterpret_cast< SndGlobalSpeakerMap * >( DB_AllocStreamPos( 3 ) );
}

SndGlobalPan * AllocLoad_snd_master_effect_t()
{
	return reinterpret_cast< SndGlobalPan * >( DB_AllocStreamPos( 3 ) );
}

SndDriverGlobals * * AllocLoad_SndDriverGlobalsPtr()
{
	return reinterpret_cast< SndDriverGlobals * * >( DB_AllocStreamPos( 3 ) );
}

PackIndexHeader * AllocLoad_PackIndexHeader()
{
	return reinterpret_cast< PackIndexHeader * >( DB_AllocStreamPos( 3 ) );
}

PackIndex * * AllocLoad_PackIndexPtr()
{
	return reinterpret_cast< PackIndex * * >( DB_AllocStreamPos( 3 ) );
}
