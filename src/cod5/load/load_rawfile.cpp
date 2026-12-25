/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_RawFile( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_RAWFILE, varRawFile );
	Load_Stream( atStreamStart, varRawFile, sizeof( RawFile ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varRawFile->name;
	Load_XString( false );
	varint = &varRawFile->len;
	Load_int( false );
	if ( varRawFile->buffer )
	{
		if ( DB_IsFollowingPtr( varRawFile->buffer ) )
		{
			varRawFile->buffer = AllocLoad_ConstChar();
			DB_RegisterPointerTarget( varRawFile->buffer, "string" );
			varConstChar = varRawFile->buffer;
			Load_ConstCharArray( true, varRawFile->len + 1 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varRawFile->buffer, "string", varRawFile->len + 1 );
		}
	}
	else if ( varRawFile->len )
	{
		DB_Fail( "RawFile->buffer is missing" );
	}
	DB_PopStreamPos();
}

RawFile * AllocLoad_RawFile()
{
	return reinterpret_cast< RawFile * >( DB_AllocStreamPos( 3 ) );
}

void Load_RawFilePtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varRawFilePtr, sizeof( RawFile * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varRawFilePtr )
	{
		if ( DB_IsFollowingPtr( *varRawFilePtr ) || DB_IsInsertedPtr( *varRawFilePtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varRawFilePtr );
			*varRawFilePtr = AllocLoad_RawFile();
			varRawFile = *varRawFilePtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varRawFilePtr ) );
				DB_RegisterAliasSlot( insertSlot, "RawFile" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varRawFilePtr ) ), "RawFile" );
			}
			Load_RawFile( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varRawFilePtr, "RawFile" );
		}
	}
	DB_PopStreamPos();
}

RawFile * * AllocLoad_RawFilePtr()
{
	return reinterpret_cast< RawFile * * >( DB_AllocStreamPos( 3 ) );
}
