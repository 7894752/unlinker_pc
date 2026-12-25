/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load/load_common.h"

#include <algorithm>
#include <cstddef>

// The parts of the load functions that are not made from the save functions of the linker

static const char *LoadStringPointer( const char *saved )
{
	if ( DB_IsFollowingPtr( saved ) )
		return DB_LoadString();
	DB_ConvertOffsetToPointerT( saved, "string" );
	DB_ValidateStringPointer( saved );
	return saved;
}

void Load_XString( bool atStreamStart )
{
	Load_Stream( atStreamStart, varXString, sizeof( XString ) );
	if ( *varXString )
		*varXString = LoadStringPointer( *varXString );
}

void Load_TempString( bool atStreamStart )
{
	Load_Stream( atStreamStart, varTempString, sizeof( TempString ) );
	if ( *varTempString )
		*varTempString = LoadStringPointer( *varTempString );
}

// The game replaces the name of a sound with the sound itself. The name is the first member of a list
void Load_snd_alias_list_nameCustom( snd_alias_list_t **var )
{
	static_assert( offsetof( snd_alias_list_t, aliasName ) == 0 );
	varXStringPtr = reinterpret_cast< XString ** >( var );
	Load_XStringPtr( false );
}

// A script string is a number in the list of the zone, 0 means none
void Load_ScriptStringCustom( unsigned short *var )
{
	if ( *var >= std::max( varXAssetList->stringList.count, 1 ) )
		DB_Fail( "the script string %u does not exist", *var );
}

int DB_CountBrushEdges( const cbrush_t *brush )
{
	int count = 0;
	for ( const auto &edgeCounts : brush->edgeCount )
	{
		for ( const int edgeCount : edgeCounts )
			count += edgeCount;
	}
	for ( unsigned int i = 0; brush->sides && i < brush->numsides; ++i )
		count += brush->sides[i].edgeCount;
	return count;
}
