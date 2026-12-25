/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_StringTable( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_STRINGTABLE, varStringTable );
	Load_Stream( atStreamStart, varStringTable, sizeof( StringTable ) );
	varXString = &varStringTable->name;
	Load_XString( false );
	varint = &varStringTable->columnCount;
	Load_int( false );
	varint = &varStringTable->rowCount;
	Load_int( false );
	if ( varStringTable->values )
	{
		if ( DB_IsFollowingPtr( varStringTable->values ) )
		{
			varStringTable->values = AllocLoad_XString();
			DB_RegisterPointerTarget( varStringTable->values, "XString" );
			varXString = varStringTable->values;
			Load_XStringArray( true, varStringTable->columnCount * varStringTable->rowCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varStringTable->values, "XString", varStringTable->columnCount * varStringTable->rowCount );
		}
	}
	else if ( varStringTable->columnCount * varStringTable->rowCount )
	{
		DB_Fail( "StringTable->values is missing" );
	}
}

StringTable * AllocLoad_StringTable()
{
	return reinterpret_cast< StringTable * >( DB_AllocStreamPos( 3 ) );
}

void Load_StringTablePtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varStringTablePtr, sizeof( StringTable * ) );
	if ( *varStringTablePtr )
	{
		if ( DB_IsFollowingPtr( *varStringTablePtr ) )
		{
			*varStringTablePtr = AllocLoad_StringTable();
			DB_RegisterPointerTarget( *varStringTablePtr, "StringTable" );
			varStringTable = *varStringTablePtr;
			Load_StringTable( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( *varStringTablePtr, "StringTable" );
		}
	}
}

StringTable * * AllocLoad_StringTablePtr()
{
	return reinterpret_cast< StringTable * * >( DB_AllocStreamPos( 3 ) );
}
