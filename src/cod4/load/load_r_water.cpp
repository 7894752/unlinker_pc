/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_water_t( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varwater_t, sizeof( water_t ) );
	if ( varwater_t->H0 )
	{
		if ( DB_IsFollowingPtr( varwater_t->H0 ) )
		{
			varwater_t->H0 = AllocLoad_complex_t();
			DB_RegisterPointerTarget( varwater_t->H0, "complex_t" );
			varcomplex_t = varwater_t->H0;
			Load_complex_tArray( true, varwater_t->M * varwater_t->N );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varwater_t->H0, "complex_t", varwater_t->M * varwater_t->N );
		}
	}
	else if ( varwater_t->M * varwater_t->N )
	{
		DB_Fail( "water_t->H0 is missing" );
	}
	if ( varwater_t->wTerm )
	{
		if ( DB_IsFollowingPtr( varwater_t->wTerm ) )
		{
			varwater_t->wTerm = AllocLoad_float();
			DB_RegisterPointerTarget( varwater_t->wTerm, "f32" );
			varfloat = varwater_t->wTerm;
			Load_floatArray( true, varwater_t->M * varwater_t->N );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varwater_t->wTerm, "f32", varwater_t->M * varwater_t->N );
		}
	}
	else if ( varwater_t->M * varwater_t->N )
	{
		DB_Fail( "water_t->wTerm is missing" );
	}
	varint = &varwater_t->M;
	Load_int( false );
	varint = &varwater_t->N;
	Load_int( false );
	varfloat = &varwater_t->Lx;
	Load_float( false );
	varfloat = &varwater_t->Lz;
	Load_float( false );
	varfloat = &varwater_t->gravity;
	Load_float( false );
	varfloat = &varwater_t->windvel;
	Load_float( false );
	varvec2_t = &varwater_t->winddir;
	Load_vec2_t( false );
	varfloat = &varwater_t->amplitude;
	Load_float( false );
	varGfxImagePtr = &varwater_t->image;
	Load_GfxImagePtr( false );
	DB_MarkUndefinedBytes( &varwater_t->writable, sizeof( varwater_t->writable ) );
	DB_MarkUndefinedBytes( varwater_t->codeConstant, sizeof( varwater_t->codeConstant ) );
}

water_t * AllocLoad_water_t()
{
	return reinterpret_cast< water_t * >( DB_AllocStreamPos( 3 ) );
}
