/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_cplane_t( bool atStreamStart )
{
	DB_RegisterPointerTarget( varcplane_t, "cplane_t" );
	Load_Stream( atStreamStart, varcplane_t, sizeof( cplane_t ) );
	varvec3_t = &varcplane_t->normal;
	Load_vec3_t( false );
	varfloat = &varcplane_t->dist;
	Load_float( false );
}

void Load_cplane_tArray( bool atStreamStart, int count )
{
	cplane_t *var;
	int i;
	Load_StreamArray( atStreamStart, varcplane_t, count, sizeof( cplane_t ) );
	for ( i = 0; i < count; ++i )
	{
		DB_RegisterPointerTarget( &varcplane_t[i], "cplane_t" );
	}
	var = varcplane_t;
	for ( i = 0; i < count; ++i )
	{
		varcplane_t = var;
		Load_cplane_t( false );
		++var;
	}
}

cplane_t * AllocLoad_cplane_t()
{
	return reinterpret_cast< cplane_t * >( DB_AllocStreamPos( 3 ) );
}

void Load_cbrushside_t( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_RegisterPointerTarget( varcbrushside_t, "cbrushside_t" );
	Load_Stream( atStreamStart, varcbrushside_t, sizeof( cbrushside_t ) );
	if ( varcbrushside_t->plane )
	{
		if ( DB_IsFollowingPtr( varcbrushside_t->plane ) )
		{
			varcbrushside_t->plane = AllocLoad_cplane_t();
			DB_RegisterPointerTarget( varcbrushside_t->plane, "cplane_t" );
			varcplane_t = varcbrushside_t->plane;
			Load_cplane_t( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varcbrushside_t->plane, "cplane_t" );
		}
	}
	varuint = &varcbrushside_t->materialNum;
	Load_uint( false );
	varshort = &varcbrushside_t->firstAdjacentSideOffset;
	Load_short( false );
}

void Load_cbrushside_tArray( bool atStreamStart, int count )
{
	cbrushside_t *var;
	int i;
	Load_StreamArray( atStreamStart, varcbrushside_t, count, sizeof( cbrushside_t ) );
	for ( i = 0; i < count; ++i )
	{
		DB_RegisterPointerTarget( &varcbrushside_t[i], "cbrushside_t" );
	}
	var = varcbrushside_t;
	for ( i = 0; i < count; ++i )
	{
		varcbrushside_t = var;
		Load_cbrushside_t( false );
		++var;
	}
}

void Load_cbrushedge_t( bool atStreamStart )
{
	DB_RegisterPointerTarget( varcbrushedge_t, "u8" );
	Load_Stream( atStreamStart, varcbrushedge_t, sizeof( cbrushedge_t ) );
}

void Load_cbrushedge_tArray( bool atStreamStart, int count )
{
	cbrushedge_t *var;
	int i;
	Load_StreamArray( atStreamStart, varcbrushedge_t, count, sizeof( cbrushedge_t ) );
	for ( i = 0; i < count; ++i )
	{
		DB_RegisterPointerTarget( &varcbrushedge_t[i], "u8" );
	}
	var = varcbrushedge_t;
	for ( i = 0; i < count; ++i )
	{
		varcbrushedge_t = var;
		Load_cbrushedge_t( false );
		++var;
	}
}

cbrushside_t * AllocLoad_cbrushside_t()
{
	return reinterpret_cast< cbrushside_t * >( DB_AllocStreamPos( 3 ) );
}

cbrushedge_t * AllocLoad_cbrushedge_t()
{
	return reinterpret_cast< cbrushedge_t * >( DB_AllocStreamPos( 0 ) );
}
