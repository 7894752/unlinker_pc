/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_DestructibleModel( bool atStreamStart )
{
	Load_Stream( atStreamStart, varDestructibleModel, sizeof( DestructibleStage ) );
	varXModelPtr = &varDestructibleModel->model;
	Load_XModelPtr( false );
	varfloat = &varDestructibleModel->breakHealth;
	Load_float( false );
	varuint = &varDestructibleModel->flags;
	Load_uint( false );
	varFxEffectDefHandle = &varDestructibleModel->breakEffect;
	Load_FxEffectDefHandle( false );
	varsnd_alias_list_name = &varDestructibleModel->breakSound;
	Load_snd_alias_list_name( false );
	varXString = &varDestructibleModel->breakNotify;
	Load_XString( false );
	varXString = &varDestructibleModel->loopSound;
	Load_XString( false );
	varXModelPtr = varDestructibleModel->spawnModel;
	Load_XModelPtrArray( false, 3 );
}

void Load_DestructibleModelArray( bool atStreamStart, int count )
{
	DestructibleStage *var;
	int i;
	Load_StreamArray( atStreamStart, varDestructibleModel, count, sizeof( DestructibleStage ) );
	var = varDestructibleModel;
	for ( i = 0; i < count; ++i )
	{
		varDestructibleModel = var;
		Load_DestructibleModel( false );
		++var;
	}
}

void Load_DestructiblePiece( bool atStreamStart )
{
	Load_Stream( atStreamStart, varDestructiblePiece, sizeof( DestructiblePiece ) );
	varDestructibleModel = varDestructiblePiece->stages;
	Load_DestructibleModelArray( false, 5 );
	varXString = &varDestructiblePiece->attachBoneName;
	Load_XString( false );
	varScriptString = &varDestructiblePiece->attachBone;
	Load_ScriptString( false );
	varfloat = &varDestructiblePiece->parentDamage;
	Load_float( false );
	varfloat = &varDestructiblePiece->bulletDamageScale;
	Load_float( false );
	varfloat = &varDestructiblePiece->explosiveDamageScale;
	Load_float( false );
	varfloat = &varDestructiblePiece->damageEntity;
	Load_float( false );
	varPhysConstraintsPtr = &varDestructiblePiece->physConstraint;
	Load_PhysConstraintsPtr( false );
	varint = &varDestructiblePiece->health;
	Load_int( false );
	varsnd_alias_list_name = &varDestructiblePiece->damageSound;
	Load_snd_alias_list_name( false );
	varFxEffectDefHandle = &varDestructiblePiece->burnEffect;
	Load_FxEffectDefHandle( false );
	varsnd_alias_list_name = &varDestructiblePiece->burnSound;
	Load_snd_alias_list_name( false );
	varScriptString = &varDestructiblePiece->pieceLabel;
	Load_ScriptString( false );
}

void Load_DestructiblePieceArray( bool atStreamStart, int count )
{
	DestructiblePiece *var;
	int i;
	Load_StreamArray( atStreamStart, varDestructiblePiece, count, sizeof( DestructiblePiece ) );
	var = varDestructiblePiece;
	for ( i = 0; i < count; ++i )
	{
		varDestructiblePiece = var;
		Load_DestructiblePiece( false );
		++var;
	}
}

void Load_DestructibleDef( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_DESTRUCTIBLEDEF, varDestructibleDef );
	Load_Stream( atStreamStart, varDestructibleDef, sizeof( DestructibleDef ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varDestructibleDef->name;
	Load_XString( false );
	varXModelPtr = &varDestructibleDef->model;
	Load_XModelPtr( false );
	varint = &varDestructibleDef->numPieces;
	Load_int( false );
	if ( varDestructibleDef->pieces )
	{
		if ( DB_IsFollowingPtr( varDestructibleDef->pieces ) )
		{
			varDestructibleDef->pieces = AllocLoad_DestructiblePiece();
			DB_RegisterPointerTarget( varDestructibleDef->pieces, "DestructiblePiece" );
			varDestructiblePiece = varDestructibleDef->pieces;
			Load_DestructiblePieceArray( true, varDestructibleDef->numPieces );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varDestructibleDef->pieces, "DestructiblePiece", varDestructibleDef->numPieces );
		}
	}
	else if ( varDestructibleDef->numPieces )
	{
		DB_Fail( "DestructibleDef->pieces is missing" );
	}
	varqboolean = &varDestructibleDef->clientOnly;
	Load_qboolean( false );
	DB_PopStreamPos();
}

void Load_DestructibleDefPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varDestructibleDefPtr, sizeof( DestructibleDef * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varDestructibleDefPtr )
	{
		if ( DB_IsFollowingPtr( *varDestructibleDefPtr ) || DB_IsInsertedPtr( *varDestructibleDefPtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varDestructibleDefPtr );
			*varDestructibleDefPtr = AllocLoad_DestructibleDef();
			varDestructibleDef = *varDestructibleDefPtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varDestructibleDefPtr ) );
				DB_RegisterAliasSlot( insertSlot, "DestructibleDef" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varDestructibleDefPtr ) ), "DestructibleDef" );
			}
			Load_DestructibleDef( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varDestructibleDefPtr, "DestructibleDef" );
		}
	}
	DB_PopStreamPos();
}

DestructibleStage * AllocLoad_DestructibleModel()
{
	return reinterpret_cast< DestructibleStage * >( DB_AllocStreamPos( 3 ) );
}

DestructiblePiece * AllocLoad_DestructiblePiece()
{
	return reinterpret_cast< DestructiblePiece * >( DB_AllocStreamPos( 3 ) );
}

DestructibleDef * AllocLoad_DestructibleDef()
{
	return reinterpret_cast< DestructibleDef * >( DB_AllocStreamPos( 3 ) );
}

DestructibleDef * * AllocLoad_DestructibleDefPtr()
{
	return reinterpret_cast< DestructibleDef * * >( DB_AllocStreamPos( 3 ) );
}
