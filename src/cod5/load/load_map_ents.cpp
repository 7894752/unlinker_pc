/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_MapEnts( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_MAP_ENTS, varMapEnts );
	Load_Stream( atStreamStart, varMapEnts, sizeof( MapEnts ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varMapEnts->name;
	Load_XString( false );
	varint = &varMapEnts->numEntityChars;
	Load_int( false );
	if ( varMapEnts->entityString )
	{
		if ( DB_IsFollowingPtr( varMapEnts->entityString ) )
		{
			varMapEnts->entityString = AllocLoad_char();
			DB_RegisterPointerTarget( varMapEnts->entityString, "char" );
			varchar = varMapEnts->entityString;
			Load_charArray( true, varMapEnts->numEntityChars );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varMapEnts->entityString, "char", varMapEnts->numEntityChars );
		}
	}
	else if ( varMapEnts->numEntityChars )
	{
		DB_Fail( "MapEnts->entityString is missing" );
	}
	DB_PopStreamPos();
}

MapEnts * AllocLoad_MapEnts()
{
	return reinterpret_cast< MapEnts * >( DB_AllocStreamPos( 3 ) );
}

void Load_MapEntsPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varMapEntsPtr, sizeof( MapEnts * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varMapEntsPtr )
	{
		if ( DB_IsFollowingPtr( *varMapEntsPtr ) || DB_IsInsertedPtr( *varMapEntsPtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varMapEntsPtr );
			*varMapEntsPtr = AllocLoad_MapEnts();
			varMapEnts = *varMapEntsPtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varMapEntsPtr ) );
				DB_RegisterAliasSlot( insertSlot, "MapEnts" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varMapEntsPtr ) ), "MapEnts" );
			}
			Load_MapEnts( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varMapEntsPtr, "MapEnts" );
		}
	}
	DB_PopStreamPos();
}

MapEnts * * AllocLoad_MapEntsPtr()
{
	return reinterpret_cast< MapEnts * * >( DB_AllocStreamPos( 3 ) );
}
