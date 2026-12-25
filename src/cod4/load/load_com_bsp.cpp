/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_ComPrimaryLight( bool atStreamStart )
{
	Load_Stream( atStreamStart, varComPrimaryLight, sizeof( ComPrimaryLight ) );
	varvec3_t = &varComPrimaryLight->color;
	Load_vec3_t( false );
	varvec3_t = &varComPrimaryLight->dir;
	Load_vec3_t( false );
	varvec3_t = &varComPrimaryLight->origin;
	Load_vec3_t( false );
	varfloat = &varComPrimaryLight->radius;
	Load_float( false );
	varfloat = &varComPrimaryLight->cosHalfFovOuter;
	Load_float( false );
	varfloat = &varComPrimaryLight->cosHalfFovInner;
	Load_float( false );
	varfloat = &varComPrimaryLight->cosHalfFovExpanded;
	Load_float( false );
	varfloat = &varComPrimaryLight->rotationLimit;
	Load_float( false );
	varfloat = &varComPrimaryLight->translationLimit;
	Load_float( false );
	varXString = &varComPrimaryLight->defName;
	Load_XString( false );
}

void Load_ComPrimaryLightArray( bool atStreamStart, int count )
{
	ComPrimaryLight *var;
	int i;
	Load_StreamArray( atStreamStart, varComPrimaryLight, count, sizeof( ComPrimaryLight ) );
	var = varComPrimaryLight;
	for ( i = 0; i < count; ++i )
	{
		varComPrimaryLight = var;
		Load_ComPrimaryLight( false );
		++var;
	}
}

ComPrimaryLight * AllocLoad_ComPrimaryLight()
{
	return reinterpret_cast< ComPrimaryLight * >( DB_AllocStreamPos( 3 ) );
}

void Load_ComWorld( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_COMWORLD, varComWorld );
	Load_Stream( atStreamStart, varComWorld, sizeof( ComWorld ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varComWorld->name;
	Load_XString( false );
	varqboolean = &varComWorld->isInUse;
	Load_qboolean( false );
	varuint = &varComWorld->primaryLightCount;
	Load_uint( false );
	if ( varComWorld->primaryLights )
	{
		if ( DB_IsFollowingPtr( varComWorld->primaryLights ) )
		{
			varComWorld->primaryLights = AllocLoad_ComPrimaryLight();
			DB_RegisterPointerTarget( varComWorld->primaryLights, "ComPrimaryLight" );
			varComPrimaryLight = varComWorld->primaryLights;
			Load_ComPrimaryLightArray( true, varComWorld->primaryLightCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varComWorld->primaryLights, "ComPrimaryLight", varComWorld->primaryLightCount );
		}
	}
	else if ( varComWorld->primaryLightCount )
	{
		DB_Fail( "ComWorld->primaryLights is missing" );
	}
	DB_PopStreamPos();
}

ComWorld * AllocLoad_ComWorld()
{
	return reinterpret_cast< ComWorld * >( DB_AllocStreamPos( 3 ) );
}

void Load_ComWorldPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varComWorldPtr, sizeof( ComWorld * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varComWorldPtr )
	{
		if ( DB_IsFollowingPtr( *varComWorldPtr ) || DB_IsInsertedPtr( *varComWorldPtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varComWorldPtr );
			*varComWorldPtr = AllocLoad_ComWorld();
			varComWorld = *varComWorldPtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varComWorldPtr ) );
				DB_RegisterAliasSlot( insertSlot, "ComWorld" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varComWorldPtr ) ), "ComWorld" );
			}
			Load_ComWorld( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varComWorldPtr, "ComWorld" );
		}
	}
	DB_PopStreamPos();
}

ComWorld * * AllocLoad_ComWorldPtr()
{
	return reinterpret_cast< ComWorld * * >( DB_AllocStreamPos( 3 ) );
}
