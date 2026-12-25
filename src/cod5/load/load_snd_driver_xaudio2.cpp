/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_XA2Sound( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varXA2Sound, sizeof( XA2Sound ) );
	if ( varXA2Sound->data )
	{
		if ( DB_IsFollowingPtr( varXA2Sound->data ) )
		{
			varXA2Sound->data = AllocLoad_byte();
			DB_RegisterPointerTarget( varXA2Sound->data, "u8" );
			varbyte = varXA2Sound->data;
			Load_byteArray( true, varXA2Sound->size );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXA2Sound->data, "u8", varXA2Sound->size );
		}
	}
	else if ( varXA2Sound->size )
	{
		DB_Fail( "XA2Sound->data is missing" );
	}
	varunsigned = &varXA2Sound->size;
	Load_unsigned( false );
}

XA2Sound * AllocLoad_XA2Sound()
{
	return reinterpret_cast< XA2Sound * >( DB_AllocStreamPos( 3 ) );
}
