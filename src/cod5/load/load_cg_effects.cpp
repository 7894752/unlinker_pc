/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_FxImpactEntry( bool atStreamStart )
{
	Load_Stream( atStreamStart, varFxImpactEntry, sizeof( FxImpactEntry ) );
	varFxEffectDefHandle = varFxImpactEntry->nonflesh;
	Load_FxEffectDefHandleArray( false, 31 );
	varFxEffectDefHandle = varFxImpactEntry->flesh;
	Load_FxEffectDefHandleArray( false, 4 );
}

void Load_FxImpactEntryArray( bool atStreamStart, int count )
{
	FxImpactEntry *var;
	int i;
	Load_StreamArray( atStreamStart, varFxImpactEntry, count, sizeof( FxImpactEntry ) );
	var = varFxImpactEntry;
	for ( i = 0; i < count; ++i )
	{
		varFxImpactEntry = var;
		Load_FxImpactEntry( false );
		++var;
	}
}

void Load_FxImpactTable( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_IMPACT_FX, varFxImpactTable );
	Load_Stream( atStreamStart, varFxImpactTable, sizeof( FxImpactTable ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varFxImpactTable->name;
	Load_XString( false );
	if ( varFxImpactTable->table )
	{
		if ( DB_IsFollowingPtr( varFxImpactTable->table ) )
		{
			varFxImpactTable->table = AllocLoad_FxImpactEntry();
			DB_RegisterPointerTarget( varFxImpactTable->table, "FxImpactEntry" );
			varFxImpactEntry = varFxImpactTable->table;
			Load_FxImpactEntryArray( true, 16 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varFxImpactTable->table, "FxImpactEntry", 16 );
		}
	}
	DB_PopStreamPos();
}

void Load_FxImpactTablePtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varFxImpactTablePtr, sizeof( FxImpactTable * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varFxImpactTablePtr )
	{
		if ( DB_IsFollowingPtr( *varFxImpactTablePtr ) || DB_IsInsertedPtr( *varFxImpactTablePtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varFxImpactTablePtr );
			*varFxImpactTablePtr = AllocLoad_FxImpactTable();
			varFxImpactTable = *varFxImpactTablePtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varFxImpactTablePtr ) );
				DB_RegisterAliasSlot( insertSlot, "FxImpactTable" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varFxImpactTablePtr ) ), "FxImpactTable" );
			}
			Load_FxImpactTable( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varFxImpactTablePtr, "FxImpactTable" );
		}
	}
	DB_PopStreamPos();
}

FxImpactEntry * AllocLoad_FxImpactEntry()
{
	return reinterpret_cast< FxImpactEntry * >( DB_AllocStreamPos( 3 ) );
}

FxImpactTable * AllocLoad_FxImpactTable()
{
	return reinterpret_cast< FxImpactTable * >( DB_AllocStreamPos( 3 ) );
}

FxImpactTable * * AllocLoad_FxImpactTablePtr()
{
	return reinterpret_cast< FxImpactTable * * >( DB_AllocStreamPos( 3 ) );
}
