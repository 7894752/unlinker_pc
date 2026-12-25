/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_LocalizeEntry( bool atStreamStart )
{
	DB_AssetScope assetScope( ASSET_TYPE_LOCALIZE_ENTRY, varLocalizeEntry );
	Load_Stream( atStreamStart, varLocalizeEntry, sizeof( LocalizeEntry ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varLocalizeEntry->value;
	Load_XString( false );
	varXString = &varLocalizeEntry->name;
	Load_XString( false );
	DB_PopStreamPos();
}

LocalizeEntry * AllocLoad_LocalizeEntry()
{
	return reinterpret_cast< LocalizeEntry * >( DB_AllocStreamPos( 3 ) );
}

void Load_LocalizeEntryPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varLocalizeEntryPtr, sizeof( LocalizeEntry * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varLocalizeEntryPtr )
	{
		if ( DB_IsFollowingPtr( *varLocalizeEntryPtr ) || DB_IsInsertedPtr( *varLocalizeEntryPtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varLocalizeEntryPtr );
			*varLocalizeEntryPtr = AllocLoad_LocalizeEntry();
			varLocalizeEntry = *varLocalizeEntryPtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varLocalizeEntryPtr ) );
				DB_RegisterAliasSlot( insertSlot, "LocalizeEntry" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varLocalizeEntryPtr ) ), "LocalizeEntry" );
			}
			Load_LocalizeEntry( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varLocalizeEntryPtr, "LocalizeEntry" );
		}
	}
	DB_PopStreamPos();
}

LocalizeEntry * * AllocLoad_LocalizeEntryPtr()
{
	return reinterpret_cast< LocalizeEntry * * >( DB_AllocStreamPos( 3 ) );
}
