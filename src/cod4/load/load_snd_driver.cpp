/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_AILSOUNDINFO( bool atStreamStart )
{
	Load_Stream( atStreamStart, varAILSOUNDINFO, sizeof( AilSoundInfo ) );
	varint = &varAILSOUNDINFO->format;
	Load_int( false );
	varunsigned = &varAILSOUNDINFO->data_len;
	Load_unsigned( false );
	varunsigned = &varAILSOUNDINFO->rate;
	Load_unsigned( false );
	varint = &varAILSOUNDINFO->bits;
	Load_int( false );
	varint = &varAILSOUNDINFO->channels;
	Load_int( false );
	varunsigned = &varAILSOUNDINFO->samples;
	Load_unsigned( false );
	varunsigned = &varAILSOUNDINFO->block_size;
	Load_unsigned( false );
	DB_MarkUndefinedBytes( &varAILSOUNDINFO->data_ptr, sizeof( varAILSOUNDINFO->data_ptr ) );
	DB_MarkUndefinedBytes( &varAILSOUNDINFO->initial_ptr, sizeof( varAILSOUNDINFO->initial_ptr ) );
}

void Load_MssSound( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varMssSound, sizeof( MssSound ) );
	varAILSOUNDINFO = &varMssSound->info;
	Load_AILSOUNDINFO( false );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( varMssSound->data )
	{
		if ( DB_IsFollowingPtr( varMssSound->data ) || DB_IsInsertedPtr( varMssSound->data ) )
		{
			const bool isInserted = DB_IsInsertedPtr( varMssSound->data );
			varMssSound->data = AllocLoad_byte();
			varbyte = varMssSound->data;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( varMssSound->data ) );
				DB_RegisterAliasSlot( insertSlot, "u8" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &varMssSound->data ) ), "u8" );
			}
			Load_byteArray( true, varMssSound->info.data_len );
		}
		else
		{
			DB_ConvertOffsetToAliasT( varMssSound->data, "u8" );
		}
	}
	DB_PopStreamPos();
}

AilSoundInfo * AllocLoad_AILSOUNDINFO()
{
	return reinterpret_cast< AilSoundInfo * >( DB_AllocStreamPos( 3 ) );
}

MssSound * AllocLoad_MssSound()
{
	return reinterpret_cast< MssSound * >( DB_AllocStreamPos( 3 ) );
}
