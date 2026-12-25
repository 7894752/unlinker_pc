/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_GfxLightImage( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxLightImage, sizeof( GfxLightImage ) );
	varGfxImagePtr = &varGfxLightImage->image;
	Load_GfxImagePtr( false );
}

void Load_GfxLightDef( bool atStreamStart )
{
	DB_AssetScope assetScope( ASSET_TYPE_LIGHT_DEF, varGfxLightDef );
	Load_Stream( atStreamStart, varGfxLightDef, sizeof( GfxLightDef ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varGfxLightDef->name;
	Load_XString( false );
	varGfxLightImage = &varGfxLightDef->attenuation;
	Load_GfxLightImage( false );
	varint = &varGfxLightDef->lmapLookupStart;
	Load_int( false );
	DB_PopStreamPos();
}

void Load_GfxLightDefPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGfxLightDefPtr, sizeof( GfxLightDef * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varGfxLightDefPtr )
	{
		if ( DB_IsFollowingPtr( *varGfxLightDefPtr ) || DB_IsInsertedPtr( *varGfxLightDefPtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varGfxLightDefPtr );
			*varGfxLightDefPtr = AllocLoad_GfxLightDef();
			varGfxLightDef = *varGfxLightDefPtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varGfxLightDefPtr ) );
				DB_RegisterAliasSlot( insertSlot, "GfxLightDef" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varGfxLightDefPtr ) ), "GfxLightDef" );
			}
			Load_GfxLightDef( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varGfxLightDefPtr, "GfxLightDef" );
		}
	}
	DB_PopStreamPos();
}

void Load_GfxLight( bool atStreamStart )
{
	DB_RegisterPointerTarget( varGfxLight, "GfxLight" );
	Load_Stream( atStreamStart, varGfxLight, sizeof( GfxLight ) );
	varint16_t = &varGfxLight->lightFlags;
	Load_int16_t( false );
	varvec3_t = &varGfxLight->color;
	Load_vec3_t( false );
	varvec3_t = &varGfxLight->dir;
	Load_vec3_t( false );
	varvec3_t = &varGfxLight->origin;
	Load_vec3_t( false );
	varfloat = &varGfxLight->radius;
	Load_float( false );
	varfloat = &varGfxLight->cosHalfFovOuter;
	Load_float( false );
	varfloat = &varGfxLight->cosHalfFovInner;
	Load_float( false );
	varint = &varGfxLight->exponent;
	Load_int( false );
	varuint = &varGfxLight->spotShadowIndex;
	Load_uint( false );
	varGfxLightDefPtr = &varGfxLight->def;
	Load_GfxLightDefPtr( false );
}

GfxLightImage * AllocLoad_GfxLightImage()
{
	return reinterpret_cast< GfxLightImage * >( DB_AllocStreamPos( 3 ) );
}

GfxLightDef * AllocLoad_GfxLightDef()
{
	return reinterpret_cast< GfxLightDef * >( DB_AllocStreamPos( 3 ) );
}

GfxLightDef * * AllocLoad_GfxLightDefPtr()
{
	return reinterpret_cast< GfxLightDef * * >( DB_AllocStreamPos( 3 ) );
}

GfxLight * AllocLoad_GfxLight()
{
	return reinterpret_cast< GfxLight * >( DB_AllocStreamPos( 3 ) );
}
